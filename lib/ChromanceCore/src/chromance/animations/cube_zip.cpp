#include "chromance/animations/cube_zip.h"

#include <algorithm>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kPitches = static_cast<float>(kPitchesPerStrip);
constexpr float kCollapseSeconds = 0.6f;
constexpr float kZipSecondsPerStrip = 0.13f;
constexpr float kDrawSeconds = 0.75f;
constexpr float kRestSeconds = 0.8f;
constexpr float kSoftness = 0.25f;                  // strips
constexpr float kFullReach = 2.0f + kSoftness;  // the far corners of a cube are two strips from its middle

void brighten(Color& pixel, const Color& c) {
  pixel = {std::max(pixel.r, c.r), std::max(pixel.g, c.g), std::max(pixel.b, c.b)};
}

/// Light a cube out to a distance from its middle, measured along its edges.
void drawCube(const Layout& layout, Frame& frame, const CubeShape& cube, float reach, const Color& color) {
  const auto draw = [&](const CubeShape::Edge& edge, float start, float level) {
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float inside = reach - start - static_cast<float>(i + 1) / kPitches;
      if (inside <= 0.0f) break;
      // The moving end glows white hot, and cools once the whole cube is there.
      const float heat = clamp01(1.0f - inside / 0.7f) * clamp01((kFullReach - reach) * 3.0f);
      const Color lit = mix(color * std::max(level, heat), palette::kWhite, 0.7f * heat);
      brighten(frame[ledFrom(layout.strips[edge.strip], edge.from, i)], lit * glide(inside / kSoftness));
    }
  };
  for (const auto& edge : cube.inner) draw(edge, 0.0f, 0.5f);
  for (const auto& edge : cube.outline) draw(edge, 1.0f, 1.0f);
}

}  // namespace

void CubeZip::start(Stage& stage) {
  hue_ = stage.random.between(0.0f, 1.0f);
  to_ = cubeAt(stage.layout, stage.layout.cubeCorners[stage.random.below(stage.layout.cubeCornerCount)]);
  from_ = to_;
  toColor_ = fromColor_ = themedRainbow(hue_);
  pathLength_ = 0;
  clock_ = kCollapseSeconds;  // the first cube has nowhere to come from, so it just draws itself
}

void CubeZip::aim(Stage& stage) {
  const Layout& layout = stage.layout;
  from_ = to_;
  fromColor_ = toColor_;
  hue_ = fract(hue_ + 0.17f);
  toColor_ = themedRainbow(hue_);

  // Two strips is hardly a zip, so try for something further away.
  int corner = from_.corner;
  for (int tries = 0; tries < 20; tries++) {
    corner = layout.cubeCorners[stage.random.below(layout.cubeCornerCount)];
    toTarget_.measure(layout, corner);
    if (toTarget_.node(from_.corner) > 2.5f) break;
  }
  to_ = cubeAt(layout, corner);

  pathLength_ = 0;
  int node = from_.corner;
  while (node != corner && pathLength_ < kLongestPath) {
    int options = 0;
    int8_t choice = 0;
    for (const int8_t strip : layout.nodes[node].strips) {
      if (strip == Node::kNoStrip) continue;
      if (toTarget_.node(otherEnd(layout.strips[strip], node)) > toTarget_.node(node) - 0.5f) continue;
      if (stage.random.below(++options) == 0) choice = strip;
    }
    path_[pathLength_++] = {choice, static_cast<int8_t>(node)};
    node = otherEnd(layout.strips[choice], node);
  }
}

void CubeZip::render(Stage& stage, Frame& frame, float dt) {
  const auto zipSeconds = [this] { return kZipSecondsPerStrip * static_cast<float>(pathLength_); };
  clock_ += dt;
  if (clock_ > kCollapseSeconds + zipSeconds() + kDrawSeconds + kRestSeconds) {
    aim(stage);
    clock_ = 0.0f;
  }
  frame.clear();

  const float collapse = clamp01(clock_ / kCollapseSeconds);
  if (collapse < 1.0f) drawCube(stage.layout, frame, from_, kFullReach * (1.0f - collapse * collapse), fromColor_);

  const float sinceArrival = clock_ - kCollapseSeconds - zipSeconds();
  const float drawn = clamp01(sinceArrival / kDrawSeconds);
  if (drawn > 0.0f) {
    drawCube(stage.layout, frame, to_, kFullReach * (1.0f - (1.0f - drawn) * (1.0f - drawn)), toColor_);
  }

  // The spark keeps going at the same speed past the end, so that its tail follows it into the new cube.
  const float head = (clock_ - kCollapseSeconds) / kZipSecondsPerStrip;
  constexpr float kTail = 1.6f;
  if (head <= 0.0f || head > static_cast<float>(pathLength_) + kTail) return;
  const Color color = mix(fromColor_, toColor_, clamp01(head / static_cast<float>(std::max(pathLength_, 1))));
  for (int p = 0; p < pathLength_; p++) {
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float behind = head - static_cast<float>(p) - static_cast<float>(i + 1) / kPitches;
      if (behind <= 0.0f || behind >= kTail) continue;
      const float tail = 1.0f - behind / kTail;
      const Color lit = mix(color, palette::kWhite, clamp01(1.0f - behind / 0.5f)) * (tail * glide(behind / 0.3f));
      brighten(frame[ledFrom(stage.layout.strips[path_[p].strip], path_[p].from, i)], lit);
    }
  }
}

}  // namespace chromance
