#pragma once

#include <algorithm>
#include <array>
#include <cmath>

#include "chromance/color.h"
#include "chromance/layout.h"

namespace chromance {

/// The canvas animations draw on, indexed by LED (see Layout::leds).
class Frame {
 public:
  Color& operator[](int led) { return pixels_[led]; }
  const Color& operator[](int led) const { return pixels_[led]; }

  void clear() { pixels_.fill(Color{}); }
  void fill(const Color& color) { pixels_.fill(color); }

  /// Add light to an LED, saturating at full drive.
  void add(int led, const Color& color) {
    Color& p = pixels_[led];
    p = {std::min(p.r + color.r, 1.0f), std::min(p.g + color.g, 1.0f), std::min(p.b + color.b, 1.0f)};
  }

  /// Fade everything towards black. The result depends on elapsed time, not on how many frames it was split into.
  void fade(float dt, float halfLifeSeconds) {
    const float keep = std::exp2(-dt / halfLifeSeconds);
    for (Color& p : pixels_) p *= keep;
  }

 private:
  std::array<Color, kLedCount> pixels_{};
};

}  // namespace chromance
