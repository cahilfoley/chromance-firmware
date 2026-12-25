#include "chromance/animations/australia_animations.h"

#include <algorithm>
#include <iterator>

#include "chromance/cubes.h"
#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kPitches = static_cast<float>(kPitchesPerStrip);
constexpr Color kFlagBlue = Color(0.0f, 0.08f, 0.62f);
constexpr Color kFlagRed = Color(1.0f, 0.0f, 0.04f);
constexpr Color kFlagWhite = Color(0.86f, 0.86f, 0.86f);

void brighten(Color& pixel, const Color& c) {
  pixel = {std::max(pixel.r, c.r), std::max(pixel.g, c.g), std::max(pixel.b, c.b)};
}

/// Light and shade of cloth moving in the wind, for a point on the wall.
float ripple(float wind, Point p) { return 0.84f + 0.16f * sinTurns(p.x * 0.28f + p.y * 0.12f - wind); }

}  // namespace

// ---------------------------------------------------------------- Golden Wattle

namespace {

constexpr float kOpenSeconds = 1.6f;
constexpr float kBloomSeconds = 5.0f;
constexpr float kFadeSeconds = 1.8f;

}  // namespace

void GoldenWattle::open(Stage& stage, Blossom& blossom) {
  // Anywhere that isn't already in flower.
  bool taken = true;
  while (taken) {
    blossom.node = stage.random.below(kNodeCount);
    taken = std::any_of(blossoms_.begin(), blossoms_.end(),
                        [&](const Blossom& b) { return &b != &blossom && b.node == blossom.node; });
  }
  blossom.age = 0.0f;
  blossom.size = stage.random.between(0.36f, 0.52f);
}

void GoldenWattle::start(Stage& stage) {
  for (float& f : fluff_) f = stage.random.between(0.0f, 1.0f);
  for (int i = 0; i < kBlossoms; i++) {
    open(stage, blossoms_[i]);
    blossoms_[i].age = -0.8f * static_cast<float>(i);  // they open one after another
  }
}

void GoldenWattle::render(Stage& stage, Frame& frame, float dt) {
  constexpr Color kLeaf = Color(0.0f, 0.42f, 0.1f);
  constexpr Color kNewLeaf = Color(0.16f, 0.58f, 0.04f);
  constexpr Color kPetal = Color(1.0f, 0.74f, 0.0f);
  constexpr Color kHeart = Color(1.0f, 0.86f, 0.22f);

  breeze_ = fract(breeze_ + dt / 7.0f);
  for (int i = 0; i < kLedCount; i++) {
    const Point p = stage.layout.leds[i].position;
    frame[i] = mix(kLeaf, kNewLeaf, 0.5f + 0.5f * sinTurns(p.x * 0.35f - p.y * 0.2f - breeze_));
  }

  for (Blossom& blossom : blossoms_) {
    blossom.age += dt;
    if (blossom.age > kOpenSeconds + kBloomSeconds + kFadeSeconds) open(stage, blossom);
    const float opened = smooth(blossom.age / kOpenSeconds);
    const float left = 1.0f - smooth((blossom.age - kOpenSeconds - kBloomSeconds) / kFadeSeconds);
    if (opened <= 0.0f) continue;
    const float radius = 0.2f + blossom.size * opened;

    for (const int8_t s : stage.layout.nodes[blossom.node].strips) {
      if (s == Node::kNoStrip) continue;
      for (int i = 0; i < kLedsPerStrip; i++) {
        const float distance = static_cast<float>(i + 1) / kPitches;
        if (distance >= radius) break;
        const int led = ledFrom(stage.layout.strips[s], blossom.node, i);
        // Pompoms, not discs: each LED is its own stamen and shimmers a little.
        const float shimmer = 0.86f + 0.14f * sinTurns(fluff_[led] + breeze_ * (2.0f + static_cast<float>(led % 3)));
        const Color petal = mix(kHeart, kPetal, distance / radius) * shimmer;
        frame[led] = mixLight(frame[led], petal, smooth((radius - distance) / 0.2f) * opened * left);
      }
    }
  }
}

// ---------------------------------------------------------------- Union Jack

void UnionJack::start(Stage& stage) {
  // Distances from the middle of each stripe, in strips. Edges are soft, or LEDs would look out of place.
  const auto within = [](float distance, float halfWidth) { return smooth((halfWidth - distance) / 0.1f + 0.5f); };
  for (int i = 0; i < kLedCount; i++) {
    const Point p = stage.layout.leds[i].position;
    const float upright = std::min(std::fabs(p.x), std::fabs(p.y));
    // The wall's own slanted strips run at 30 degrees, so the diagonal crosses do too.
    const float slant = std::fabs(std::fabs(p.x) * 0.5f - std::fabs(p.y) * 0.8660254f);
    Color color = kFlagBlue;
    color = mixLight(color, kFlagWhite, within(slant, 0.3f));
    color = mixLight(color, kFlagRed, within(slant, 0.1f));
    color = mixLight(color, kFlagWhite, within(upright, 0.42f));
    cloth_[i] = mixLight(color, kFlagRed, within(upright, 0.24f));
  }
}

void UnionJack::render(Stage& stage, Frame& frame, float dt) {
  wind_ = fract(wind_ + dt / 3.5f);
  for (int i = 0; i < kLedCount; i++) frame[i] = cloth_[i] * ripple(wind_, stage.layout.leds[i].position);
}

// ---------------------------------------------------------------- Australian Flag

void AustralianFlag::start(Stage& stage) {
  // The Jack in one cube: a red cross where the three inner edges meet, inside an outline of white and red.
  constexpr int kCanton = 9;  // middle of the top left cube
  const CubeShape jack = cubeAt(stage.layout, kCanton);
  cloth_.fill(kFlagBlue);
  for (int i = 0; i < kLedsPerStrip; i++) {
    const float fromEnd = static_cast<float>(std::min(i + 1, kLedsPerStrip - i)) / kPitches;
    const Color outline = mixLight(kFlagRed, kFlagWhite, smooth((fromEnd - 0.1f) / 0.15f));
    for (const auto& edge : jack.inner) cloth_[stage.layout.strips[edge.strip].ledFromTop(i)] = kFlagRed;
    for (const auto& edge : jack.outline) cloth_[stage.layout.strips[edge.strip].ledFromTop(i)] = outline;
  }
}

void AustralianFlag::render(Stage& stage, Frame& frame, float dt) {
  struct Star {
    int8_t node;
    float size;
  };
  // The Commonwealth Star, then the Southern Cross: top, left, right, bottom, and the little one inside.
  constexpr Star kStars[] = {{21, 0.62f}, {0, 0.4f}, {11, 0.4f}, {10, 0.4f}, {19, 0.45f}, {14, 0.24f}};

  wind_ = fract(wind_ + dt / 4.5f);
  twinkle_ = fract(twinkle_ + dt / 6.0f);
  const Layout& layout = stage.layout;
  for (int i = 0; i < kLedCount; i++) frame[i] = cloth_[i];

  for (int n = 0; n < static_cast<int>(std::size(kStars)); n++) {
    const Star& star = kStars[n];
    const float shine = 0.88f + 0.12f * sinTurns(twinkle_ * static_cast<float>(2 + n % 3) + static_cast<float>(n) * 0.29f);
    for (const int8_t s : layout.nodes[star.node].strips) {
      if (s == Node::kNoStrip) continue;
      for (int i = 0; i < kLedsPerStrip; i++) {
        const float distance = static_cast<float>(i + 1) / kPitches;
        Color& pixel = frame[ledFrom(layout.strips[s], star.node, i)];
        pixel = mixLight(pixel, palette::kWhite * shine, smooth((star.size * (0.9f + 0.1f * shine) - distance) / 0.22f));
      }
    }
  }

  for (int i = 0; i < kLedCount; i++) frame[i] *= ripple(wind_, layout.leds[i].position);
}

// ---------------------------------------------------------------- Aussie Fireworks

namespace {

constexpr float kClimbSecondsPerStrip = 0.3f;
constexpr float kBurstSeconds = 2.0f;

}  // namespace

void AussieFireworks::launch(Stage& stage, Shell& shell, float delay) {
  constexpr Color kColors[] = {Color(1.0f, 0.74f, 0.0f), Color(0.0f, 0.9f, 0.2f)};
  // Plan it backwards: from the burst down to wherever the rocket was lit.
  constexpr int kBurstNodes[] = {4, 5, 8, 11, 12, 15, 14, 16};
  int8_t down[kClimb];
  int node = 0;
  do {
    node = kBurstNodes[stage.random.below(static_cast<int>(std::size(kBurstNodes)))];
  } while (node == shell.node);
  shell.node = node;
  shell.climb = 0;
  while (shell.climb < kClimb) {
    const int8_t strip = randomWayDown(stage, node);
    if (strip == Node::kNoStrip) break;
    down[shell.climb++] = strip;
    node = stage.layout.strips[strip].bottomNode;
  }
  for (int i = 0; i < shell.climb; i++) shell.strips[i] = down[shell.climb - 1 - i];
  shell.color = kColors[count_++ % 2];
  shell.clock = -delay;
  shell.fromBurst.measure(stage.layout, shell.node);
}

void AussieFireworks::start(Stage& stage) {
  count_ = 0;
  for (int i = 0; i < kShells; i++) launch(stage, shells_[i], 0.95f * static_cast<float>(i));
}

void AussieFireworks::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kTrailHalfLife = 0.22f;
  frame.fade(dt, kTrailHalfLife);

  for (Shell& shell : shells_) {
    const float before = shell.clock / kClimbSecondsPerStrip;
    shell.clock += dt;
    const float climbed = shell.clock / kClimbSecondsPerStrip;
    const float top = static_cast<float>(shell.climb);
    if (climbed <= 0.0f) continue;

    // The rocket. Its soft tip may still be filling in the strip before.
    for (int p = 0; p < shell.climb; p++) {
      const float from = (std::max(before, 0.0f) - static_cast<float>(p)) * kPitches;
      const float to = (climbed - static_cast<float>(p)) * kPitches;
      if (to <= 0.0f || from > 2.0f * kPitches) continue;
      const Strip& strip = stage.layout.strips[shell.strips[p]];
      paintSoftSpan(frame, strip, strip.bottomNode, {from, 3.0f}, {to, 3.0f}, Color(1.0f, 0.72f, 0.35f));
    }

    const float age = shell.clock - top * kClimbSecondsPerStrip;
    if (age <= 0.0f) continue;
    if (age > kBurstSeconds) {
      launch(stage, shell, stage.random.between(0.1f, 0.6f));
      continue;
    }
    // The burst races out, slows down and burns out.
    const float t = age / kBurstSeconds;
    const float reach = 1.75f * (1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t));
    const float power = 1.0f - t * t;
    const float flash = std::exp2(-age / 0.09f);
    for (int i = 0; i < kLedCount; i++) {
      const float inside = reach - shell.fromBurst.led(i);
      if (inside <= 0.0f) continue;
      const float ring = glide(inside / 0.25f) * (0.3f + 0.7f * clamp01(1.0f - (inside - 0.25f) / 0.9f));
      brighten(frame[i], mix(shell.color, palette::kWhite, std::max(flash, 0.35f * clamp01(1.0f - inside / 0.3f))) * (ring * power));
    }
  }
}

}  // namespace chromance
