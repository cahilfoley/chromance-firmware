#include "chromance/animations/utility_animations.h"

namespace chromance {

void LayoutTest::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kSecondsPerSweep = 4.0f;
  constexpr float kLineHalfWidth = 0.12f;
  constexpr float kBackground = 0.35f;
  constexpr float kHubRadius = 0.3f;

  phase_ = fract(phase_ + dt / (2.0f * kSecondsPerSweep));
  const bool horizontal = phase_ < 0.5f;
  const float extent = horizontal ? stage.layout.width : stage.layout.height;
  const float line = (fract(phase_ * 2.0f) - 0.5f) * extent;

  for (int i = 0; i < kLedCount; i++) {
    const Led& led = stage.layout.leds[i];
    const float along = horizontal ? led.position.x : led.position.y;
    if (std::fabs(along - line) < kLineHalfWidth) {
      frame[i] = palette::kWhite;
    } else if (led.radius < kHubRadius) {
      frame[i] = palette::kGreen;
    } else {
      frame[i] = (led.position.x < -0.01f ? palette::kRed : led.position.x > 0.01f ? palette::kBlue : Color{}) *
                 kBackground;
    }
  }
}

}  // namespace chromance
