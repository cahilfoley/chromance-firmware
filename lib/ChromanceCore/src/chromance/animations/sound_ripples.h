#pragma once

#include <array>

#include "chromance/animation.h"
#include "chromance/glitter.h"

namespace chromance {

/// The music itself spreads over the wall: what you hear starts in the middle and travels outwards. Bass is red and pink,
/// voices are gold and green, and high notes are blue. Without music it makes up a beat of its own.
class SoundRipples : public Animation {
 public:
  void render(Stage& stage, Frame& frame, float dt) override;
  Dance dance() const override { return Dance::Itself; }

 private:
  static constexpr int kHistory = 96;
  static constexpr float kPerSecond = 50.0f;

  Music pretend(float dt);

  std::array<Color, kHistory> history_{};  ///< A ring.
  int newest_ = 0;
  float untilNext_ = 0.0f;
  float turn_ = 0.0f;
  BeatClock clock_;
  int beats_ = 0;
  Glitter glitter_;
};

}  // namespace chromance
