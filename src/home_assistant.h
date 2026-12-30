#pragma once

#include <ArduinoHA.h>
#include <WiFi.h>
#include <chromance/show.h>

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
/// Commands update the Show. loop() then reports whatever the Show says, no matter who changed it, so Home Assistant
/// can't drift out of step. The library drops values that haven't changed and retries ones that failed to send.
class HomeAssistant {
 public:
  explicit HomeAssistant(chromance::Show& show);

  /// WiFi must have been started (but need not be connected), because the device ID is the MAC address.
  void begin(const MqttSettings& settings);

  /// Call regularly while WiFi is connected.
  void loop();

  /// Whether Home Assistant has set the brightness since startup.
  bool hasSetBrightness() const { return hasSetBrightness_; }

 private:
  void report();
  void reportFrames();

  /// The library's callbacks are plain functions, so they need a way back to the object.
  static HomeAssistant* instance_;

  chromance::Show& show_;
  bool hasSetBrightness_ = false;

  WiFiClient client_;
  HADevice device_;
  HAMqtt mqtt_;
  // These IDs identify the entities in Home Assistant. Changing them creates new entities.
  HALight light_{"chromance-light", HALight::BrightnessFeature};
  AnimationSelect animation_{"chromance-animation"};
  HASwitch cycle_{"chromance-cycle"};
  HASwitch party_{"chromance-party-mode"};
  HAButton play_{"chromance-play-light-show"};
  HASensorNumber frameRate_{"chromance-frame-rate"};
  HASensorNumber slowestFrame_{"chromance-slowest-frame", HANumber::PrecisionP2};
};
