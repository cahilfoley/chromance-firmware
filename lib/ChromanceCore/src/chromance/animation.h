#pragma once

#include "chromance/frame.h"
#include "chromance/layout.h"
#include "chromance/random.h"

namespace chromance {

/// What an animation has to work with.
struct Stage {
  const Layout& layout;
  Random& random;
  /// Local time of day in seconds since midnight, or negative if it isn't known yet.
  float secondsOfDay = -1.0f;
};

/// Base class for everything that can appear on the wall.
///
/// Rules that keep animations simple and smooth:
///  - Animations only ever run on the render thread, so they need no locking.
///  - Move things by `dt` (seconds). Never count frames or read a clock.
///  - Keep periodic phases wrapped with fract(); floats lose precision if left to grow for days.
///  - Don't fade in or out. Renderer does that at every change.
class Animation {
 public:
  virtual ~Animation() = default;

  /// Called each time the animation is selected. The frame has already been cleared.
  virtual void start(Stage&) {}

  /// Draw the next frame. The previous frame's contents are still there, which is how trails work.
  virtual void render(Stage& stage, Frame& frame, float dt) = 0;
};

}  // namespace chromance
