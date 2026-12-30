#include "chromance/animations/show_pattern.h"

namespace chromance {

void ShowPattern::render(Stage& stage, Frame& frame, float dt) {
  beats_ += dt * (stage.party ? 1.0f : calmTempo_) / MidnightShow::kBeatSeconds;
  const float loop = MidnightShow::loopBeats(pattern_);
  if (beats_ >= loop) {
    beats_ -= loop;
    again_ = true;
  }
  glitter_.render(stage.random, frame, dt, show_->renderPattern(stage.layout, frame, pattern_, beats_, again_));
  limitPower(frame);
}

}  // namespace chromance
