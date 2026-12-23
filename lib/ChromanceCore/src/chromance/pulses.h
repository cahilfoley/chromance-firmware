#pragma once

#include <array>
#include <cstdint>

#include "chromance/animation.h"

namespace chromance {

/// How a pulse picks its way out of each node it reaches.
enum class Steering : uint8_t {
  Wander,      ///< Bend gently left or right at random.
  SharpLeft,   ///< Always take the leftmost strip. From a cube corner this traces the faces of the cube.
  SharpRight,  ///< Always take the rightmost strip.
};

struct PulseStyle {
  Color color;
  float strips = 4.0f;   ///< Distance covered before the pulse dies, in strip lengths.
  float seconds = 2.0f;  ///< Lifetime. The pulse slows to a halt and dims to nothing over this time.
  Steering steering = Steering::Wander;
};

/// Points of light that run along the strips, turning at the nodes. Combine with Frame::fade() for trails.
class PulseField {
 public:
  void clear();

  /// Send a pulse out of `node`. Returns false if there is no strip that way or no free slot.
  bool launch(const Layout& layout, int node, Direction direction, const PulseStyle& style);

  /// Send one pulse out along every strip that meets at `node`.
  void burst(const Layout& layout, int node, const PulseStyle& style);

  /// Move all pulses on by `dt` seconds, painting the LEDs they pass.
  void advance(Stage& stage, Frame& frame, float dt);

  int activeCount() const;

 private:
  static constexpr int kCapacity = 30;

  struct Pulse {
    PulseStyle style;
    float age = 0.0f;
    float position = 0.0f;  ///< LED pitches travelled since leaving the last node.
    int8_t strip = 0;
    int8_t lastStrip = Node::kNoStrip;  ///< The strip before this one, where the soft tip may still be filling in.
    int8_t lastOrigin = 0;              ///< The node the pulse entered it from.
    Direction heading = Direction::Up;
    bool active = false;
  };

  static void move(Pulse& pulse, Stage& stage, Frame& frame, float dt);

  std::array<Pulse, kCapacity> pulses_{};
};

}  // namespace chromance
