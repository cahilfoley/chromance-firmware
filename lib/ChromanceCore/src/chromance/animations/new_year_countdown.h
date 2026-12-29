#pragma once

#include "chromance/animation.h"
#include "chromance/animations/celebration_animations.h"
#include "chromance/cubes.h"

namespace chromance {

/// Counts down to midnight on New Year's Eve and then celebrates.
///
///  - From 23:55 the wall fills with champagne. It is full ten seconds before midnight. In the last minute it glows with
///    every second.
///  - Numerals count the last ten seconds, each drawn along the strips.
///  - At midnight rings of light burst from the hub and the new year appears digit by digit. Then set pieces follow each
///    other: volleys of rings, pinwheels, popping cubes and rising waves. The finale has all of them at once.
///
/// It is one animation, because changing to another takes half a second of fading, and midnight can't wait. Everything
/// follows the time of day, so it is right however late it starts. Chosen by hand at any other time, it rehearses: the last
/// 70 seconds and the show, over and over.
class NewYearCountdown : public Animation {
 public:
  static constexpr int kCountdownSeconds = 5 * 60;
  static constexpr int kShowSeconds = 3 * 60;

  /// Whether to take over the wall, `seconds` after midnight on a date. `month` is 1 to 12.
  static constexpr bool isDue(int month, int day, int seconds) {
    return (month == 12 && day == 31 && seconds >= kDaySeconds - kCountdownSeconds) ||
           (month == 1 && day == 1 && seconds < kShowSeconds);
  }

  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

  /// Seconds after midnight, negative before it.
  float time() const { return time_; }

 private:
  static constexpr int kDaySeconds = 24 * 60 * 60;

  void followClock(float secondsOfDay, float dt);
  void drawGlass(Stage& stage, Frame& frame, float dt);
  void drawNumerals(const Layout& layout, Frame& frame) const;
  void drawOpening(Stage& stage, Frame& frame, float time) const;
  void drawSetPieces(const Layout& layout, Frame& frame, float time) const;
  void drawFinale(const Layout& layout, Frame& frame, float time) const;
  void drawCubes(const Layout& layout, Frame& frame, float age, float every, float level) const;
  void glitter(Stage& stage, Frame& frame, float dt, float perSecond);

  float time_ = 0.0f;
  bool rehearsing_ = false;
  Champagne champagne_;
  std::array<CubeShape, 8> cubes_;
  std::array<float, kLedCount> glitter_{};
};

}  // namespace chromance
