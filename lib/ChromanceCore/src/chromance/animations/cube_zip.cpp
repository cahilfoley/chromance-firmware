#include "chromance/animations/cube_zip.h"

#include <algorithm>
#include <iterator>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kPitches = static_cast<float>(kPitchesPerStrip);
// Three moves, each of which starts and ends gently: the cube collapses, the spark zips, the next cube opens.
constexpr float kCollapseSeconds = 0.7f;
constexpr float kZipSeconds = 0.35f;
constexpr float kZipSecondsPerStrip = 0.1f;
constexpr float kOpenSeconds = 0.85f;
constexpr float kRestSeconds = 0.35f;
constexpr float kSoftness = 0.25f;                  // strips
constexpr float kFullReach = 2.0f + kSoftness;  // the far corners of a cube are two strips from its middle
constexpr float kEmber = 0.42f;                 // what is left of a cube between two moves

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

const CubeZip::Config kRainbowZip = {nullptr, 0};
const CubeZip::Config kChristmasZip = {palette::kChristmasCubes, static_cast<int>(std::size(palette::kChristmasCubes))};

Color CubeZip::nextColor() {
  if (config_.colorCount > 0) return config_.colors[colorIndex_++ % config_.colorCount];
  hue_ = fract(hue_ + 0.17f);
  return themedRainbow(hue_);
}

void CubeZip::start(Stage& stage) {
  hue_ = stage.random.between(0.0f, 1.0f);
  to_ = cubeAt(stage.layout, stage.layout.cubeCorners[stage.random.below(stage.layout.cubeCornerCount)]);
  from_ = to_;
  recent_[0] = static_cast<int8_t>(to_.corner);
  visits_ = 1;
  toColor_ = fromColor_ = nextColor();
  pathLength_ = 0;
  clock_ = kCollapseSeconds + zipSeconds();  // the first cube has nowhere to come from, so it just draws itself
}

float CubeZip::zipSeconds() const {
  return pathLength_ == 0 ? 0.0f : kZipSeconds + kZipSecondsPerStrip * static_cast<float>(pathLength_);
}

float CubeZip::headAt(float clock) const {
  if (pathLength_ == 0) return 0.0f;
  return static_cast<float>(pathLength_) * smoother((clock - kCollapseSeconds) / zipSeconds());
}

int CubeZip::pickCorner(Stage& stage) {
  // Long trips look best, but only a few cubes are far apart. Insisting on them would mean going back and forth between
  // the top corners, so they are only more likely, and the latest cubes are left out.
  constexpr int kLongTripWeight = 3;
  DistanceField fromHere;
  fromHere.measure(stage.layout, from_.corner);
  int choice = from_.corner;
  int total = 0;
  for (int c = 0; c < stage.layout.cubeCornerCount; c++) {
    const int corner = stage.layout.cubeCorners[c];
    const auto end = recent_.begin() + std::min(visits_, kRemembered);
    if (std::find(recent_.begin(), end, corner) != end) continue;
    const int weight = fromHere.node(corner) > 2.5f ? kLongTripWeight : 1;
    total += weight;
    if (stage.random.below(total) < weight) choice = corner;
  }
  recent_[visits_++ % kRemembered] = static_cast<int8_t>(choice);
  return choice;
}

void CubeZip::aim(Stage& stage) {
  const Layout& layout = stage.layout;
  from_ = to_;
  fromColor_ = toColor_;
  toColor_ = nextColor();

  const int corner = pickCorner(stage);
  toTarget_.measure(layout, corner);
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
  clock_ += dt;
  if (clock_ > kCollapseSeconds + zipSeconds() + kOpenSeconds + kRestSeconds) {
    aim(stage);
    clock_ = 0.0f;
  }
  frame.clear();

  const float path = static_cast<float>(pathLength_);
  const float head = headAt(clock_);

  // The old cube winds up slowly and snaps shut to an ember, which goes out as the spark leaves.
  const float collapse = clamp01(clock_ / kCollapseSeconds);
  const float closed = smoother(collapse * (0.5f + 0.5f * collapse));
  const float remains = lerp(kFullReach, kEmber, closed) * (1.0f - smooth(head / 0.8f));
  if (pathLength_ > 0 && remains > 0.0f) drawCube(stage.layout, frame, from_, remains, fromColor_);

  // The new one starts as an ember when the spark gets there, opens quickly and takes its time over the last bit.
  const float open = clamp01((clock_ - kCollapseSeconds - zipSeconds()) / kOpenSeconds);
  const float opened = smoother(open * (1.5f - 0.5f * open));
  const float arrived = smooth(1.0f - (path - head) / 0.8f);
  if (arrived > 0.0f) drawCube(stage.layout, frame, to_, arrived * lerp(kEmber, kFullReach, opened), toColor_);

  // The spark's tail is where it was a moment ago, so it stretches with speed and closes up when the spark stops.
  constexpr float kTailSeconds = 0.16f;
  const float tail = head - headAt(clock_ - kTailSeconds);
  if (tail < 0.02f) return;
  const Color color = mix(fromColor_, toColor_, head / path);
  const float strength = clamp01(tail / 0.4f);
  for (int p = 0; p < pathLength_; p++) {
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float behind = head - static_cast<float>(p) - static_cast<float>(i + 1) / kPitches;
      if (behind <= 0.0f || behind >= tail) continue;
      const float level = strength * (1.0f - behind / tail) * glide(behind / 0.3f);
      brighten(frame[ledFrom(stage.layout.strips[path_[p].strip], path_[p].from, i)],
               mix(color, palette::kWhite, clamp01(1.0f - behind / 0.5f)) * level);
    }
  }
}

}  // namespace chromance
