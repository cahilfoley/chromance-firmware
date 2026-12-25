#include "chromance/animations/australia_animations.h"

#include <algorithm>
#include <iterator>

#include "chromance/cubes.h"
#include "chromance/strip_graph.h"
#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kPitches = static_cast<float>(kPitchesPerStrip);
constexpr Color kFlagBlue = Color(0.0f, 0.08f, 0.62f);
constexpr Color kFlagRed = Color(1.0f, 0.0f, 0.04f);
constexpr Color kFlagWhite = Color(0.86f, 0.86f, 0.86f);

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
  // The Jack in one cube: a red cross where the three inner edges meet, inside a white outline with blue corners.
  constexpr Color kJackBlue = Color(0.0f, 0.2f, 1.0f);  // brighter than the rest of the flag, or it would get lost
  constexpr int kCanton = 9;  // middle of the top left cube
  const CubeShape jack = cubeAt(stage.layout, kCanton);
  cloth_.fill(kFlagBlue);
  for (int i = 0; i < kLedsPerStrip; i++) {
    const float along = static_cast<float>(i + 1) / kPitches;  // from the end that touches the cross
    Color outline = mixLight(kFlagRed, kFlagWhite, smooth((along - 0.1f) / 0.15f));
    outline = mixLight(outline, kJackBlue, smooth((along - 0.55f) / 0.15f));
    for (const auto& edge : jack.inner) cloth_[stage.layout.strips[edge.strip].ledFromTop(i)] = kFlagRed;
    for (const auto& edge : jack.outline) cloth_[ledFrom(stage.layout.strips[edge.strip], edge.from, i)] = outline;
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

// ---------------------------------------------------------------- Kangaroo

void Kangaroo::render(Stage& stage, Frame& frame, float dt) {
  struct Line {
    int8_t from;
    int8_t to;
  };
  // Side on, facing right.
  constexpr Line kBody[] = {{4, 11}, {11, 15}, {4, 8}, {8, 15}, {15, 12}, {12, 16}, {16, 18}, {15, 18}, {18, 23}};
  constexpr Line kEars[] = {{4, 1}, {4, 0}};
  constexpr Line kSnout = {4, 7};
  constexpr Line kPaw = {11, 14};
  constexpr Line kTailDown = {16, 21};
  constexpr Line kTailUp = {16, 13};
  constexpr Line kFootDown = {23, 24};
  constexpr Line kFootForward = {23, 20};
  constexpr Line kGround[] = {{19, 22}, {22, 24}, {24, 23}, {23, 21}};  // the way it goes by
  constexpr Color kFur = Color(0.82f, 0.25f, 0.02f);
  constexpr Color kPale = Color(1.0f, 0.68f, 0.3f);
  constexpr Color kEarth = Color(0.5f, 0.07f, 0.0f);
  constexpr Color kGrass = Color(0.25f, 0.5f, 0.0f);
  constexpr float kHopSeconds = 1.15f;

  clock_ = fract(clock_ + dt / kHopSeconds);
  // On the ground for the first part of each hop, then up and down again.
  constexpr float kOnGround = 0.3f;
  const float flight = clamp01((clock_ - kOnGround) / (1.0f - kOnGround));
  const float air = smooth(1.8f * sinTurns(0.5f * flight));
  travelled_ = fract(travelled_ + dt * (0.15f + 0.85f * air) * 0.9f);

  frame.clear();
  const auto draw = [&](const Line& line, float length, const Color& color, float level) {
    if (level <= 0.0f) return;
    const Strip& strip = stage.layout.strips[stripBetween(stage.layout, line.from, line.to)];
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float along = static_cast<float>(i + 1) / kPitches;
      const float shape = length >= 1.0f ? 1.0f : smooth((length - along) / 0.2f + 0.5f);
      Color& pixel = frame[ledFrom(strip, line.from, i)];
      pixel = mixLight(pixel, color, shape * level);
    }
  };

  // Tufts of grass on red earth go by whenever it is in the air.
  for (int g = 0; g < static_cast<int>(std::size(kGround)); g++) {
    const Strip& strip = stage.layout.strips[stripBetween(stage.layout, kGround[g].from, kGround[g].to)];
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float along = static_cast<float>(g) + static_cast<float>(i + 1) / kPitches;
      const float tuft = smooth(2.2f * sinTurns(along - travelled_) - 1.0f);
      frame[ledFrom(strip, kGround[g].from, i)] = mix(kEarth, kGrass, tuft) * 0.8f;
    }
  }

  for (const Line& line : kBody) draw(line, 1.0f, kFur, 1.0f);
  for (const Line& line : kEars) draw(line, 0.62f + 0.12f * air, kPale, 1.0f);
  draw(kSnout, 0.8f, kPale, 1.0f);
  draw(kPaw, 0.5f + 0.2f * air, kPale, 1.0f);
  draw(kTailDown, 1.0f, kFur, 1.0f - air);
  draw(kTailUp, 1.0f, kFur, air);
  draw(kFootDown, 0.85f, kPale, 1.0f - air);
  draw(kFootForward, 0.75f, kPale, air);
}

}  // namespace chromance
