#include "chromance/animations/cube_zip.h"

#include <algorithm>
#include <iterator>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kPitches = static_cast<float>(kPitchesPerStrip);
constexpr float kSoftness = 0.25f;                  // strips
constexpr float kFullReach = 2.0f + kSoftness;  // the far corners of a cube are two strips from its middle
constexpr float kUnfoldReach = 3.0f + kSoftness;  // and three strips from the corner opposite

void brighten(Color& pixel, const Color& c) {
  pixel = {std::max(pixel.r, c.r), std::max(pixel.g, c.g), std::max(pixel.b, c.b)};
}

/// Light the part of a cube that is within reach. `distanceTo(edge, start, i)` says how far away an LED is, where `start` is
/// the distance from the cube's middle to the beginning of that edge.
template <typename Distance>
void drawCube(const Layout& layout, Frame& frame, const CubeShape& cube, float reach, float fullReach, const Color& color,
              const Distance& distanceTo) {
  const auto draw = [&](const CubeShape::Edge& edge, float start, float level) {
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float inside = reach - distanceTo(edge, start, i);
      if (inside <= 0.0f) continue;
      // The moving end glows white hot, and cools once the whole cube is there.
      const float heat = clamp01(1.0f - inside / 0.7f) * clamp01((fullReach - reach) * 3.0f);
      const Color lit = mix(color * std::max(level, heat), palette::kWhite, 0.7f * heat);
      brighten(frame[ledFrom(layout.strips[edge.strip], edge.from, i)], lit * glide(inside / kSoftness));
    }
  };
  for (const auto& edge : cube.inner) draw(edge, 0.0f, 0.5f);
  for (const auto& edge : cube.outline) draw(edge, 1.0f, 1.0f);
}

float fromMiddle(const CubeShape::Edge&, float start, int i) { return start + static_cast<float>(i + 1) / kPitches; }

}  // namespace

namespace {

float steady(float t) { return clamp01(t); }
float gentle(float t) { return smooth(t); }
float speedUp(float t) {
  t = clamp01(t);
  return t * t;
}
float slowDown(float t) {
  const float left = 1.0f - clamp01(t);
  return 1.0f - left * left * left;
}
float slowDownHard(float t) {
  const float left = 1.0f - clamp01(t);
  return 1.0f - left * left * left * left;
}

/// Slows down hard, but gets there while it is still creeping.
float creepIn(float t) {
  constexpr float kCut = 0.68f;  // leaves out the very last bit of slowDown()
  return slowDown(clamp01(t) * kCut) / (1.0f - (1.0f - kCut) * (1.0f - kCut) * (1.0f - kCut));
}
/// Starts softly but soon gets going, then takes its time over the last bit.
float bloom(float t) {
  t = clamp01(t);
  return smooth(t * (1.8f - 0.8f * t));
}

/// One movement: the spark leaves as fast as the cube collapses, and the next cube opens as fast as the spark arrives.
constexpr CubeZip::Motion kFlow = {0.5f, speedUp, 0.08f, 0.0f, 0.105f, steady, 0.16f, 0.0f, 0.95f, slowDownHard, 0.15f, false};
/// Three moves that each start and end gently, but the next one is off before the last one has finished.
constexpr CubeZip::Motion kRelay = {0.6f, gentle, 0.2f, 0.3f, 0.09f, gentle, 0.16f, 0.2f, 0.85f, slowDown, 0.25f, false};
/// The spark leaves while most of the cube is still there, and trails a long tail that pours into the next one.
constexpr CubeZip::Motion kComet = {0.75f, gentle, 0.5f, 0.55f, 0.09f, gentle, 0.38f, 0.45f, 1.0f, slowDown, 0.15f, false};
/// The cube snaps shut and flings the spark out. It slows down hard, and the next cube opens around it as it creeps in.
constexpr CubeZip::Motion kWhip = {0.42f, speedUp, 0.06f, 0.4f, 0.15f, slowDown, 0.24f, 0.45f, 0.95f, slowDown, 0.2f, false};
/// Like Whip, but the next cube waits until the spark is in its middle.
constexpr CubeZip::Motion kWhipCentre = {0.42f, speedUp, 0.06f, 0.35f, 0.14f, creepIn, 0.24f, 0.08f, 0.9f, bloom, 0.2f, false};
/// Like Whip, but the spark stops at the first corner of the next cube, which unfolds from there.
constexpr CubeZip::Motion kWhipUnfold = {0.42f, speedUp, 0.06f, 0.35f, 0.14f, creepIn, 0.24f, 0.08f, 1.1f, bloom, 0.2f, true};

}  // namespace

const CubeZip::Config kRainbowZip = {nullptr, 0, kFlow};
const CubeZip::Config kChristmasZip = {
    palette::kChristmasCubes, static_cast<int>(std::size(palette::kChristmasCubes)), kFlow};
const CubeZip::Config kRelayZip = {nullptr, 0, kRelay};
const CubeZip::Config kCometZip = {nullptr, 0, kComet};
const CubeZip::Config kWhipZip = {nullptr, 0, kWhip};
const CubeZip::Config kWhipCentreZip = {nullptr, 0, kWhipCentre};
const CubeZip::Config kWhipUnfoldZip = {nullptr, 0, kWhipUnfold};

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
  measureCube(stage.layout, to_.corner);
  clock_ = openStart();  // the first cube has nowhere to come from, so it just draws itself
}

float CubeZip::zipSeconds() const {
  return config_.motion.zipSeconds + config_.motion.zipSecondsPerStrip * static_cast<float>(pathLength_);
}

float CubeZip::openStart() const { return zipStart() + zipSeconds() - config_.motion.openLead; }

float CubeZip::headAt(float clock) const {
  if (pathLength_ == 0) return 0.0f;
  return static_cast<float>(pathLength_) * config_.motion.zip((clock - zipStart()) / zipSeconds());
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

void CubeZip::measureCube(const Layout& layout, int source) {
  DistanceField::Lengths lengths;
  lengths.fill(100.0f);  // too far to go round by any other strip
  for (const auto& edge : to_.inner) lengths[edge.strip] = 1.0f;
  for (const auto& edge : to_.outline) lengths[edge.strip] = 1.0f;
  distances_.measure(layout, source, lengths);
}

void CubeZip::aim(Stage& stage) {
  const Layout& layout = stage.layout;
  from_ = to_;
  fromColor_ = toColor_;
  toColor_ = nextColor();

  const int corner = pickCorner(stage);
  distances_.measure(layout, corner);
  to_ = cubeAt(layout, corner);

  pathLength_ = 0;
  int node = from_.corner;
  const auto touchesCube = [&](int n) {
    return std::any_of(to_.outline.begin(), to_.outline.end(), [&](const CubeShape::Edge& edge) {
      return layout.strips[edge.strip].topNode == n || layout.strips[edge.strip].bottomNode == n;
    });
  };
  while (node != corner && pathLength_ < kLongestPath) {
    int options = 0;
    int8_t choice = 0;
    for (const int8_t strip : layout.nodes[node].strips) {
      if (strip == Node::kNoStrip) continue;
      if (distances_.node(otherEnd(layout.strips[strip], node)) > distances_.node(node) - 0.5f) continue;
      if (stage.random.below(++options) == 0) choice = strip;
    }
    path_[pathLength_++] = {choice, static_cast<int8_t>(node)};
    node = otherEnd(layout.strips[choice], node);
    if (config_.motion.unfold && touchesCube(node)) break;
  }
  measureCube(layout, node);
}

void CubeZip::render(Stage& stage, Frame& frame, float dt) {
  clock_ += dt;
  const Motion& motion = config_.motion;
  if (clock_ > openStart() + motion.openSeconds + motion.restSeconds) {
    aim(stage);
    clock_ = 0.0f;
  }
  frame.clear();

  const float path = static_cast<float>(pathLength_);
  const float head = headAt(clock_);

  const float remains = kFullReach * (1.0f - motion.collapse(clock_ / motion.collapseSeconds));
  if (pathLength_ > 0 && remains > 0.0f) {
    drawCube(stage.layout, frame, from_, remains, kFullReach, fromColor_, fromMiddle);
  }

  const float fullReach = motion.unfold ? kUnfoldReach : kFullReach;
  const float reach = fullReach * motion.open((clock_ - openStart()) / motion.openSeconds);
  if (reach > 0.0f) {
    drawCube(stage.layout, frame, to_, reach, fullReach, toColor_, [&](const CubeShape::Edge& edge, float, int i) {
      return distances_.led(ledFrom(stage.layout.strips[edge.strip], edge.from, i));
    });
  }

  // The spark's tail is where it was a moment ago, so it stretches with speed and closes up as the spark slows down. Some
  // of it always stays, or the spark would go out just before the next cube takes over.
  constexpr float kShortestTail = 0.5f;
  const float handedOver = clamp01((clock_ - openStart()) / 0.2f);
  const float tail = std::max(head - headAt(clock_ - motion.tailSeconds), kShortestTail * (1.0f - handedOver));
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
