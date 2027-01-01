#pragma once

#include <optional>

#include "chromance/animation.h"
#include "chromance/animations/celebration_animations.h"
#include "chromance/glitter.h"
#include "chromance/midnight_show.h"

namespace chromance {

/// Counts down to midnight on New Year's Eve and then celebrates.
///
///  - From 23:55 the wall fills with champagne. It is full ten seconds before midnight. In the last minute it glows with
///    every second.
///  - Numerals count the last ten seconds, each drawn along the strips.
///  - At midnight the show begins. See midnight_show.h.
///
/// All of it also happens three hours earlier, when it is midnight in Sydney, to go with the fireworks on TV.
///
/// It is one animation, because changing to another takes half a second of fading, and midnight can't wait. Everything
/// follows the time of day, so it is right however late it starts. Chosen by hand at any other time, it rehearses: the last
/// 70 seconds and the show, over and over.
class NewYearCountdown : public Animation {
 public:
  static constexpr int kCountdownSeconds = 5 * 60;
  static constexpr int kShowSeconds = static_cast<int>(MidnightShow::kSeconds);
  /// Midnight in Sydney, in seconds after midnight in Perth. Sydney is three hours ahead in summer.
  static constexpr int kSydneyMidnight = 21 * 60 * 60;
  /// On demand it starts just before the numerals and plays once, whatever the time is.
  static constexpr int kOnDemandLeadSeconds = 12;
  /// How long that takes, with the fade out of the animation before it.
  static constexpr uint32_t kOnDemandMillis = (kOnDemandLeadSeconds + kShowSeconds) * 1000 + 500;

  /// Whether to take over the wall, `seconds` after midnight on a date. `month` is 1 to 12.
  static constexpr bool isDue(int month, int day, int seconds) {
    const bool isSydneyDue = seconds >= kSydneyMidnight - kCountdownSeconds && seconds < kSydneyMidnight + kShowSeconds;
    return (month == 12 && day == 31 && (isSydneyDue || seconds >= kDaySeconds - kCountdownSeconds)) ||
           (month == 1 && day == 1 && seconds < kShowSeconds);
  }

  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;
  Dance dance() const override { return Dance::Never; }

  /// Seconds after midnight, here or in Sydney, negative before it.
  float time() const { return time_; }

 private:
  static constexpr int kDaySeconds = 24 * 60 * 60;

  void followClock(const Stage& stage, float dt);
  void drawGlass(Stage& stage, Frame& frame, float dt);
  void drawNumerals(const Layout& layout, Frame& frame) const;

  float time_ = 0.0f;
  bool rehearsing_ = false;
  Champagne champagne_;
  std::optional<MidnightShow> show_;  ///< Always there after start().
  Glitter glitter_;
};

}  // namespace chromance
