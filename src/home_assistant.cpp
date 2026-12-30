#include "home_assistant.h"

#include "frame_stats.h"

namespace {

constexpr unsigned long kFrameReportMillis = 30000;

}  // namespace

HomeAssistant* HomeAssistant::instance_ = nullptr;

HomeAssistant::HomeAssistant(chromance::Show& show) : show_(show), mqtt_(client_, device_) { instance_ = this; }

void HomeAssistant::begin(const MqttSettings& settings) {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  device_.setUniqueId(mac, sizeof(mac));
  device_.setName("Chromance");
  device_.setModel("ESP32");
  device_.setManufacturer("Cahil");
  device_.enableSharedAvailability();
  device_.enableLastWill();

  light_.setName("Light");
  light_.setCurrentState(show_.scene().enabled);
  light_.setCurrentBrightness(show_.scene().brightness);
  light_.onStateCommand([](bool on, HALight*) { instance_->show_.setEnabled(on, millis()); });
  light_.onBrightnessCommand([](uint8_t brightness, HALight*) {
    instance_->show_.setBrightness(brightness);
    instance_->hasSetBrightness_ = true;
  });

  cycle_.setName("Cycle");
  cycle_.setIcon("mdi:autorenew");
  cycle_.setCurrentState(show_.autoCycle());
  cycle_.onCommand([](bool on, HASwitch*) { instance_->show_.setAutoCycle(on); });

  party_.setName("Party mode");
  party_.setIcon("mdi:party-popper");
  party_.setCurrentState(show_.party());
  party_.onCommand([](bool on, HASwitch*) { instance_->show_.setParty(on, millis()); });

  animation_.setName("Animation");
  animation_.onCommand([](chromance::AnimationId id) { instance_->show_.choose(id, millis()); });

  play_.setName("Play light show");
  play_.setIcon("mdi:firework");
  play_.onCommand([](HAButton*) { instance_->show_.perform(millis()); });

  frameRate_.setName("Frame rate");
  frameRate_.setIcon("mdi:speedometer");
  frameRate_.setUnitOfMeasurement("fps");
  slowestFrame_.setName("Slowest frame");
  slowestFrame_.setIcon("mdi:timer-outline");
  slowestFrame_.setUnitOfMeasurement("ms");

  // Send small messages at once, instead of holding them back to be combined.
  mqtt_.onConnected([]() { instance_->client_.setNoDelay(true); });
  mqtt_.begin(settings.host, settings.port, settings.username, settings.password);
}

void HomeAssistant::loop() {
  mqtt_.loop();
  if (mqtt_.isConnected()) report();
}

void HomeAssistant::report() {
  const chromance::Scene& scene = show_.scene();
  light_.setState(scene.enabled);
  light_.setBrightness(scene.brightness);
  cycle_.setState(show_.autoCycle());
  party_.setState(show_.party());
  animation_.setState(scene.animation);
  reportFrames();
}

void HomeAssistant::reportFrames() {
  static unsigned long lastReport = 0;
  if (millis() - lastReport < kFrameReportMillis) return;
  lastReport = millis();
  const frame_stats::Summary summary = frame_stats::take();
  frameRate_.setValue(summary.framesPerSecond);
  slowestFrame_.setValue(summary.slowestMillis);
}
