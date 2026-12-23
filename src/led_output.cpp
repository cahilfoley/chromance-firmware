#include "led_output.h"

#include <FastLED.h>

#include <cstring>

#include "config.h"

namespace led_output {
namespace {

CRGB leds[chromance::kLedCount];

template <uint8_t kDataPin, uint8_t kClockPin>
void addChannel(int channel) {
  // The "HD" controller applies gamma correction and uses the LEDs' own 5-bit brightness, which keeps dim colours smooth.
  FastLED.addLeds<APA102HD, kDataPin, kClockPin, BGR>(leds, chromance::channelOffset(channel),
                                                      chromance::kChannelLengths[channel]);
}

}  // namespace

void begin() {
  addChannel<13, 12>(0);
  addChannel<14, 27>(1);
  addChannel<26, 25>(2);
  addChannel<33, 32>(3);
  if (config::kMaxMilliamps > 0) FastLED.setMaxPowerInVoltsAndMilliamps(5, config::kMaxMilliamps);
  FastLED.clear(true);
}

void show(const std::array<chromance::Rgb8, chromance::kLedCount>& pixels, uint8_t brightness) {
  static_assert(sizeof(leds) == sizeof(pixels), "Rgb8 must have the same layout as CRGB");
  std::memcpy(static_cast<void*>(leds), pixels.data(), sizeof(leds));
  FastLED.setBrightness(brightness);
  FastLED.show();
}

}  // namespace led_output
