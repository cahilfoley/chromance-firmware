#pragma once

#include <chromance/color.h>
#include <chromance/layout.h>

#include <array>

/// The four APA102 LED chains. Only the render loop may use this.
namespace led_output {

/// Set up the pins and turn everything off.
void begin();

/// Send a frame. Blocks until all LEDs have been written.
void show(const std::array<chromance::Rgb8, chromance::kLedCount>& pixels, uint8_t brightness);

}  // namespace led_output
