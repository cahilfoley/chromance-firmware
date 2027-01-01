#pragma once

#include "chromance/animation.h"

namespace chromance {

/// Tells the time using the star around the hub.
///
/// The twelve nodes around the hub sit exactly where the hours are on a clock face, and the twelve strips joining them
/// make a closed loop. That gives:
///  - Hours, in amber: spokes from the hub. Even hours have a strip of their own. Odd hours fall between two strips, so
///    both light up.
///  - Minutes, in blue: the loop fills clockwise from the top, five minutes to a strip.
///  - Seconds: a white dot that runs round the loop once a minute.
///
/// Until the time is known, the hub breathes.
class Clock : public Animation {
 public:
  static constexpr int kHours = 12;

  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;
  Dance dance() const override { return Dance::Never; }

  /// Node at an hour's position, where 0 is twelve o'clock. Valid after start().
  int hourNode(int hour) const { return hourNodes_[hour]; }

 private:
  void drawSpoke(const Layout& layout, Frame& frame, int evenHour) const;

  std::array<uint8_t, kHours> hourNodes_{};
  std::array<int8_t, kHours> loopStrips_{};  ///< Strip from each hour to the next.
  float breath_ = 0.0f;
};

}  // namespace chromance
