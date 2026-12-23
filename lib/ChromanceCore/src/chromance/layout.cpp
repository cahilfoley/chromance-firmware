#include "chromance/layout.h"

#include <algorithm>

namespace chromance {
namespace {

struct LatticePoint {
  int8_t row;
  int8_t column;
};

/// Which way data flows along a strip on the wall.
enum class DataFlow : uint8_t { Down, Up };

struct StripWiring {
  uint8_t channel;
  uint8_t segment;  ///< Position along the channel's daisy chain, from 0.
  uint8_t topNode;
  uint8_t bottomNode;
  DataFlow flow;
};

// The two tables below are the only hand-written description of the hardware. Everything else is derived from them and
// checked by the static_asserts that follow, so a typo is a compile error rather than a strange-looking animation.

constexpr LatticePoint kNodes[kNodeCount] = {
    {0, 5}, {0, 3}, {0, 1},  // 0-2
    {1, 6}, {1, 4}, {1, 2}, {1, 0},  // 3-6
    {2, 5}, {2, 3}, {2, 1},  // 7-9
    {3, 6}, {3, 4}, {3, 2}, {3, 0},  // 10-13
    {4, 5}, {4, 3}, {4, 1},  // 14-16
    {5, 4}, {5, 2},  // 17-18
    {6, 5}, {6, 3}, {6, 1},  // 19-21
    {7, 4}, {7, 2},  // 22-23
    {8, 3},  // 24
};

constexpr DataFlow Down = DataFlow::Down;
constexpr DataFlow Up = DataFlow::Up;

constexpr StripWiring kStrips[kStripCount] = {
    // channel, segment, top node, bottom node, data flow
    {2, 2, 0, 3, Down}, {2, 1, 0, 4, Up}, {1, 9, 1, 4, Down}, {1, 8, 1, 5, Up},  // 0-3
    {1, 3, 2, 5, Down}, {1, 2, 2, 6, Up}, {2, 5, 3, 7, Up}, {3, 10, 4, 7, Up},  // 4-7
    {1, 10, 4, 8, Down}, {1, 7, 5, 8, Up}, {1, 11, 5, 9, Down}, {0, 10, 6, 9, Up},  // 8-11
    {2, 3, 3, 10, Down}, {3, 9, 7, 14, Up}, {2, 0, 4, 11, Up}, {1, 6, 8, 15, Up},  // 12-15
    {1, 4, 5, 12, Down}, {0, 9, 9, 16, Up}, {1, 1, 6, 13, Up}, {2, 4, 10, 14, Down},  // 16-19
    {3, 3, 11, 14, Up}, {3, 4, 11, 15, Down}, {0, 4, 12, 15, Down}, {0, 3, 12, 16, Up},  // 20-23
    {1, 0, 13, 16, Up}, {3, 8, 14, 17, Up}, {0, 5, 15, 17, Down}, {1, 5, 15, 18, Up},  // 24-27
    {0, 8, 16, 18, Up}, {3, 2, 14, 19, Up}, {3, 7, 17, 22, Up}, {3, 5, 15, 20, Down},  // 28-31
    {0, 7, 18, 23, Up}, {0, 2, 16, 21, Up}, {3, 1, 19, 22, Up}, {3, 6, 20, 22, Down},  // 32-35
    {0, 6, 20, 23, Down}, {0, 1, 21, 23, Up}, {3, 0, 22, 24, Up}, {0, 0, 23, 24, Up},  // 36-39
};

constexpr bool everyStripJoinsNeighbours() {
  for (const auto& s : kStrips) {
    const int rows = kNodes[s.bottomNode].row - kNodes[s.topNode].row;
    const int columns = kNodes[s.bottomNode].column - kNodes[s.topNode].column;
    const bool vertical = columns == 0 && rows == 2;
    const bool diagonal = (columns == 1 || columns == -1) && rows == 1;
    if (!vertical && !diagonal) return false;
  }
  return true;
}

constexpr bool everySegmentUsedOnce() {
  bool used[kStripCount] = {};
  for (const auto& s : kStrips) {
    if (s.channel >= kChannelCount) return false;
    if ((s.segment + 1) * kLedsPerStrip > kChannelLengths[s.channel]) return false;
    const int slot = channelOffset(s.channel) / kLedsPerStrip + s.segment;
    if (used[slot]) return false;
    used[slot] = true;
  }
  return true;
}

static_assert(everyStripJoinsNeighbours(), "A strip in kStrips joins two nodes that are not one strip length apart");
static_assert(everySegmentUsedOnce(), "Two strips claim the same LEDs, or a segment is past the end of its channel");
static_assert(channelOffset(kChannelCount) == kLedCount, "Channel lengths do not add up to the LED count");

/// Set to true if the "Layout Test" animation shows red on the right of the wall. This is the only switch needed:
/// directions, turns and coordinates are all worked out from the mirrored columns.
constexpr bool kMirrored = false;

constexpr int columnOffset(LatticePoint p) {
  const int fromHub = p.column - kNodes[kHubNode].column;
  return kMirrored ? -fromHub : fromHub;
}

constexpr float kColumnSpacing = 0.8660254f;  // sqrt(3) / 2
constexpr float kRowSpacing = 0.5f;

constexpr Point toWall(LatticePoint p) {
  return {static_cast<float>(columnOffset(p)) * kColumnSpacing,
          static_cast<float>(p.row - kNodes[kHubNode].row) * kRowSpacing};
}

/// Direction from the top node of a strip to its bottom node.
constexpr Direction descent(const StripWiring& s) {
  const int columns = columnOffset(kNodes[s.bottomNode]) - columnOffset(kNodes[s.topNode]);
  return columns == 0 ? Direction::Down : (columns > 0 ? Direction::DownRight : Direction::DownLeft);
}

Led ledAt(Point p) {
  // atan2 with swapped arguments gives a clockwise bearing from 12:00, because y points down.
  return {p, std::hypot(p.x, p.y), fract(std::atan2(p.x, -p.y) / (2.0f * kPi))};
}

bool isCubeCorner(const Node& node) {
  if (node.degree != 3) return false;
  for (int i = 0; i < kDirectionCount; i++) {
    const auto d = static_cast<Direction>(i);
    if (node.has(d) == node.has(rotate(d, 1))) return false;  // must alternate strip, gap, strip, gap...
  }
  return true;
}

/// Work outwards from the hub. In an isometric drawing, a step up, down-right or down-left moves one way through the
/// cubes' depth, and the three opposite steps move the other way.
void measureDepth(std::array<Node, kNodeCount>& nodes, const std::array<Strip, kStripCount>& strips) {
  std::array<bool, kNodeCount> known{};
  known[kHubNode] = true;
  for (int pass = 0; pass < kNodeCount; pass++) {
    for (const Strip& strip : strips) {
      if (known[strip.topNode] == known[strip.bottomNode]) continue;
      const int8_t change = strip.descent == Direction::Down ? 1 : -1;
      if (known[strip.topNode]) {
        nodes[strip.bottomNode].depth = static_cast<int8_t>(nodes[strip.topNode].depth + change);
      } else {
        nodes[strip.topNode].depth = static_cast<int8_t>(nodes[strip.bottomNode].depth - change);
      }
      known[strip.topNode] = known[strip.bottomNode] = true;
    }
  }
}

}  // namespace

Layout::Layout() {
  Point low;
  Point high;
  for (int i = 0; i < kNodeCount; i++) {
    nodes[i].position = toWall(kNodes[i]);
    nodes[i].strips.fill(Node::kNoStrip);
    low = {std::min(low.x, nodes[i].position.x), std::min(low.y, nodes[i].position.y)};
    high = {std::max(high.x, nodes[i].position.x), std::max(high.y, nodes[i].position.y)};
  }
  width = high.x - low.x;
  height = high.y - low.y;

  for (int i = 0; i < kStripCount; i++) {
    const StripWiring& wiring = kStrips[i];
    Strip& strip = strips[i];

    const int firstLed = channelOffset(wiring.channel) + wiring.segment * kLedsPerStrip;
    const bool down = wiring.flow == DataFlow::Down;
    strip.topNode = wiring.topNode;
    strip.bottomNode = wiring.bottomNode;
    strip.topLed = static_cast<int16_t>(down ? firstLed : firstLed + kLedsPerStrip - 1);
    strip.downwards = down ? 1 : -1;

    const Direction direction = descent(wiring);
    strip.descent = direction;
    nodes[wiring.topNode].strips[static_cast<int>(direction)] = static_cast<int8_t>(i);
    nodes[wiring.bottomNode].strips[static_cast<int>(opposite(direction))] = static_cast<int8_t>(i);
    nodes[wiring.topNode].degree++;
    nodes[wiring.bottomNode].degree++;

    const Point top = nodes[wiring.topNode].position;
    const Point bottom = nodes[wiring.bottomNode].position;
    for (int j = 0; j < kLedsPerStrip; j++) {
      const float t = static_cast<float>(j + 1) / static_cast<float>(kPitchesPerStrip);
      Led& led = leds[strip.ledFromTop(j)];
      led = ledAt({lerp(top.x, bottom.x, t), lerp(top.y, bottom.y, t)});
      maxRadius = std::max(maxRadius, led.radius);
    }
  }

  measureDepth(nodes, strips);
  for (int i = 0; i < kNodeCount; i++) {
    nodes[i].cubeCorner = isCubeCorner(nodes[i]);
    if (nodes[i].cubeCorner) cubeCorners[cubeCornerCount++] = static_cast<uint8_t>(i);
  }
}

}  // namespace chromance
