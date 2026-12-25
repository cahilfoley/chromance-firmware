#pragma once

/// Tools for animations that follow the strips instead of painting across the gaps between them.

#include <array>

#include "chromance/animation.h"
#include "chromance/frame.h"
#include "chromance/layout.h"

namespace chromance {

/// The node at the other end of a strip.
inline int otherEnd(const Strip& strip, int node) { return strip.topNode == node ? strip.bottomNode : strip.topNode; }

/// Frame buffer index of the i-th LED (0-13) counting away from one of the strip's nodes.
inline int ledFrom(const Strip& strip, int node, int i) {
  return strip.ledFromTop(strip.topNode == node ? i : kLedsPerStrip - 1 - i);
}

/// The strip joining two neighbouring nodes, or Node::kNoStrip if they aren't joined.
int8_t stripBetween(const Layout& layout, int a, int b);

/// A random strip leading down from a node, or Node::kNoStrip at the bottom of the wall.
int8_t randomWayDown(Stage& stage, int node);

/// A random strip leading up from a node, or Node::kNoStrip at the top of the wall.
int8_t randomWayUp(Stage& stage, int node);

/// Light the stretch between two positions on a strip, measured in LED pitches from `node`. Each LED is lit in
/// proportion to how much of it is covered, so movement is smooth and leaves the same light at any frame rate.
void paintSpan(Frame& frame, const Strip& strip, int node, float from, float to, const Color& color);

/// The front of something moving along a strip, in pitches from a node. LEDs start to glow as the front reaches them and
/// are full once it is `softness` further on, so several are always brightening together.
struct SoftFront {
  float position;
  float softness;
};

/// Like paintSpan(), but with a soft front, which glides instead of hopping from LED to LED. The softness may change on
/// the way. Positions may lie past the end of the strip, to finish the LEDs a front has just left behind.
void paintSoftSpan(Frame& frame, const Strip& strip, int node, SoftFront from, SoftFront to, const Color& color);

/// Distance along the strips, in strip lengths, from a starting node to everywhere else.
class DistanceField {
 public:
  using Lengths = std::array<float, kStripCount>;

  /// Measure from one node, or from the nearer of two.
  void measure(const Layout& layout, int source, int secondSource = -1);

  /// As above, but with each strip taking its own length. Light spreading at uneven speed looks organic.
  void measure(const Layout& layout, int source, const Lengths& lengths, int secondSource = -1);

  float node(int i) const { return nodes_[i]; }
  float led(int i) const { return leds_[i]; }
  float furthest() const { return furthest_; }

 private:
  std::array<float, kNodeCount> nodes_{};
  std::array<float, kLedCount> leds_{};
  float furthest_ = 0.0f;
};

}  // namespace chromance
