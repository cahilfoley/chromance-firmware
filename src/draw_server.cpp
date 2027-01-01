#include "draw_server.h"

#include <Arduino.h>
#include <WiFi.h>
#include <chromance/drawing.h>
#include <esp_http_server.h>
#include <lwip/sockets.h>

#include "draw_link.h"
#include "frame_stats.h"
#include "microphone.h"
#include "scene_link.h"
#include "watchdog.h"

// Put into the firmware by board_build.embed_files in platformio.ini.
extern const uint8_t kPageStart[] asm("_binary_src_draw_page_html_gz_start");
extern const uint8_t kPageEnd[] asm("_binary_src_draw_page_html_gz_end");

namespace draw_server {
namespace {

constexpr size_t kMaxClients = 7;
constexpr size_t kMaxMessage = 512;

esp_err_t sendPage(httpd_req_t* request) {
  httpd_resp_set_type(request, "text/html; charset=utf-8");
  httpd_resp_set_hdr(request, "Content-Encoding", "gzip");
  httpd_resp_set_hdr(request, "Connection", "close");  // leaves the few connections there are for drawing
  httpd_resp_set_hdr(request, "Cache-Control", "no-cache");
  return httpd_resp_send(request, reinterpret_cast<const char*>(kPageStart), kPageEnd - kPageStart);
}

/// The page asks this to find out if it is talking to a wall, and if anyone could see a drawing. The rest is for finding
/// out how the wall is doing: http://chromance-esp32.local/status.
esp_err_t sendStatus(httpd_req_t* request) {
  httpd_resp_set_type(request, "application/json");
  httpd_resp_set_hdr(request, "Connection", "close");
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");

  const chromance::Scene scene = scene_link::read();
  const frame_stats::Summary frames = frame_stats::latest();
  const microphone::Report heard = microphone::report();
  char text[512];
  snprintf(text, sizeof(text),
           "{\"wall\":\"%s\",\"animation\":\"%s\",\"upSeconds\":%lu,\"lastRestart\":\"%s\",\"framesPerSecond\":%.1f,"
           "\"slowestFrameMillis\":%.2f,\"freeMemory\":%lu,\"leastFreeMemory\":%lu,\"wifiSignal\":%d,"
           "\"beatsPerMinute\":%.1f,\"loudness\":%.2f,\"microphoneRate\":%.0f,\"built\":\"%s\"}",
           scene.enabled ? "on" : "off", chromance::animationName(scene.animation),
           static_cast<unsigned long>(esp_timer_get_time() / 1000000), watchdog::lastRestart(),
           static_cast<double>(frames.framesPerSecond), static_cast<double>(frames.slowestMillis),
           static_cast<unsigned long>(ESP.getFreeHeap()), static_cast<unsigned long>(ESP.getMinFreeHeap()),
           static_cast<int>(WiFi.RSSI()), static_cast<double>(heard.beatsPerMinute), static_cast<double>(heard.loudness),
           static_cast<double>(heard.samplesPerSecond), __DATE__ " " __TIME__);
  return httpd_resp_sendstr(request, text);
}

/// What has been drawn so far, for someone who joins in later.
esp_err_t sendDrawing(httpd_req_t* request) {
  static chromance::Drawing::Saved bytes;  // too big for the stack. The server handles one request at a time.
  if (!draw_link::copyDrawing(bytes)) return httpd_resp_send_500(request);
  httpd_resp_set_type(request, "application/octet-stream");
  httpd_resp_set_hdr(request, "Connection", "close");
  httpd_resp_set_hdr(request, "Cache-Control", "no-store");
  return httpd_resp_send(request, reinterpret_cast<const char*>(bytes.data()), bytes.size());
}

/// Browsers say which site a WebSocket was opened from. Only our own page may, not any website someone happens to visit.
bool isFromOurPage(httpd_req_t* request) {
  constexpr char kScheme[] = "http://";
  constexpr size_t kSchemeLength = sizeof(kScheme) - 1;
  char host[64];
  char origin[kSchemeLength + sizeof(host)];
  if (httpd_req_get_hdr_value_str(request, "Origin", origin, sizeof(origin)) != ESP_OK) return false;
  if (httpd_req_get_hdr_value_str(request, "Host", host, sizeof(host)) != ESP_OK) return false;
  return strncmp(origin, kScheme, kSchemeLength) == 0 && strcmp(origin + kSchemeLength, host) == 0;
}

/// Pass a message on to everyone else who is drawing.
void relay(httpd_req_t* request, httpd_ws_frame_t& message) {
  int clients[kMaxClients];
  size_t count = kMaxClients;
  if (httpd_get_client_list(request->handle, &count, clients) != ESP_OK) return;
  const int sender = httpd_req_to_sockfd(request);
  for (size_t i = 0; i < count; i++) {
    if (clients[i] == sender || httpd_ws_get_fd_info(request->handle, clients[i]) != HTTPD_WS_CLIENT_WEBSOCKET) continue;
    if (httpd_ws_send_frame_async(request->handle, clients[i], &message) != ESP_OK) {
      httpd_sess_trigger_close(request->handle, clients[i]);  // probably a phone that has gone to sleep
    }
  }
}

esp_err_t handleSocket(httpd_req_t* request) {
  if (request->method == HTTP_GET) return isFromOurPage(request) ? ESP_OK : ESP_FAIL;  // someone has just connected

  static uint8_t buffer[kMaxMessage];
  httpd_ws_frame_t message = {};
  if (httpd_ws_recv_frame(request, &message, 0) != ESP_OK) return ESP_FAIL;
  if (message.len > sizeof(buffer)) return ESP_FAIL;  // not from our page, so hang up
  message.payload = buffer;
  if (message.len > 0 && httpd_ws_recv_frame(request, &message, sizeof(buffer)) != ESP_OK) return ESP_FAIL;
  if (message.type != HTTPD_WS_TYPE_BINARY) return ESP_OK;

  chromance::DrawCommand command;
  size_t position = 0;
  while (chromance::readCommand(buffer, message.len, position, command)) draw_link::send(command);
  message.len = position;  // only what made sense
  if (position > 0) relay(request, message);
  return ESP_OK;
}

esp_err_t onConnect(httpd_handle_t, int socket) {
  // Send small messages at once, instead of holding them back to be combined.
  const int on = 1;
  setsockopt(socket, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
  return ESP_OK;
}

}  // namespace

void begin() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.core_id = 0;  // core 1 is for drawing
  config.stack_size = 6144;
  config.max_open_sockets = kMaxClients;
  config.lru_purge_enable = true;  // a new phone takes the place of the one that has been quiet the longest
  config.send_wait_timeout = 1;
  config.open_fn = onConnect;

  httpd_handle_t server = nullptr;
  if (httpd_start(&server, &config) != ESP_OK) {
    Serial.println("[Draw] The web server could not start");
    return;
  }
  const auto add = [server](const char* path, esp_err_t (*handler)(httpd_req_t*), bool webSocket) {
    httpd_uri_t uri = {};
    uri.uri = path;
    uri.method = HTTP_GET;
    uri.handler = handler;
    uri.is_websocket = webSocket;
    httpd_register_uri_handler(server, &uri);
  };
  add("/", sendPage, false);
  add("/status", sendStatus, false);
  add("/drawing", sendDrawing, false);
  add("/socket", handleSocket, true);
  Serial.println("[Draw] Ready");
}

}  // namespace draw_server
