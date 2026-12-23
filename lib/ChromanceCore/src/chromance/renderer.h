#pragma once

#include <array>
#include <cstdint>

#include "chromance/catalog.h"
#include "chromance/frame.h"
#include "chromance/layout.h"
#include "chromance/show.h"

namespace chromance {

/// Turns a Scene into pixels. Owns the animations and fades through black whenever the animation or power changes.
class Renderer {
 public:
  explicit Renderer(uint32_t seed) : random_(seed) {}

  /// Advance by `dt` seconds. Returns true if the output differs from last time and so needs sending to the LEDs.
  bool render(const Scene& scene, float dt);

  /// Tell the animations the local time, in seconds since midnight. Only the clock uses it.
  void setTimeOfDay(float seconds) { secondsOfDay_ = seconds; }

  const std::array<Rgb8, kLedCount>& pixels() const { return pixels_; }
  uint8_t brightness() const { return static_cast<uint8_t>(brightness_ + 0.5f); }
  const Layout& layout() const { return layout_; }

 private:
  static bool sameAnimation(const Scene& a, const Scene& b) {
    return a.animation == b.animation && a.revision == b.revision;
  }
  void updateFade(const Scene& scene, float dt);
  bool writePixels();

  Layout layout_;
  Random random_;
  Catalog catalog_;
  Frame frame_;
  Scene current_;
  bool started_ = false;
  float fade_ = 0.0f;  ///< 0 = black, 1 = fully visible.
  float brightness_ = 0.0f;
  float secondsOfDay_ = -1.0f;
  std::array<Rgb8, kLedCount> pixels_{};
};

}  // namespace chromance
