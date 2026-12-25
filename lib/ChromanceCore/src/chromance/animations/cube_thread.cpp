#include "chromance/animations/cube_thread.h"

#include <algorithm>

namespace chromance {
namespace {

constexpr float kSoftness = 0.3f;  // strips
constexpr float kInnerLevel = 0.5f;
constexpr float kIntroSeconds = 1.0f;
constexpr float kRestSeconds = 0.35f;

void brighten(Color& pixel, const Color& c) {
  pixel = {std::max(pixel.r, c.r), std::max(pixel.g, c.g), std::max(pixel.b, c.b)};
}

void drawEdge(const Layout& layout, Frame& frame, const CubeShape::Edge& edge, const Color& color) {
  for (int i = 0; i < kLedsPerStrip; i++) brighten(frame[ledFrom(layout.strips[edge.strip], edge.from, i)], color);
}

}  // namespace

void CubeThread::start(Stage& stage) {
  tour_.start(stage);
  knot_ = otherEnd(stage.layout.strips[tour_.to.inner[0].strip], tour_.to.corner);
  aim(stage);
}

void CubeThread::addLoop(const Layout& layout, const CubeShape& cube, int node) {
  int8_t previous = Node::kNoStrip;
  for (int step = 0; step < kLoop; step++) {
    for (const auto& edge : cube.outline) {
      const Strip& strip = layout.strips[edge.strip];
      if (edge.strip == previous || (strip.topNode != node && strip.bottomNode != node)) continue;
      way_[length_++] = {edge.strip, static_cast<int8_t>(node)};
      previous = edge.strip;
      node = otherEnd(strip, node);
      break;
    }
  }
}

void CubeThread::aim(Stage& stage) {
  const Layout& layout = stage.layout;
  tour_.next(stage);
  clock_ = 0.0f;
  length_ = 0;
  addLoop(layout, tour_.from, knot_);

  DistanceField fromKnot;
  fromKnot.measure(layout, knot_);
  int entrance = tour_.to.outline[0].from;
  for (const auto& edge : tour_.to.outline) {
    for (const int node : {static_cast<int>(edge.from), otherEnd(layout.strips[edge.strip], edge.from)}) {
      if (fromKnot.node(node) < fromKnot.node(entrance)) entrance = node;
    }
  }
  length_ += randomWay(stage, knot_, entrance, &way_[length_], kLongestPath);
  addLoop(layout, tour_.to, entrance);
  knot_ = entrance;
}

void CubeThread::render(Stage& stage, Frame& frame, float dt) {
  const Layout& layout = stage.layout;
  frame.clear();
  if (intro_ < kIntroSeconds) {
    intro_ += dt;  // the first cube has nowhere to come from, so it fades in
    const float level = smooth(intro_ / kIntroSeconds);
    for (const auto& edge : tour_.from.inner) drawEdge(layout, frame, edge, tour_.fromColor * (kInnerLevel * level));
    for (const auto& edge : tour_.from.outline) drawEdge(layout, frame, edge, tour_.fromColor * level);
    return;
  }

  constexpr float kLoopLength = static_cast<float>(kLoop);
  const float end = static_cast<float>(length_);
  const float seconds = 1.7f + 0.13f * (end - 2.0f * kLoopLength);
  clock_ += dt;
  const float t = clamp01(clock_ / seconds);
  const float head = lerp(kLoopLength, end + kSoftness, smooth(t));
  const float tail = head - kLoopLength - kSoftness;

  // The three edges inside a cube aren't part of the thread, so they fade.
  const Color oldInside = tour_.fromColor * (kInnerLevel * (1.0f - smooth(t / 0.3f)));
  const Color newInside = tour_.toColor * (kInnerLevel * smooth((t - 0.7f) / 0.3f));
  for (const auto& edge : tour_.from.inner) drawEdge(layout, frame, edge, oldInside);
  for (const auto& edge : tour_.to.inner) drawEdge(layout, frame, edge, newInside);

  const Color color = mix(tour_.fromColor, tour_.toColor, smooth(t));
  for (int p = 0; p < length_; p++) {
    const Strip& strip = layout.strips[way_[p].strip];
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float at = static_cast<float>(p) + static_cast<float>(i + 1) / static_cast<float>(kPitchesPerStrip);
      // In a finished loop the two ends of the thread meet, and must not show.
      const float behindHead = p < kLoop ? kSoftness : head - at;
      const float aheadOfTail = p >= length_ - kLoop ? kSoftness : at - tail;
      const float level = glide(std::min(behindHead, aheadOfTail) * (1.0f / kSoftness));
      if (level > 0.0f) brighten(frame[ledFrom(strip, way_[p].from, i)], color * level);
    }
  }
  if (clock_ > seconds + kRestSeconds) aim(stage);
}

}  // namespace chromance
