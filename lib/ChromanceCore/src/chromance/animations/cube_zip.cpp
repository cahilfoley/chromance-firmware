#include "chromance/animations/cube_zip.h"

#include <algorithm>
#include <iterator>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kPitches = static_cast<float>(kPitchesPerStrip);
/// The light speeds up until it is halfway along the path, then slows down for the rest of the trip.
constexpr float kSpeedUpSeconds = 0.9f;
constexpr float kSlowDownSeconds = 1.15f;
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
  clock_ = kSpeedUpSeconds;  // the first cube has nowhere to come from, so it just draws itself
}

float CubeZip::travelled() const {
  // Collapsing, zipping and drawing are one movement, so the light never stops on the way. It starts as gently as a cubic
  // curve, and ends on an exponential one: steep at first, then creeping closer without ever quite stopping. The two meet
  // at the same speed.
  const float path = static_cast<float>(pathLength_);
  const float speedingUp = kFullReach + 0.5f * path;
  if (clock_ < kSpeedUpSeconds) {
    const float t = clock_ / kSpeedUpSeconds;
    return speedingUp * t * t * t;
  }
  const float slowingDown = kFullReach + 0.5f * path + 0.03f;  // aim a hair too far, or the outline would never close
  const float topSpeed = 3.0f * speedingUp / kSpeedUpSeconds;
  return speedingUp + slowingDown * (1.0f - std::exp2(-1.442695f * (topSpeed / slowingDown) * (clock_ - kSpeedUpSeconds)));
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
  if (clock_ > kSpeedUpSeconds + kSlowDownSeconds) {
    aim(stage);
    clock_ = 0.0f;
  }
  frame.clear();

  const float path = static_cast<float>(pathLength_);
  const float head = travelled() - kFullReach;  // along the path. Negative while the cube is still collapsing.
  if (head < 0.0f) drawCube(stage.layout, frame, from_, -head, fromColor_);
  if (head > path) drawCube(stage.layout, frame, to_, std::min(head - path, kFullReach), toColor_);

  // The spark. Its tail follows it into the new cube.
  constexpr float kTail = 1.6f;
  if (head <= 0.0f || head > path + kTail) return;
  const Color color = mix(fromColor_, toColor_, clamp01(head / std::max(path, 1.0f)));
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
