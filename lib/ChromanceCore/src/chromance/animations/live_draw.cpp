#include "chromance/animations/live_draw.h"

#include "chromance/drawing.h"

namespace chromance {

void LiveDraw::render(Stage& stage, Frame& frame, float dt) {
  if (stage.drawing == nullptr) return;
  stage.drawing->advance(dt);
  // Messages arrive in clumps, many frames apart. Easing towards the paint hides that.
  const float follow = 1.0f - std::exp2(-dt / 0.025f);
  for (int i = 0; i < kLedCount; i++) frame[i] = mix(frame[i], (*stage.drawing)[i], follow);
}

}  // namespace chromance
