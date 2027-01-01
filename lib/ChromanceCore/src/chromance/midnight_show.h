#pragma once

/// The light show that follows midnight on New Year's Eve. NewYearCountdown runs it.

#include <array>
#include <cstdint>

#include "chromance/cubes.h"
#include "chromance/frame.h"
#include "chromance/layout.h"
#include "chromance/music.h"

namespace chromance {

/// Pieces of the show that also work on their own, for as long as you like. ShowPattern makes animations of them.
enum class Pattern : uint8_t {
  RainbowSwirl,
  Kaleidoscope,
  DoubleHelix,
  HexagonTunnel,
  RingVolleys,
  CometChase,
  PoppingCubes,
  ColourSweeps,
  Pinwheel,
  TumblingCubes,
  NeonPictures,
  ClimbingArrows,
  Equaliser,
  Searchlights,
  CubesAndRings,
  Count,
};

/// An opening, a running order of short pieces that share one beat, and a finale. Each piece is a function of time alone, so
/// the show can be picked up from any moment.
class MidnightShow {
 public:
  static constexpr float kSeconds = 180.0f;
  static constexpr float kBeatSeconds = 0.52f;  ///< To within a hundredth.

  struct Part {
    const char* name;
    float start;  ///< Seconds after midnight.
  };
  /// The parts in order: the opening, the pieces, the finale and the last burst.
  static int partCount();
  static Part part(int index);

  explicit MidnightShow(const Layout& layout);

  /// Draw the moment `time` seconds after midnight. The frame must still hold the previous one, `dt` seconds earlier. A
  /// moment after kSeconds the pieces come round again, for someone who is still watching. Returns how many specks of
  /// glitter should flare up per second.
  float render(const Layout& layout, Frame& frame, float time, float dt, int year) const;

  /// Draw one piece on its own, `beats` after it began its latest round. After loopBeats() it begins another one. From the
  /// second round on, set `again`, so that the end of the last one makes way smoothly. Clears the frame first. Returns the
  /// glitter, as render() does. The equaliser shows the music, if there is any.
  float renderPattern(const Layout& layout, Frame& frame, Pattern pattern, float beats, bool again,
                      const Music* music = nullptr) const;
  static float loopBeats(Pattern pattern);

 private:
  std::array<CubeShape, 8> cubes_;
};

}  // namespace chromance
