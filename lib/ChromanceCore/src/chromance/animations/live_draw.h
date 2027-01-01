#pragma once

#include "chromance/animation.h"

namespace chromance {

/// Shows what people draw on their phones (see drawing.h).
class LiveDraw : public Animation {
 public:
  void render(Stage& stage, Frame& frame, float dt) override;
  Dance dance() const override { return Dance::Never; }
};

}  // namespace chromance
