#pragma once

#include <ArduinoHA.h>
#include <WiFi.h>
#include <optional>

#include "animation_select.h"

struct MqttSettings {
  const char* host;
  uint16_t port;
  const char* username;
  const char* password;
};

/// Exposes the show to Home Assistant over MQTT as a light, an animation picker, switches for the cycle and
/// party mode, and a button that plays the light show.
///
/// It runs as a task of its own. Commands go to the controller, and the task then reports whatever the controller says, no
/// matter who changed it, so Home Assistant can't drift out of step. The library drops values that haven't changed and
/// retries ones that failed to send. See control_link.h.
class HomeAssistant {
 public:
  HomeAssistant();

  /// Start the task. WiFi must have been started (but need not be connected), because the device ID is the MAC address,
  /// and the controller must have published its state.
  void begin(const MqttSettings& settings);

 private:
  void run();
  void report();

  /// The library's callbacks are plain functions, so they need a way back to the object.
  static HomeAssistant* instance_;

  WiFiClient client_;
  HADevice device_;
  HAMqtt mqtt_;
  // These IDs identify the entities in Home Assistant. Changing them creates new entities.
  HALight light_{"chromance-light", HALight::BrightnessFeature};
  AnimationSelect animation_{"chromance-animation"};
  HASwitch cycle_{"chromance-cycle"};
  HASwitch party_{"chromance-party-mode"};
  std::optional<HASwitch> music_;  ///< Only with a microphone.
  HAButton play_{"chromance-play-light-show"};
  HASensorNumber frameRate_{"chromance-frame-rate"};
  HASensorNumber slowestFrame_{"chromance-slowest-frame", HANumber::PrecisionP2};
};
