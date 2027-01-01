#include "connectivity.h"

#include <ArduinoOTA.h>
#include <WiFi.h>

#include "config.h"
#include "scene_link.h"
#include "watchdog.h"

namespace {

constexpr unsigned long kReconnectMillis = 30000;

}  // namespace

void Connectivity::begin(const char* ssid, const char* password) {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  // By default the radio naps between beacons, which holds up every incoming command by 100 ms or more.
  WiFi.setSleep(false);
  WiFi.setHostname(config::kHostname);
  WiFi.begin(ssid, password);
  lastAttempt_ = millis();
}

bool Connectivity::connected() const { return WiFi.status() == WL_CONNECTED; }

void Connectivity::loop() {
  const bool isConnected = connected();
  if (isConnected != wasConnected_) {
    wasConnected_ = isConnected;
    lastAttempt_ = millis();
    if (isConnected) {
      Serial.printf("[WiFi] Connected, IP address %s\n", WiFi.localIP().toString().c_str());
    } else {
      Serial.println("[WiFi] Connection lost");
    }
  }

  if (!isConnected) {
    // The WiFi driver retries most failures itself. This covers the ones it gives up on.
    if (millis() - lastAttempt_ > kReconnectMillis) {
      lastAttempt_ = millis();
      WiFi.reconnect();
    }
    return;
  }

  if (!otaStarted_) beginOta();
  ArduinoOTA.handle();
}

void Connectivity::shutDown() {
  WiFi.disconnect();
  WiFi.mode(WIFI_OFF);
}

void Connectivity::beginOta() {
  otaStarted_ = true;
  ArduinoOTA.setHostname(config::kHostname);
#ifdef OTA_PASSWORD
  ArduinoOTA.setPassword(OTA_PASSWORD);
#endif
  // Writing flash stalls both cores, which would freeze the animation mid-frame. Go dark for the update instead.
  ArduinoOTA.onStart([]() {
    Serial.println("[OTA] Update started");
    scene_link::setBlackout(true);
  });
  // An update can take longer than the watchdog allows, as long as it gets somewhere.
  ArduinoOTA.onProgress([](unsigned int, unsigned int) { watchdog::feed(watchdog::Part::Controller); });
  ArduinoOTA.onEnd([]() { Serial.println("[OTA] Update finished, restarting"); });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("[OTA] Update failed with error %u\n", error);
    scene_link::setBlackout(false);
  });
  ArduinoOTA.begin();
  Serial.println("[OTA] Ready for updates");
}
