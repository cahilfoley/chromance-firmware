#pragma once

#include <cstdint>

#include "chromance/frame.h"
#include "chromance/layout.h"
#include "chromance/music.h"
#include "chromance/random.h"

namespace chromance {

class Drawing;

/// What an animation has to work with.
struct Stage {
  const Layout& layout;
  Random& random;
  /// Local time of day in seconds since midnight, or negative if it isn't known yet.
  float secondsOfDay = -1.0f;
  /// Goes up by one each time an animation is selected. Use it to look different on every visit.
  int visit = 0;
  /// The year that the nearest New Year begins. See nearestNewYear().
  int newYear = 2027;
  /// What people have drawn on their phones. Only LiveDraw uses it.
  Drawing* drawing = nullptr;
  /// See Scene::onDemand.
  bool onDemand = false;
  /// See Scene::party.
  bool party = false;
  /// What the wall hears. Most animations can leave it alone: see Animation::dance().
  Music music{};
};

/// What to do when there is music.
enum class Dance : uint8_t {
  Surge,   ///< Renderer makes time itself surge on every beat, and the light with it. Works for anything that moves.
  Itself,  ///< The animation uses Stage::music.
  Never,   ///< It has to keep to the clock, or stay still.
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

  /// Called once, before the first frame. A new object is made each time the animation is selected, so nothing is left over
  /// from last time. The frame has already been cleared.
  virtual void start(Stage&) {}

  /// Draw the next frame. The previous frame's contents are still there, which is how trails work.
  virtual void render(Stage& stage, Frame& frame, float dt) = 0;

  virtual Dance dance() const { return Dance::Surge; }
};

}  // namespace chromance
