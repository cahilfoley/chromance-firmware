#pragma once

/// The light show that follows midnight on New Year's Eve. NewYearCountdown runs it.

#include <array>

#include "chromance/cubes.h"
#include "chromance/frame.h"
#include "chromance/layout.h"

namespace chromance {

/// An opening, a running order of short pieces that share one beat, and a finale. Each piece is a function of time alone, so
/// the show can be picked up from any moment.
class MidnightShow {
 public:
  static constexpr float kSeconds = 180.0f;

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

 private:
  std::array<CubeShape, 8> cubes_;
};

}  // namespace chromance
