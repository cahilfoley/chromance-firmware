#include "chromance/color.h"

namespace chromance {

Color rainbow(float hueTurns) {
  // FastLED's hsv2rgb_rainbow is piecewise linear between these eight anchors.
  static constexpr int kAnchorCount = 8;
  static constexpr Color kAnchors[kAnchorCount + 1] = {
      Color::rgb(255, 0, 0),    // red
      Color::rgb(171, 85, 0),   // orange
      Color::rgb(171, 170, 0),  // yellow
      Color::rgb(0, 255, 0),    // green
      Color::rgb(0, 171, 85),   // aqua
      Color::rgb(0, 0, 255),    // blue
      Color::rgb(85, 0, 171),   // purple
      Color::rgb(170, 0, 85),   // pink
      Color::rgb(255, 0, 0),    // red again, so the last segment needs no wrap
  };

  const float position = fract(hueTurns) * static_cast<float>(kAnchorCount);
  int segment = static_cast<int>(position);
  if (segment >= kAnchorCount) segment = kAnchorCount - 1;  // fract() can round up to exactly 1
  return mix(kAnchors[segment], kAnchors[segment + 1], position - static_cast<float>(segment));
}

}  // namespace chromance
