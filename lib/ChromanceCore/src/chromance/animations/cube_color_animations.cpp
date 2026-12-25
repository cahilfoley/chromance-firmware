#include "chromance/animations/cube_color_animations.h"

#include <algorithm>
#include <iterator>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kPitches = static_cast<float>(kPitchesPerStrip);

/// Fill the frame from `shade(side, led index, position along the strip from its top)`. An edge that two cubes share gets
/// an even blend of both.
template <typename Shade>
void paintCubes(const Layout& layout, const SolidCubeWall& wall, Frame& frame, Shade shade) {
  for (int s = 0; s < kStripCount; s++) {
    const auto& sides = wall.sides[s];
    for (int i = 0; i < kLedsPerStrip; i++) {
      const int led = layout.strips[s].ledFromTop(i);
      const float along = static_cast<float>(i + 1) / kPitches;
      const Color color = shade(sides[0], led, along);
      frame[led] = sides[1].cube == SolidCubeWall::kNoCube ? color : mixLight(color, shade(sides[1], led, along), 0.5f);
    }
  }
}

}  // namespace

// ---------------------------------------------------------------- Cube Stack

void CubeStack::start(Stage& stage) {
  wall_.emplace(stage.layout);
  hue_ = stage.random.between(0.0f, 1.0f);
}

void CubeStack::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kStagger = 0.65f;
  constexpr float kFillSeconds = 0.9f;
  constexpr float kStacked = kStagger * (SolidCubeWall::kCubeCount - 1) + kFillSeconds;
  constexpr float kSweepSeconds = 1.6f;
  constexpr float kDrainStart = kStacked + kSweepSeconds + 0.4f;
  constexpr float kDrainSeconds = 1.6f;
  constexpr float kPauseSeconds = 0.3f;
  constexpr float kSoftness = 0.3f;
  // The ESP32 divides slowly, so everything that runs once per LED multiplies.
  constexpr float kPerSoftness = 1.0f / kSoftness;
  constexpr float kPerSweep = 1.0f / 0.7f;

  clock_ += dt;
  if (clock_ > kDrainStart + kDrainSeconds + kPauseSeconds) {
    clock_ = 0.0f;
    hue_ = fract(hue_ + 0.37f);
  }

  const float bottom = stage.layout.height * 0.5f;
  const float sweep = bottom + 0.8f - (stage.layout.height + 1.6f) * (clock_ - kStacked) / kSweepSeconds;
  const float drain = -bottom - kSoftness + (stage.layout.height + kSoftness) * smooth((clock_ - kDrainStart) / kDrainSeconds);

  std::array<Color, SolidCubeWall::kCubeCount> colors;
  std::array<float, SolidCubeWall::kCubeCount> surfaces;  // height that the light has risen to in each cube
  std::array<float, SolidCubeWall::kCubeCount> rising;    // from 1 to 0 as each cube fills up
  for (int c = 0; c < SolidCubeWall::kCubeCount; c++) {
    colors[c] = themedRainbow(hue_ + static_cast<float>(c) * 0.09f);
    const float middle = stage.layout.nodes[wall_->middles[c]].position.y;
    surfaces[c] = middle + 1.0f - (2.0f + kSoftness) * smooth((clock_ - static_cast<float>(c) * kStagger) / kFillSeconds);
    rising[c] = clamp01((surfaces[c] - (middle - 1.0f - kSoftness)) / 0.4f);
  }

  paintCubes(stage.layout, *wall_, frame, [&](const SolidCubeWall::Side& side, int led, float) {
    const float y = stage.layout.leds[led].position.y;
    const float below = (y - surfaces[side.cube]) * kPerSoftness;
    const float undrained = (y - drain) * kPerSoftness;
    if (below <= 0.0f || undrained <= 0.0f) return Color{};
    const float lit = glide(below) * glide(undrained);
    // The surface shines while it is still rising, and so does the band that sweeps over the finished stack.
    const float surface = 0.5f * rising[side.cube] * clamp01(1.0f - std::fabs(below - 1.0f) * 0.4f);
    const float shine = std::max(surface, 0.8f * smooth(1.0f - std::fabs(y - sweep) * kPerSweep));
    return mix(colors[side.cube] * (side.inner ? 0.62f : 0.95f), palette::kWhite, shine) * lit;
  });
}

// ---------------------------------------------------------------- Cube Disco

namespace {

constexpr Color kDiscoColors[] = {Color(1.0f, 0.0f, 0.45f), Color(1.0f, 0.45f, 0.0f), Color(0.0f, 0.85f, 0.9f),
                                  Color(0.45f, 0.0f, 1.0f), Color(0.35f, 1.0f, 0.0f), Color(0.0f, 0.3f, 1.0f),
                                  Color(1.0f, 0.0f, 0.05f), Color(1.0f, 0.75f, 0.0f)};
constexpr int kDiscoColorCount = static_cast<int>(std::size(kDiscoColors));
static_assert(kDiscoColorCount > SolidCubeWall::kCubeCount, "There must always be a colour to spare");

}  // namespace

void CubeDisco::start(Stage& stage) {
  wall_.emplace(stage.layout);
  for (int c = 0; c < SolidCubeWall::kCubeCount; c++) tiles_[c] = {c % kDiscoColorCount, c % kDiscoColorCount, 10.0f};
  untilBeat_ = 0.5f;
}

void CubeDisco::beat(Stage& stage) {
  // Two or three cubes change.
  for (int changes = 2 + stage.random.below(2); changes > 0; changes--) {
    Tile& tile = tiles_[stage.random.below(SolidCubeWall::kCubeCount)];
    if (tile.age < 0.01f) continue;  // already picked on this beat
    tile.lastColor = tile.color;
    // One that isn't on the wall yet, so that every cube stays a different colour.
    int color = 0;
    do {
      color = stage.random.below(kDiscoColorCount);
    } while (std::any_of(tiles_.begin(), tiles_.end(), [color](const Tile& t) { return t.color == color; }));
    tile.color = color;
    tile.age = 0.0f;
  }
}

void CubeDisco::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kBeatSeconds = 0.6f;
  constexpr float kSwapSeconds = 0.14f;

  for (Tile& tile : tiles_) tile.age = std::min(tile.age + dt, 10.0f);
  untilBeat_ -= dt;
  if (untilBeat_ <= 0.0f) {
    untilBeat_ += kBeatSeconds;
    beat(stage);
  }

  std::array<Color, SolidCubeWall::kCubeCount> colors;
  for (int c = 0; c < SolidCubeWall::kCubeCount; c++) {
    const Tile& tile = tiles_[c];
    const float swap = smooth(tile.age / kSwapSeconds);
    // A cube that has just changed kicks brighter than the others, then settles.
    const float kick = swap * std::exp2(-tile.age / 0.22f);
    colors[c] = mix(mixLight(kDiscoColors[tile.lastColor], kDiscoColors[tile.color], swap) * (0.68f + 0.32f * kick),
                    palette::kWhite, 0.25f * kick);
  }
  paintCubes(stage.layout, *wall_, frame, [&](const SolidCubeWall::Side& side, int, float) {
    return colors[side.cube] * (side.inner ? 0.75f : 1.0f);
  });
}

// ---------------------------------------------------------------- Cube Spin

void CubeSpin::start(Stage& stage) {
  wall_.emplace(stage.layout);
  hue_ = stage.random.between(0.0f, 1.0f);
}

void CubeSpin::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kTurnSeconds = 2.4f;
  constexpr float kHueSeconds = 60.0f;

  turn_ = fract(turn_ + dt / kTurnSeconds);
  hue_ = fract(hue_ + dt / kHueSeconds);

  std::array<Color, SolidCubeWall::kCubeCount> beams;
  std::array<Color, SolidCubeWall::kCubeCount> shades;
  for (int c = 0; c < SolidCubeWall::kCubeCount; c++) {
    const float hue = hue_ + static_cast<float>(c) * 0.13f;
    beams[c] = mix(themedRainbow(hue), palette::kWhite, 0.12f);
    shades[c] = themedRainbow(hue + 0.12f) * 0.36f;
  }
  paintCubes(stage.layout, *wall_, frame, [&](const SolidCubeWall::Side& side, int, float along) {
    // Bright at the front of the beam, with a tail that fades around the rest of the cube.
    const float bearing = side.bearing + side.bearingChange * along;
    const float behind = fract(turn_ + static_cast<float>(side.cube) * 0.31f - bearing);
    const float front = smooth((1.0f - behind) * 9.0f);
    const float tail = (1.0f - behind) * (1.0f - behind);
    return mix(shades[side.cube], beams[side.cube], front * tail);
  });
}

// ---------------------------------------------------------------- Cube Swing

void CubeSwing::start(Stage& stage) {
  // The only three cubes that don't touch each other.
  constexpr int kCorners[kCubes] = {9, 7, 20};
  hue_ = stage.random.between(0.0f, 1.0f);
  const Layout& layout = stage.layout;
  for (int c = 0; c < kCubes; c++) {
    const Point middle = layout.nodes[kCorners[c]].position;
    int count = 0;
    for (const auto& edge : cubeAt(layout, kCorners[c]).outline) {
      for (int i = 0; i < kLedsPerStrip; i++) {
        const int led = layout.strips[edge.strip].ledFromTop(i);
        const Point p = layout.leds[led].position;
        outlines_[c].leds[count] = static_cast<int16_t>(led);
        const float bearing = 6.0f * fract(std::atan2(p.x - middle.x, middle.y - p.y) / (2.0f * kPi));
        const float edgeIndex = fastFloor(bearing);
        const float fromCentre = std::tan((bearing - edgeIndex - 0.5f) * kPi / 3.0f) * 0.8660254f;
        outlines_[c].along[count] = edgeIndex + 0.5f + fromCentre;
        count++;
      }
    }
  }
}

void CubeSwing::render(Stage&, Frame& frame, float dt) {
  constexpr float kSwingSeconds = 2.4f;
  constexpr float kPullSeconds = 1.2f;
  constexpr float kSwingEdges = 5.0f;  // an odd number, so the lit and unlit edges change places
  constexpr float kPull = 3.6f;        // per second
  constexpr float kEdgeSoftness = 0.22f;
  constexpr float kHueSeconds = 50.0f;

  hue_ = fract(hue_ + dt / kHueSeconds);
  clock_ += dt;
  if (clock_ >= kSwingSeconds) {
    clock_ = std::fmod(clock_, kSwingSeconds);
    forwards_ = !forwards_;
  }

  // Like a weight on a spring whose other end is carried across by hand. The pull builds up gradually, so the weight
  // turns round softly, and it slows down more and more as it catches up. This solves a critically damped spring exactly
  // for each frame, so it stays calm at any frame rate.
  const float carried = smooth(clock_ / kPullSeconds);
  const float target = kSwingEdges * (forwards_ ? carried : 1.0f - carried);
  const float away = turned_ - target;
  const float drift = (speed_ + kPull * away) * dt;
  const float decay = std::exp2(-1.442695f * kPull * dt);
  turned_ = target + (away + drift) * decay;
  speed_ = (speed_ - kPull * drift) * decay;

  frame.clear();
  for (int c = 0; c < kCubes; c++) {
    const Color lit = themedRainbow(hue_ + static_cast<float>(c) / 3.0f);
    const Color unlit = lit * 0.26f;
    for (int i = 0; i < kOutlineLeds; i++) {
      // One edge lit, one edge dark, all the way round. At the end of a swing they all but line up with the edges of the cube.
      const float phase = 2.0f * fract(0.5f * (outlines_[c].along[i] - turned_));
      const float inside = 0.5f - std::fabs(phase - 0.5f);  // from the nearer end of a lit edge
      const float wrapped = phase > 1.5f ? phase - 2.0f : inside;
      frame[outlines_[c].leds[i]] = mixLight(unlit, lit, smooth(wrapped / kEdgeSoftness + 0.5f));
    }
  }
}

}  // namespace chromance
