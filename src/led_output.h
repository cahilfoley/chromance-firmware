#pragma once

#include <chromance/color.h>
#include <chromance/layout.h>

#include <array>

/// The four APA102 LED chains. Only the render loop may use this.
namespace led_output {

/// Set up the pins and turn everything off.
void begin();

/// Send a frame in the background. Returns straight away unless the frame before it is still being sent, which takes
/// about a millisecond.
void show(const std::array<chromance::Light, chromance::kLedCount>& pixels);

}  // namespace led_output
