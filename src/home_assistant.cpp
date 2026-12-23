#include "home_assistant.h"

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
  light_.onStateCommand([](bool on, HALight*) { instance_->show_.setEnabled(on); });
  light_.onBrightnessCommand([](uint8_t brightness, HALight*) {
    instance_->show_.setBrightness(brightness);
    instance_->hasSetBrightness_ = true;
  });

  cycle_.setName("Cycle");
  cycle_.setIcon("mdi:autorenew");
  cycle_.setCurrentState(show_.autoCycle());
  cycle_.onCommand([](bool on, HASwitch*) { instance_->show_.setAutoCycle(on); });

  animation_.setName("Animation");
  animation_.onCommand([](chromance::AnimationId id) { instance_->show_.choose(id, millis()); });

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
  animation_.setState(scene.animation);
}
