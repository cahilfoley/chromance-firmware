#pragma once

#include <array>
#include <cstdint>

#include "chromance/catalog.h"
#include "chromance/drawing.h"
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

  /// Tell the animations the local time, in seconds since midnight.
  void setTimeOfDay(float seconds) { secondsOfDay_ = seconds; }

  /// Tell them which year is about to begin, or just has. See nearestNewYear().
  void setNewYear(int year) { newYear_ = year; }

  /// Tell them what the wall hears. In between, the beat goes on by itself. Without music, pass Music{}.
  void setMusic(const Music& music) { music_ = music; }

  /// Carry out an instruction from a drawing page. It shows while the scene is LiveDraw, and is kept until then.
  void draw(const DrawCommand& command);
  Drawing& drawing() { return drawing_; }

  /// What every LED should give off, with brightness and fades applied. Indexed by LED.
  const std::array<Light, kLedCount>& pixels() const { return pixels_; }
  const Layout& layout() const { return layout_; }

 private:
  static bool sameAnimation(const Scene& a, const Scene& b) {
    return a.animation == b.animation && a.revision == b.revision;
  }
  void updateFade(const Scene& scene, float dt);
  Stage stage();
  bool writePixels();

  Layout layout_;
  Random random_;
  Catalog catalog_;
  Drawing drawing_;
  Frame frame_;
  Scene current_;
  int visit_ = 0;  ///< Counts how many animations have been shown.
  bool started_ = false;
  float fade_ = 0.0f;  ///< 0 = black, 1 = fully visible.
  float brightness_ = 0.0f;  ///< 0 to 255, following Scene::brightness smoothly.
  float secondsOfDay_ = -1.0f;
  int newYear_ = 2027;
  Music music_;
  float surge_ = 1.0f;  ///< Dims the picture between beats.
  std::array<Light, kLedCount> pixels_{};
};

}  // namespace chromance
