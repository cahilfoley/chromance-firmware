#include "home_assistant.h"

#include "config.h"
#include "control_link.h"
#include "frame_stats.h"
#include "watchdog.h"

using control_link::Command;

HomeAssistant* HomeAssistant::instance_ = nullptr;

HomeAssistant::HomeAssistant() : mqtt_(client_, device_) { instance_ = this; }

void HomeAssistant::begin(const MqttSettings& settings) {
  const control_link::Status status = control_link::read();
  uint8_t mac[6];
  WiFi.macAddress(mac);
  device_.setUniqueId(mac, sizeof(mac));
  device_.setName("Chromance");
  device_.setModel("ESP32");
  device_.setManufacturer("Cahil");
  device_.enableSharedAvailability();
  device_.enableLastWill();

  light_.setName("Light");
  light_.setCurrentState(status.enabled);
  light_.setCurrentBrightness(status.brightness);
  light_.onStateCommand([](bool on, HALight*) { control_link::send({Command::Type::Power, on}); });
  light_.onBrightnessCommand(
      [](uint8_t brightness, HALight*) { control_link::send({Command::Type::Brightness, brightness}); });

  cycle_.setName("Cycle");
  cycle_.setIcon("mdi:autorenew");
  cycle_.setCurrentState(status.cycle);
  cycle_.onCommand([](bool on, HASwitch*) { control_link::send({Command::Type::Cycle, on}); });

  party_.setName("Party mode");
  party_.setIcon("mdi:party-popper");
  party_.setCurrentState(status.party);
  party_.onCommand([](bool on, HASwitch*) { control_link::send({Command::Type::Party, on}); });

  if (config::kMicrophone != config::Microphone::None) {
    music_.emplace("music");
    music_->setName("Dance to music");
    music_->setIcon("mdi:music");
    music_->setCurrentState(status.music);
    music_->onCommand([](bool on, HASwitch*) { control_link::send({Command::Type::Music, on}); });
  }

  animation_.setName("Animation");
  animation_.onCommand([](chromance::AnimationId id) {
    control_link::send({Command::Type::Choose, static_cast<uint8_t>(id)});
  });

  play_.setName("Play light show");
  play_.setIcon("mdi:firework");
  play_.onCommand([](HAButton*) { control_link::send({Command::Type::Perform, 0}); });

  frameRate_.setName("Frame rate");
  frameRate_.setIcon("mdi:speedometer");
  frameRate_.setUnitOfMeasurement("fps");
  slowestFrame_.setName("Slowest frame");
  slowestFrame_.setIcon("mdi:timer-outline");
  slowestFrame_.setUnitOfMeasurement("ms");

  // Send small messages at once, instead of holding them back to be combined.
  mqtt_.onConnected([]() { instance_->client_.setNoDelay(true); });
  mqtt_.begin(settings.host, settings.port, settings.username, settings.password);

  constexpr uint32_t kStackBytes = 8192;
  constexpr UBaseType_t kPriority = 1;
  constexpr BaseType_t kCore = 0;
  xTaskCreatePinnedToCore([](void*) { instance_->run(); }, "home assistant", kStackBytes, nullptr, kPriority, nullptr,
                          kCore);
}

void HomeAssistant::run() {
  while (true) {
    watchdog::feed(watchdog::Part::HomeAssistant);
    if (WiFi.status() == WL_CONNECTED) {
      mqtt_.loop();
      if (mqtt_.isConnected()) report();
    }
    delay(1);
  }
}

void HomeAssistant::report() {
  const control_link::Status status = control_link::read();
  light_.setState(status.enabled);
  light_.setBrightness(status.brightness);
  cycle_.setState(status.cycle);
  party_.setState(status.party);
  if (music_) music_->setState(status.music);
  animation_.setState(status.animation);

  const frame_stats::Summary frames = frame_stats::latest();
  if (frames.framesPerSecond <= 0.0f) return;
  frameRate_.setValue(frames.framesPerSecond);
  slowestFrame_.setValue(frames.slowestMillis);
}
