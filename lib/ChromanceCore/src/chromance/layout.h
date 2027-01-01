#pragma once

/// Physical layout of the wall.
///
/// The frame is 40 equal-length strips joined at 25 nodes on a triangular lattice. The strips outline 16 identical
/// rhombi, which the eye reads as a stack of isometric cubes. As seen by someone looking at the wall:
///
///   col  0    1    2    3    4    5    6
///   row 0     2         1         0            Rows are half a strip length apart.
///   row 1 6        5         4         3       Columns are sqrt(3)/2 of a strip length apart.
///   row 2     9         8         7            The wall is therefore 5.2 strips wide and 4 high.
///   row 3 13       12        11        10
///   row 4     16       [15]       14           Node 15 is the exact centre: six strips meet there.
///   row 5          18        17
///   row 6     21        20        19
///   row 7          23        22
///   row 8               24
///
/// Coordinates: origin at node 15, x to the right, y DOWN, in strip lengths. Bearings: turns clockwise from 12:00.

#include <array>
#include <cstdint>

#include "chromance/math.h"

namespace chromance {

constexpr int kNodeCount = 25;
constexpr int kStripCount = 40;
constexpr int kLedsPerStrip = 14;
constexpr int kLedCount = kStripCount * kLedsPerStrip;
constexpr int kChannelCount = 4;
/// Small things that step from LED to LED, such as pulses and bubbles, measure their way along a strip in LED pitches. They
/// take the gap at a joint to be two pitches, as if only one LED were missing. It is wider than that, but then they would
/// go out at every joint. For where the LEDs really are, see ledAlong().
constexpr int kPitchesPerStrip = kLedsPerStrip + 1;

/// From the middle of a joint to the first LED, in LED spacings. Measured on a photo of the wall, to within about 0.1: with
/// 60 LEDs per metre it is 31 mm, and a strip is 279 mm from node to node.
constexpr float kJointSpacings = 1.88f;

/// How far along its strip the i-th LED (0 to 13) is, from 0 at one node to 1 at the other. Works from either end.
constexpr float ledAlong(int i) {
  return (static_cast<float>(i) + kJointSpacings) * (1.0f / (static_cast<float>(kLedsPerStrip - 1) + 2.0f * kJointSpacings));
}
constexpr int kHubNode = 15;

/// LEDs on each data channel, in the order the channels appear in the frame buffer.
constexpr std::array<int, kChannelCount> kChannelLengths = {154, 168, 84, 154};

constexpr int channelOffset(int channel) {
  int offset = 0;
  for (int i = 0; i < channel; i++) offset += kChannelLengths[i];
  return offset;
}

/// The six ways a strip can leave a node, clockwise from 12:00 as seen from the front.
enum class Direction : uint8_t { Up, UpRight, DownRight, Down, DownLeft, UpLeft };
constexpr int kDirectionCount = 6;

/// Rotate by a number of sixths of a turn. Positive is clockwise.
constexpr Direction rotate(Direction d, int sixths) {
  return static_cast<Direction>(((static_cast<int>(d) + sixths) % kDirectionCount + kDirectionCount) % kDirectionCount);
}
constexpr Direction opposite(Direction d) { return rotate(d, 3); }
constexpr bool pointsUp(Direction d) {
  return d == Direction::Up || d == Direction::UpRight || d == Direction::UpLeft;
}

struct Point {
  float x = 0.0f;
  float y = 0.0f;
};

struct Led {
  Point position;
  float radius = 0.0f;   ///< Distance from the hub.
  float bearing = 0.0f;  ///< Bearing from the hub, in turns.
};

struct Strip {
  uint8_t topNode = 0;
  uint8_t bottomNode = 0;
  int16_t topLed = 0;    ///< Frame buffer index of the LED nearest the top node.
  int8_t downwards = 1;  ///< Add to an index to move one LED towards the bottom node.

  Direction descent = Direction::Down;  ///< Direction from the top node to the bottom node.

  /// Frame buffer index of the i-th LED counting down from the top node.
  constexpr int ledFromTop(int i) const { return topLed + downwards * i; }
};

struct Node {
  static constexpr int8_t kNoStrip = -1;

  Point position;
  std::array<int8_t, kDirectionCount> strips{};  ///< Strip index per Direction, or kNoStrip.
  uint8_t degree = 0;                            ///< Number of strips that meet here.
  /// Steps towards the viewer when the wall is read as solid cubes. Relative to the hub, which is 0.
  /// Negating every depth gives the other way to see the same picture, with near and far swapped.
  int8_t depth = 0;
  /// Three strips 120 degrees apart: the near corner of an apparent cube.
  bool cubeCorner = false;

  bool has(Direction d) const { return strip(d) != kNoStrip; }
  int8_t strip(Direction d) const { return strips[static_cast<int>(d)]; }
};

/// Everything animations need to know about where the LEDs are. Built once at startup from the wiring table, after
/// which lookups are plain array reads. `leds` is indexed exactly like the frame buffer.
class Layout {
 public:
  Layout();

  std::array<Led, kLedCount> leds;
  std::array<Strip, kStripCount> strips;
  std::array<Node, kNodeCount> nodes;
  std::array<uint8_t, kNodeCount> cubeCorners{};
  int cubeCornerCount = 0;

  float width = 0.0f;      ///< Node to node, about 5.20.
  float height = 0.0f;     ///< Node to node, 4.
  float maxRadius = 0.0f;  ///< Furthest LED from the hub.
};

}  // namespace chromance
