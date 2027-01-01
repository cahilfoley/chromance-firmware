#pragma once

#include <optional>

#include "chromance/animation.h"
#include "chromance/glitter.h"
#include "chromance/midnight_show.h"

namespace chromance {

/// One piece of the midnight show as an animation of its own.
class ShowPattern : public Animation {
 public:
  /// `calmTempo` is the speed outside party mode, where 1 is as fast as in the show. Party mode always plays at 1.
  explicit ShowPattern(Pattern pattern, float calmTempo = 1.0f) : pattern_(pattern), calmTempo_(calmTempo) {}

  void start(Stage& stage) override { show_.emplace(stage.layout); }
  void render(Stage& stage, Frame& frame, float dt) override;
  Dance dance() const override { return Dance::Itself; }

 private:
  Pattern pattern_;
  float calmTempo_;
  float beats_ = 0.0f;
  BeatClock clock_;
  bool again_ = false;
  std::optional<MidnightShow> show_;  ///< Always there after start().
  Glitter glitter_;
};

}  // namespace chromance
