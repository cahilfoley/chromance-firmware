#pragma once

#include <ArduinoHA.h>
#include <chromance/catalog.h>
#include <utils/HASerializerArray.h>

/// The animation picker in Home Assistant.
///
/// Stands in for the library's HASelect, which hangs when the names add up to more than 255 characters, and mixes up
/// options that start the same way: choosing "Rain" would play "Rainbow Wave".
class AnimationSelect : public HABaseDeviceType {
 public:
  using Callback = void (*)(chromance::AnimationId);

  explicit AnimationSelect(const char* uniqueId);

  void onCommand(Callback callback) { callback_ = callback; }

  /// Report the current animation. Does nothing if Home Assistant already knows.
  void setState(chromance::AnimationId id);

 protected:
  void buildSerializer() override;
  void onMqttConnected() override;
  void onMqttMessage(const char* topic, const uint8_t* payload, const uint16_t length) override;

 private:
  HASerializerArray options_;
  Callback callback_ = nullptr;
  int reported_ = -1;
};
