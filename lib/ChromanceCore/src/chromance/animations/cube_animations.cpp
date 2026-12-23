#include "chromance/animations/cube_animations.h"

#include <algorithm>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kHopSeconds = 0.7f;
constexpr float kRestSeconds = 0.45f;
constexpr float kInnerLevel = 0.55f;  ///< The three inner edges are dimmer than the outline.

/// Which of the three axes a strip lies along.
int axisOf(const Strip& strip) {
  return strip.descent == Direction::Down ? 0 : (strip.descent == Direction::DownLeft ? 1 : 2);
}

}  // namespace

void SolidCubes::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kLampPeriod = 7.0f;
  constexpr float kFlipPeriod = 19.0f;
  constexpr float kHuePeriod = 90.0f;
  constexpr float kDepthRange = 2.0f;

  lamp_ = fract(lamp_ + dt / kLampPeriod);
  flip_ = fract(flip_ + dt / kFlipPeriod);
  hue_ = fract(hue_ + dt / kHuePeriod);
  const float swing = sinTurns(flip_);

  // Lit and shaded edges get contrasting hues, like a warm lamp against a cool room. The LEDs' gamma makes anything
  // below about 0.4 very dark, so shaded edges stay above that and the shape never disappears.
  const Color lit = themedRainbow(hue_);
  const Color shaded = themedRainbow(hue_ + 0.5f);

  for (const Strip& strip : stage.layout.strips) {
    const float facing = 0.5f + 0.5f * sinTurns(lamp_ + static_cast<float>(axisOf(strip)) / 3.0f);
    const Color color = mix(shaded * 0.55f, lit, facing * facing);
    const float top = static_cast<float>(stage.layout.nodes[strip.topNode].depth);
    const float bottom = static_cast<float>(stage.layout.nodes[strip.bottomNode].depth);
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float along = static_cast<float>(i + 1) / static_cast<float>(kPitchesPerStrip);
      const float nearness = clamp01(0.5f + 0.5f * swing * lerp(top, bottom, along) / kDepthRange);
      frame[strip.ledFromTop(i)] = color * lerp(0.65f, 1.0f, nearness);
    }
  }
}

CubeHop::Cube CubeHop::buildCube(const Layout& layout, int corner) {
  // The nodes one hop from the corner end the inner edges. The outline is every pair of strips joining two of those.
  Cube cube;
  std::array<int, kNodeCount> touches{};
  for (const int8_t s : layout.nodes[corner].strips) {
    if (s == Node::kNoStrip) continue;
    cube.level[s] = kInnerLevel;
    const int middle = otherEnd(layout.strips[s], corner);
    for (const int8_t t : layout.nodes[middle].strips) {
      if (t != Node::kNoStrip && t != s) touches[otherEnd(layout.strips[t], middle)]++;
    }
  }
  for (const int8_t s : layout.nodes[corner].strips) {
    if (s == Node::kNoStrip) continue;
    const int middle = otherEnd(layout.strips[s], corner);
    for (const int8_t t : layout.nodes[middle].strips) {
      if (t != Node::kNoStrip && t != s && touches[otherEnd(layout.strips[t], middle)] == 2) cube.level[t] = 1.0f;
    }
  }
  return cube;
}

void CubeHop::start(Stage& stage) {
  corner_ = stage.layout.cubeCorners[stage.random.below(stage.layout.cubeCornerCount)];
  previousCorner_ = -1;
  cube_ = buildCube(stage.layout, corner_);
  color_ = themedRainbow(hue_);
  hop(stage);
}

void CubeHop::hop(Stage& stage) {
  // Neighbours that share exactly one strip sit side by side. Ones that share more overlap: hopping to one of those now
  // and then turns the picture inside out.
  const bool flip = stage.random.below(5) == 0;
  int options = 0;
  int next = corner_;
  int hinge = 0;
  Cube nextCube = cube_;
  for (int c = 0; c < stage.layout.cubeCornerCount; c++) {
    const int candidate = stage.layout.cubeCorners[c];
    if (candidate == corner_ || candidate == previousCorner_) continue;
    const Cube cube = buildCube(stage.layout, candidate);
    int shared = 0;
    int sharedStrip = 0;
    for (int s = 0; s < kStripCount; s++) {
      if (cube.level[s] > 0.0f && cube_.level[s] > 0.0f) {
        shared++;
        sharedStrip = s;
      }
    }
    if (shared == 0 || (shared > 1) != flip) continue;
    if (stage.random.below(++options) != 0) continue;  // every option ends up equally likely
    next = candidate;
    nextCube = cube;
    hinge = sharedStrip;
  }

  clock_ = 0.0f;
  if (options == 0) return;  // nowhere to go this time

  previousCorner_ = corner_;
  previousCube_ = cube_;
  previousColor_ = color_;
  corner_ = next;
  cube_ = nextCube;
  hue_ = fract(hue_ + 0.09f);
  color_ = themedRainbow(hue_);
  fromEdge_.measure(stage.layout, stage.layout.strips[hinge].topNode, stage.layout.strips[hinge].bottomNode);
}

void CubeHop::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kCubeReach = 2.6f;  // furthest any part of a cube is from one of its edges, plus the soft front
  constexpr float kSoftness = 0.3f;

  clock_ += dt;
  if (clock_ > kHopSeconds + kRestSeconds) hop(stage);

  const float t = clamp01(clock_ / kHopSeconds);
  const float eased = t * t * (3.0f - 2.0f * t);
  // The old cube drains into the shared edge during the first half, and the new one grows out of it during the second.
  const float oldReach = (1.0f - 2.0f * eased) * kCubeReach;
  const float newReach = (2.0f * eased - 1.0f) * kCubeReach;

  frame.fade(dt, 0.12f);
  for (int s = 0; s < kStripCount; s++) {
    const float before = previousCube_.level[s];
    const float after = cube_.level[s];
    if (before <= 0.0f && after <= 0.0f) continue;
    for (int i = 0; i < kLedsPerStrip; i++) {
      const int led = stage.layout.strips[s].ledFromTop(i);
      const float distance = fromEdge_.led(led);
      const float oldLevel = before * clamp01((oldReach - distance) / kSoftness);
      const float newLevel = after * clamp01((newReach - distance) / kSoftness);
      const Color light = previousColor_ * oldLevel + color_ * newLevel;
      Color& pixel = frame[led];
      pixel = {std::max(pixel.r, light.r), std::max(pixel.g, light.g), std::max(pixel.b, light.b)};
    }
  }
}

}  // namespace chromance
