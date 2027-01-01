#include "chromance/animations/show_pattern.h"

namespace chromance {

void ShowPattern::render(Stage& stage, Frame& frame, float dt) {
  // Calm pieces take every beat of the music at half speed too, so they stay in step.
  const float tempo = stage.party ? 1.0f : calmTempo_;
  beats_ += stage.music.playing ? clock_.advance(stage.music, dt, 0.0f) * tempo : clock_.advance(stage.music, dt, tempo / MidnightShow::kBeatSeconds);
  const float loop = MidnightShow::loopBeats(pattern_);
  if (beats_ >= loop) {
    beats_ -= loop;
    again_ = true;
  }
  glitter_.render(stage.random, frame, dt, show_->renderPattern(stage.layout, frame, pattern_, beats_, again_, &stage.music));
  limitPower(frame);
}

}  // namespace chromance
