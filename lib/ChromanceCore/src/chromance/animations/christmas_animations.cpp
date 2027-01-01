#include "chromance/animations/christmas_animations.h"

#include <algorithm>
#include <iterator>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kPitches = static_cast<float>(kPitchesPerStrip);
constexpr Color kSnow = Color(0.8f, 0.9f, 1.0f);
constexpr Color kNight = Color(0.0f, 0.12f, 0.42f);

}  // namespace

// ---------------------------------------------------------------- Snowfall

void Snowfall::enterStrip(Stage& stage, Flake& flake, int8_t strip) {
  flake.lastStrip = flake.strip;
  flake.strip = strip;
  flake.nextStrip = randomWayDown(stage, stage.layout.strips[strip].bottomNode);
  // Snow lies on slopes but slides off uprights.
  const bool slope = stage.layout.strips[strip].descent != Direction::Down;
  const bool settles = slope && stage.random.below(6) == 0;
  flake.settleAt = settles ? stage.random.between(5.0f, kPitches - 2.0f) : 100.0f * kPitches;
}

/// Start a new flake just above the wall, so that it drifts into view.
void Snowfall::release(Stage& stage, Flake& flake) {
  constexpr int kTopNodes[] = {0, 1, 2, 3, 6};
  // The near ones are brighter, and seem to fall faster.
  const float near = stage.random.between(0.0f, 1.0f);
  flake.speed = lerp(2.8f, 5.2f, near);
  flake.level = lerp(0.3f, 1.0f, near);
  flake.pace = 1.0f;
  flake.landed = 0.0f;
  flake.sway = stage.random.between(0.0f, 1.0f);
  flake.swayRate = stage.random.between(0.18f, 0.32f);
  enterStrip(stage, flake, randomWayDown(stage, kTopNodes[stage.random.below(5)]));
  flake.lastStrip = Node::kNoStrip;
  flake.position = -1.0f;
}

void Snowfall::start(Stage& stage) {
  settled_.fill(0.0f);
  for (Flake& flake : flakes_) {
    release(stage, flake);
    // Spread them over the wall so it is already snowing when the animation appears.
    enterStrip(stage, flake, static_cast<int8_t>(stage.random.below(kStripCount)));
    flake.lastStrip = Node::kNoStrip;
    flake.position = stage.random.between(0.0f, 6.0f);
  }
}

/// Drift down with gentle lulls, and carry on over the joints without a hitch.
void Snowfall::fall(Stage& stage, Flake& flake, float dt) {
  constexpr float kBrakingPitches = 4.0f;

  const bool upright = stage.layout.strips[flake.strip].descent == Direction::Down;
  flake.pace += ((upright ? 1.0f : 0.75f) - flake.pace) * std::min(1.0f, 2.0f * dt);
  flake.sway = fract(flake.sway + dt * flake.swayRate);
  const float braking = smooth(0.15f + (flake.settleAt - flake.position) / kBrakingPitches);
  flake.position += flake.speed * flake.pace * (1.0f + 0.4f * sinTurns(flake.sway)) * braking * dt;

  if (flake.nextStrip == Node::kNoStrip) {
    if (flake.position >= kPitches + 1.0f) release(stage, flake);  // out of sight below the wall
  } else if (flake.position >= kPitches) {
    flake.position -= kPitches;
    enterStrip(stage, flake, flake.nextStrip);
  }
}

/// Melt into the snow on the strip: the patch grows as the flake fades.
void Snowfall::settle(const Strip& strip, Flake& flake, float dt) {
  constexpr float kLandingSeconds = 1.2f;
  constexpr float kPatchRadius = 3.0f;  // pitches

  const float before = smooth(flake.landed);
  flake.landed = std::min(1.0f, flake.landed + dt / kLandingSeconds);
  const float added = 0.5f * (smooth(flake.landed) - before);
  for (int i = 0; i < kLedsPerStrip; i++) {
    const float away = std::fabs(static_cast<float>(i + 1) - flake.settleAt) * (1.0f / kPatchRadius);
    float& level = settled_[strip.ledFromTop(i)];
    level = std::min(1.0f, level + added * smooth(1.0f - away));
  }
}

/// A flake is one LED's worth of light, shared between the two LEDs it is passing. As one dims the other brightens by the
/// same amount, so the speck slides along instead of hopping.
void Snowfall::draw(const Layout& layout, Frame& frame, const Flake& flake) {
  constexpr float kLastLed = static_cast<float>(kLedsPerStrip);  // LED i sits i + 1 pitches down the strip

  const float light = flake.level * (1.0f - smooth(flake.landed));
  const auto lightUp = [&](int8_t strip, int i, float share) {
    if (strip == Node::kNoStrip) return;
    Color& pixel = frame[layout.strips[strip].ledFromTop(i)];
    pixel = mixLight(pixel, palette::kWhite, light * share);
  };
  // There is no LED at the joints, so that step is two pitches long.
  if (flake.position < 1.0f) {
    const float share = 0.5f * (flake.position + 1.0f);
    lightUp(flake.lastStrip, kLedsPerStrip - 1, 1.0f - share);
    lightUp(flake.strip, 0, share);
  } else if (flake.position >= kLastLed) {
    const float share = 0.5f * (flake.position - kLastLed);
    lightUp(flake.strip, kLedsPerStrip - 1, 1.0f - share);
    lightUp(flake.nextStrip, 0, share);
  } else {
    const int below = static_cast<int>(flake.position);
    const float share = flake.position - static_cast<float>(below);
    lightUp(flake.strip, below - 1, 1.0f - share);
    lightUp(flake.strip, below, share);
  }
}

void Snowfall::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kMeltHalfLife = 14.0f;

  shimmer_ = fract(shimmer_ + dt / 6.0f);
  const float melt = std::exp2(-dt / kMeltHalfLife);
  for (float& level : settled_) level *= melt;

  for (Flake& flake : flakes_) {
    fall(stage, flake, dt);
    if (flake.position >= flake.settleAt - 0.3f) settle(stage.layout.strips[flake.strip], flake, dt);
    if (flake.landed >= 1.0f) release(stage, flake);
  }

  for (int i = 0; i < kLedCount; i++) {
    const Led& led = stage.layout.leds[i];
    const float glow = 0.85f + 0.15f * sinTurns(shimmer_ + led.position.x * 0.2f + led.position.y * 0.1f);
    frame[i] = mix(kNight * glow, kSnow * 0.8f, settled_[i]);
  }
  for (const Flake& flake : flakes_) draw(stage.layout, frame, flake);
}

// ---------------------------------------------------------------- Christmas Tree

namespace {

constexpr int kTreeTop = 1;

struct Edge {
  int8_t a;
  int8_t b;
};

/// The outline: two tiers of boughs, each wider than the last, down to the hem.
constexpr Edge kBoughs[] = {{1, 4}, {1, 5}, {4, 11}, {5, 12}, {11, 14}, {12, 16}, {14, 17}, {16, 18}, {17, 15}, {18, 15}};
/// These V shapes droop across the tree like strings of lights.
constexpr Edge kGarlands[] = {{4, 8}, {8, 5}, {11, 15}, {15, 12}};
constexpr Edge kTrunk[] = {{15, 20}};

/// Tips of the boughs and the low points of the garlands.
constexpr int8_t kBaubleNodes[] = {4, 5, 8, 14, 16, 17, 18};
constexpr Color kBaubleColors[] = {palette::kRed, Color(1.0f, 0.55f, 0.0f), Color(1.0f, 0.0f, 0.35f)};

}  // namespace

void ChristmasTree::start(Stage& stage) {
  parts_.fill(Part::Sky);
  for (const Edge& e : kBoughs) parts_[stripBetween(stage.layout, e.a, e.b)] = Part::Bough;
  for (const Edge& e : kGarlands) parts_[stripBetween(stage.layout, e.a, e.b)] = Part::Garland;
  for (const Edge& e : kTrunk) parts_[stripBetween(stage.layout, e.a, e.b)] = Part::Trunk;
  snow_.fill(0.0f);
  grown_ = 0.0f;
}

void ChristmasTree::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kGrowSeconds = 3.0f;
  constexpr Color kPine = Color(0.0f, 0.85f, 0.08f);
  constexpr Color kGarlandLight = Color(1.0f, 0.75f, 0.35f);
  constexpr Color kBark = Color(0.75f, 0.32f, 0.05f);
  constexpr Color kStar = Color(1.0f, 0.78f, 0.2f);

  grown_ = std::min(1.0f, grown_ + dt / kGrowSeconds);
  chase_ = fract(chase_ + dt * 0.5f);
  breath_ = fract(breath_ + dt * 0.35f);
  baubles_ = fract(baubles_ + dt / 12.0f);

  const Layout& layout = stage.layout;
  const float top = layout.nodes[kTreeTop].position.y;
  const float bottom = layout.nodes[20].position.y;
  const float light = bottom - smooth(grown_ * 1.15f) * (bottom - top + 0.3f);  // everything below this height is lit

  for (int s = 0; s < kStripCount; s++) {
    const Strip& strip = layout.strips[s];
    for (int i = 0; i < kLedsPerStrip; i++) {
      const int led = strip.ledFromTop(i);
      const Point p = layout.leds[led].position;
      const float along = ledAlong(i);
      Color color;
      switch (parts_[s]) {
        case Part::Sky:
          color = Color{};  // dark, so the shape of the tree stands out
          break;
        case Part::Bough:
          color = kPine * (0.88f + 0.12f * sinTurns(breath_ + p.x * 0.4f + p.y * 0.3f));
          break;
        case Part::Garland:
          // Warm bulbs on a green wire, passing the light along.
          color = mix(kPine * 0.75f, kGarlandLight, smooth(2.2f * sinTurns(along * 3.0f - chase_) - 1.2f));
          break;
        case Part::Trunk:
          color = kBark;
          break;
      }
      if (parts_[s] != Part::Sky) color *= smooth((p.y - light) * 4.0f);
      frame[led] = color;
    }
  }

  // A few snowflakes twinkle in the dark around it.
  const float dim = std::exp2(-dt / 0.6f);
  for (float& level : snow_) level *= dim;
  if (stage.random.between(0.0f, 1.0f) < dt * 5.0f) snow_[stage.random.below(kLedCount)] = stage.random.between(0.6f, 0.95f);
  for (int s = 0; s < kStripCount; s++) {
    if (parts_[s] != Part::Sky) continue;
    for (int i = 0; i < kLedsPerStrip; i++) {
      const int led = layout.strips[s].ledFromTop(i);
      frame[led] = kSnow * snow_[led];
    }
  }

  // Baubles take turns to change colour.
  for (int b = 0; b < static_cast<int>(std::size(kBaubleNodes)); b++) {
    const int node = kBaubleNodes[b];
    const float lit = smooth((layout.nodes[node].position.y - light) * 4.0f);
    const int count = static_cast<int>(std::size(kBaubleColors));
    const float turn = fract(baubles_ + static_cast<float>(b * 3 % 7) / 7.0f) * static_cast<float>(count);
    const int index = std::min(static_cast<int>(turn), count - 1);
    const Color color = mix(kBaubleColors[index], kBaubleColors[(index + 1) % count], smooth((fract(turn) - 0.8f) * 5.0f));
    for (const int8_t s : layout.nodes[node].strips) {
      if (s == Node::kNoStrip || parts_[s] == Part::Sky) continue;
      for (int i = 0; i < 2; i++) {
        Color& pixel = frame[ledFrom(layout.strips[s], node, i)];
        pixel = mix(pixel, color, lit);
      }
    }
  }

  const float star = smooth((grown_ - 0.85f) / 0.15f) * (0.85f + 0.15f * sinTurns(breath_));
  for (const int8_t s : layout.nodes[kTreeTop].strips) {
    if (s == Node::kNoStrip) continue;
    for (int i = 0; i < 4; i++) {
      Color& pixel = frame[ledFrom(layout.strips[s], kTreeTop, i)];
      const float shape = clamp01(1.4f - static_cast<float>(i) * 0.3f);
      pixel = mix(pixel, mix(kStar, palette::kWhite, i < 2 ? 0.5f : 0.0f), star * shape);
    }
  }
}

// ---------------------------------------------------------------- Fairy Lights

void FairyLights::start(Stage& stage) {
  // In steps, so that every bulb has made a whole number of turns when the clock wraps. Otherwise they would all jump.
  for (float& offset : offsets_) offset = static_cast<float>(stage.random.below(200)) * (1.0f / 200.0f);
  show_ = 0.0f;
}

float FairyLights::level(int pattern, int strip, int bulb) const {
  const float offset = offsets_[strip * kBulbsPerStrip + bulb];
  switch (pattern) {
    case 0:  // every bulb breathes in its own time
      return 0.72f + 0.28f * sinTurns(fract(clock_ * (0.25f + 0.25f * offset)) + offset);
    case 1:  // alternate bulbs swap over
      return 0.35f + 0.65f * smooth(0.5f + 1.5f * sinTurns(clock_ * 0.4f + ((strip + bulb) % 2 == 0 ? 0.0f : 0.5f)));
    case 2:  // light runs down each string
      return 0.35f + 0.65f * smooth(1.5f * sinTurns(static_cast<float>(bulb) / kBulbsPerStrip - clock_ * 0.6f));
    default: {  // steady, with quick sparkles
      const float flash = fract(clock_ * (0.35f + 0.2f * offset) + offset * 7.0f);
      return 0.55f + 0.45f * clamp01(1.0f - flash * 6.0f);
    }
  }
}

void FairyLights::render(Stage& stage, Frame& frame, float dt) {
  constexpr Color kBulbs[] = {palette::kRed, Color(0.0f, 0.9f, 0.1f), Color(1.0f, 0.62f, 0.05f), Color(0.05f, 0.2f, 1.0f),
                              Color(1.0f, 0.1f, 0.65f)};
  constexpr float kPatternSeconds = 7.0f;
  constexpr float kBulbSize = 1.7f;                                 // pitches
  constexpr float kBulbAt[kBulbsPerStrip] = {2.5f, 7.5f, 12.5f};  // evenly spaced, also across the joints

  clock_ += dt;
  constexpr float kWrapSeconds = 4000.0f;  // a whole number of turns at every rate in level()
  if (clock_ >= kWrapSeconds) clock_ -= kWrapSeconds;
  show_ += dt / kPatternSeconds;
  if (show_ >= static_cast<float>(kPatterns)) show_ -= static_cast<float>(kPatterns);
  const int pattern = std::min(static_cast<int>(show_), kPatterns - 1);
  const float blend = smooth((fract(show_) - 0.85f) / 0.15f);

  for (int s = 0; s < kStripCount; s++) {
    for (int b = 0; b < kBulbsPerStrip; b++) {
      const float brightness = lerp(level(pattern, s, b), level((pattern + 1) % kPatterns, s, b), blend);
      const Color color = kBulbs[(s * 2 + b) % static_cast<int>(std::size(kBulbs))] * brightness;
      for (int i = 0; i < kLedsPerStrip / kBulbsPerStrip + 1; i++) {
        const int fromTop = b * kPitchesPerStrip / kBulbsPerStrip + i;
        if (fromTop >= kLedsPerStrip) break;
        const float shape = clamp01(kBulbSize - std::fabs(static_cast<float>(fromTop + 1) - kBulbAt[b]));
        frame[stage.layout.strips[s].ledFromTop(fromTop)] = color * shape;
      }
    }
  }
}

// ---------------------------------------------------------------- Snowflake

void Snowflake::start(Stage& stage) {
  fromHub_.measure(stage.layout, kHubNode);
  grow(stage);
}

void Snowflake::grow(Stage& stage) {
  clock_ = 0.0f;
  // Bright knots with fainter ice between them.
  float level = 1.0f;
  int left = 0;
  bool bright = false;
  for (float& step : pattern_) {
    if (left-- <= 0) {
      bright = !bright;
      level = bright ? stage.random.between(0.85f, 1.0f) : stage.random.between(0.4f, 0.6f);
      left = 1 + stage.random.below(4);
    }
    step = level;
  }
}

void Snowflake::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kGrowSeconds = 4.0f;
  constexpr float kHoldSeconds = 5.0f;
  constexpr float kMeltSeconds = 2.5f;
  constexpr float kRadius = 2.0f;  // the wall is only six-fold symmetrical this far from the hub
  constexpr float kFront = 3.0f / kPitches;  // the growing edge spans three LEDs, so it glides instead of hopping

  clock_ += dt;
  if (clock_ > kGrowSeconds + kHoldSeconds + kMeltSeconds) grow(stage);

  // Ease out, as a crystal slows down when it gets bigger.
  const float t = clamp01(clock_ / kGrowSeconds);
  const float reach = kRadius * (1.0f - (1.0f - t) * (1.0f - t)) + kFront * t;
  const float melt = smooth((clock_ - kGrowSeconds - kHoldSeconds) / kMeltSeconds);

  // Sparkles swell and fade. One that appears within a single frame reads as flicker.
  const float dim = std::exp2(-dt / 0.12f);
  const float follow = 1.0f - std::exp2(-dt / 0.045f);
  if (stage.random.between(0.0f, 1.0f) < dt * 14.0f) sparks_[stage.random.below(kLedCount)] = 1.8f;

  for (int i = 0; i < kLedCount; i++) {
    sparks_[i] *= dim;
    glitter_[i] += (sparks_[i] - glitter_[i]) * follow;
    const float glitter = clamp01(glitter_[i]);

    const float distance = fromHub_.led(i);
    // The sky sparkles under the ice too, so a sparkle carries on when the edge passes it or the flake melts.
    const Color sky = mix(kNight * 0.85f, kSnow, glitter * 0.5f);
    Color color = sky;
    if (distance < kRadius && distance < reach) {
      const int step = std::min(static_cast<int>(distance / kRadius * kSteps), kSteps - 1);
      const Color ice = mix(Color(0.1f, 0.45f, 1.0f), kSnow, pattern_[step]) * pattern_[step];
      const float edge = clamp01(1.0f - (reach - distance) / 0.3f) * (1.0f - t);
      color = mix(ice, palette::kWhite, std::max(edge, glitter));
      const float grown = (reach - distance) / kFront;
      if (grown < 1.0f) color = mixLight(sky, color, smooth(grown));
      color = mix(color, sky, melt);
    }
    frame[i] = color;
  }
}

// ---------------------------------------------------------------- Candy Stripes

void CandyStripes::render(Stage& stage, Frame& frame, float dt) {
  // A whole number of stripes per strip means they line up at every joint.
  constexpr float kStripesPerStrip = 1.0f;
  constexpr Color kRedStripe = Color(0.9f, 0.0f, 0.0f);
  constexpr Color kWhiteStripe = Color(0.51f, 0.47f, 0.42f);
  phase_ = fract(phase_ + dt * 0.3f);
  gleam_ = fract(gleam_ + dt / 5.0f);

  // Every strip looks the same. The stripes blend over about three LEDs: they move slowly, and with sharper edges they
  // would visibly hop from LED to LED.
  std::array<Color, kLedsPerStrip> stripes;
  for (int i = 0; i < kLedsPerStrip; i++) {
    const float along = ledAlong(i);
    stripes[i] = mixLight(kRedStripe, kWhiteStripe, smooth(0.45f + 0.8f * sinTurns(along * kStripesPerStrip - phase_)));
  }

  for (const Strip& strip : stage.layout.strips) {
    for (int i = 0; i < kLedsPerStrip; i++) {
      const int led = strip.ledFromTop(i);
      const Point p = stage.layout.leds[led].position;
      // A soft gleam crosses the wall now and then, like light on a wrapper.
      const float gleam = clamp01(1.0f - std::fabs(p.x + p.y * 0.4f - lerp(-5.0f, 5.0f, gleam_)) * 1.2f);
      frame[led] = stripes[i] * (0.9f + 0.25f * gleam);
    }
  }
}

}  // namespace chromance
