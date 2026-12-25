#include "chromance/strip_graph.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace chromance {

int8_t stripBetween(const Layout& layout, int a, int b) {
  for (const int8_t s : layout.nodes[a].strips) {
    if (s != Node::kNoStrip && otherEnd(layout.strips[s], a) == b) return s;
  }
  return Node::kNoStrip;
}

namespace {

int8_t randomWay(Stage& stage, int node, std::initializer_list<Direction> directions) {
  int8_t choice = Node::kNoStrip;
  int options = 0;
  for (const Direction d : directions) {
    const int8_t strip = stage.layout.nodes[node].strip(d);
    if (strip != Node::kNoStrip && stage.random.below(++options) == 0) choice = strip;
  }
  return choice;
}

}  // namespace

int8_t randomWayDown(Stage& stage, int node) {
  return randomWay(stage, node, {Direction::DownLeft, Direction::Down, Direction::DownRight});
}

int8_t randomWayUp(Stage& stage, int node) {
  return randomWay(stage, node, {Direction::UpLeft, Direction::Up, Direction::UpRight});
}

void paintSpan(Frame& frame, const Strip& strip, int node, float from, float to, const Color& color) {
  // LED k sits k pitches from the node and covers half a pitch either side.
  const int first = std::max(1, static_cast<int>(from + 0.5f));
  const int last = std::min(kLedsPerStrip, static_cast<int>(to + 0.5f));
  for (int k = first; k <= last; k++) {
    const float centre = static_cast<float>(k);
    const float coverage = std::min(to, centre + 0.5f) - std::max(from, centre - 0.5f);
    if (coverage > 0.0f) frame.add(ledFrom(strip, node, k - 1), color * coverage);
  }
}

void paintSoftSpan(Frame& frame, const Strip& strip, int node, SoftFront from, SoftFront to, const Color& color) {
  const auto filled = [](const SoftFront& front, float led) { return glide((front.position - led) / front.softness); };
  const int first = std::max(1, static_cast<int>(from.position - from.softness));
  const int last = std::min(kLedsPerStrip, static_cast<int>(to.position));
  for (int k = first; k <= last; k++) {
    const float gain = filled(to, static_cast<float>(k)) - filled(from, static_cast<float>(k));
    if (gain > 0.0f) frame.add(ledFrom(strip, node, k - 1), color * gain);
  }
}

void DistanceField::measure(const Layout& layout, int source, int secondSource) {
  Lengths lengths;
  lengths.fill(1.0f);
  measure(layout, source, lengths, secondSource);
}

void DistanceField::measure(const Layout& layout, int source, const Lengths& lengths, int secondSource) {
  constexpr float kUnreached = 1e6f;
  nodes_.fill(kUnreached);
  nodes_[source] = 0.0f;
  if (secondSource >= 0) nodes_[secondSource] = 0.0f;

  // Keep taking shortcuts until there are none left. With 40 strips this settles in a handful of passes.
  for (bool changed = true; changed;) {
    changed = false;
    for (int s = 0; s < kStripCount; s++) {
      float& top = nodes_[layout.strips[s].topNode];
      float& bottom = nodes_[layout.strips[s].bottomNode];
      if (top + lengths[s] < bottom) {
        bottom = top + lengths[s];
        changed = true;
      } else if (bottom + lengths[s] < top) {
        top = bottom + lengths[s];
        changed = true;
      }
    }
  }

  furthest_ = 0.0f;
  for (int s = 0; s < kStripCount; s++) {
    const Strip& strip = layout.strips[s];
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float along = static_cast<float>(i + 1) / static_cast<float>(kPitchesPerStrip);
      const float distance = std::min(nodes_[strip.topNode] + along * lengths[s],
                                      nodes_[strip.bottomNode] + (1.0f - along) * lengths[s]);
      leds_[strip.ledFromTop(i)] = distance;
      furthest_ = std::max(furthest_, distance);
    }
  }
}

}  // namespace chromance
