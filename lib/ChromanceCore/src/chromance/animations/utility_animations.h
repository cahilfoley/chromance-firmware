#pragma once

#include "chromance/animation.h"
#include "chromance/theme.h"

namespace chromance {

/// Steady warm white, for using the wall as a lamp.
class ReadingMode : public Animation {
 public:
  void render(Stage&, Frame& frame, float) override { frame.fill(palette::kWarmWhite); }
  Dance dance() const override { return Dance::Never; }
};

/// Confirms that the layout tables match the wall.
///
/// Left half red, right half blue, hub lit green, with a white line that sweeps left to right and then top to bottom.
/// If red is on your right, set kMirrored in layout.cpp.
class LayoutTest : public Animation {
 public:
  void start(Stage&) override { phase_ = 0.0f; }
  void render(Stage& stage, Frame& frame, float dt) override;
  Dance dance() const override { return Dance::Never; }

 private:
  float phase_ = 0.0f;
};

}  // namespace chromance
