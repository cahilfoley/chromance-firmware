#include "chromance/animations/celebration_animations.h"

#include <algorithm>
#include <iterator>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kPitches = static_cast<float>(kPitchesPerStrip);

void brighten(Color& pixel, const Color& c) {
  pixel = {std::max(pixel.r, c.r), std::max(pixel.g, c.g), std::max(pixel.b, c.b)};
}

}  // namespace

// ---------------------------------------------------------------- Fireworks

namespace {

constexpr float kClimbSecondsPerStrip = 0.3f;
constexpr float kBurstSeconds = 1.9f;
constexpr float kSparkSeconds = 2.9f;  ///< Sparks go on crackling after the burst itself has gone.

}  // namespace

const Fireworks::Config kAustraliaFireworks = {palette::kAustralia, static_cast<int>(std::size(palette::kAustralia))};
const Fireworks::Config kNewYearFireworks = {palette::kNewYear, static_cast<int>(std::size(palette::kNewYear))};

void Fireworks::launch(Stage& stage, Shell& shell, float delay) {
  constexpr int kBurstNodes[] = {4, 5, 8, 11, 12, 15, 14, 16};
  // Not where another one is, so that they spread over the wall.
  int node = 0;
  do {
    node = kBurstNodes[stage.random.below(static_cast<int>(std::size(kBurstNodes)))];
  } while (std::any_of(shells_.begin(), shells_.end(), [node](const Shell& s) { return s.node == node; }));
  shell.node = node;
  // Plan it backwards: from the burst down to wherever the rocket was lit.
  int8_t down[kClimb];
  shell.climb = 0;
  while (shell.climb < kClimb) {
    const int8_t strip = randomWayDown(stage, node);
    if (strip == Node::kNoStrip) break;
    down[shell.climb++] = strip;
    node = stage.layout.strips[strip].bottomNode;
  }
  for (int i = 0; i < shell.climb; i++) shell.strips[i] = down[shell.climb - 1 - i];
  shell.color = config_.colors[count_++ % config_.colorCount];
  shell.clock = -delay;
  shell.fromBurst.measure(stage.layout, shell.node);
}

void Fireworks::start(Stage& stage) {
  for (int i = 0; i < kShells; i++) launch(stage, shells_[i], 1.1f * static_cast<float>(i));
}

void Fireworks::crackle(Stage& stage, Frame& frame, float dt) {
  constexpr float kSparksPerSecond = 150.0f;
  constexpr float kSparkHalfLife = 0.07f;
  constexpr Color kSparkColor = Color(1.0f, 0.93f, 0.78f);

  const float dim = std::exp2(-dt / kSparkHalfLife);
  for (float& spark : sparks_) spark *= dim;

  for (const Shell& shell : shells_) {
    const float age = shell.clock - static_cast<float>(shell.climb) * kClimbSecondsPerStrip;
    if (age < 0.3f || age > kSparkSeconds) continue;
    // Thick at first, then only a few stragglers. A long frame may bring several.
    const float left = 1.0f - age / kSparkSeconds;
    for (float due = kSparksPerSecond * left * dt; due > 0.0f; due -= 1.0f) {
      if (stage.random.between(0.0f, 1.0f) >= due) continue;
      const int led = stage.random.below(kLedCount);
      if (shell.fromBurst.led(led) < 1.7f) sparks_[led] = stage.random.between(0.6f, 1.0f);
    }
  }
  for (int i = 0; i < kLedCount; i++) {
    if (sparks_[i] > 0.02f) brighten(frame[i], kSparkColor * sparks_[i]);
  }
}

void Fireworks::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kTrailHalfLife = 0.2f;
  frame.fade(dt, kTrailHalfLife);

  for (Shell& shell : shells_) {
    const float before = shell.clock / kClimbSecondsPerStrip;
    shell.clock += dt;
    const float climbed = shell.clock / kClimbSecondsPerStrip;
    if (climbed <= 0.0f) continue;

    // The rocket. Its soft tip may still be filling in the strip before.
    for (int p = 0; p < shell.climb; p++) {
      const float from = (std::max(before, 0.0f) - static_cast<float>(p)) * kPitches;
      const float to = (climbed - static_cast<float>(p)) * kPitches;
      if (to <= 0.0f || from > 2.0f * kPitches) continue;
      const Strip& strip = stage.layout.strips[shell.strips[p]];
      paintSoftSpan(frame, strip, strip.bottomNode, {from, 3.0f}, {to, 3.0f}, Color(1.0f, 0.72f, 0.35f));
    }

    const float age = shell.clock - static_cast<float>(shell.climb) * kClimbSecondsPerStrip;
    if (age > kSparkSeconds) {
      launch(stage, shell, stage.random.between(0.0f, 0.5f));
      continue;
    }
    if (age <= 0.0f || age > kBurstSeconds) continue;
    // The burst races out, slows down and burns out.
    const float t = age / kBurstSeconds;
    const float reach = 1.75f * (1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t));
    const float power = 1.0f - t * t;
    const float flash = std::exp2(-age / 0.09f);
    for (int i = 0; i < kLedCount; i++) {
      const float inside = reach - shell.fromBurst.led(i);
      if (inside <= 0.0f) continue;
      const float ring = glide(inside * 4.0f) * (0.25f + 0.75f * clamp01(1.25f - inside));
      const float heat = std::max(flash, 0.35f * clamp01(1.0f - inside * 3.0f));
      brighten(frame[i], mix(shell.color, palette::kWhite, heat) * (ring * power));
    }
  }
  crackle(stage, frame, dt);
}

// ---------------------------------------------------------------- Champagne

void Champagne::release(Stage& stage, Bubble& bubble) {
  bubble.strip = static_cast<int8_t>(stage.random.below(kStripCount));
  // Start low down more often than not, or the bottom of the glass would look flat.
  for (int tries = 0; tries < 2 && stage.layout.strips[bubble.strip].bottomNode < 16; tries++) {
    bubble.strip = static_cast<int8_t>(stage.random.below(kStripCount));
  }
  bubble.lastStrip = Node::kNoStrip;
  bubble.position = 0.0f;
  bubble.speed = stage.random.between(5.0f, 12.0f);
  bubble.level = stage.random.between(0.55f, 1.0f);
}

void Champagne::start(Stage& stage) {
  for (Bubble& bubble : bubbles_) {
    release(stage, bubble);
    bubble.position = stage.random.between(0.0f, kPitches);
  }
}

void Champagne::render(Stage& stage, Frame& frame, float dt) {
  constexpr Color kDeep = Color(0.62f, 0.3f, 0.0f);
  constexpr Color kPale = Color(0.78f, 0.5f, 0.08f);
  constexpr Color kBubble = Color(1.0f, 0.92f, 0.7f);
  constexpr float kHalfSize = 2.0f;  // pitches

  shimmer_ = fract(shimmer_ + dt / 5.0f);
  const float height = stage.layout.height;
  for (int i = 0; i < kLedCount; i++) {
    const Point p = stage.layout.leds[i].position;
    const float depth = 0.5f + p.y / height;  // 0 at the top
    frame[i] = mix(kPale, kDeep, depth) * (0.8f + 0.1f * sinTurns(shimmer_ + p.y * 0.3f + p.x * 0.15f));
  }

  const auto draw = [&](int8_t s, float position, float level) {
    const Strip& strip = stage.layout.strips[s];
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float shape = smooth(1.0f - std::fabs(static_cast<float>(i + 1) - position) / kHalfSize);
      if (shape > 0.0f) brighten(frame[ledFrom(strip, strip.bottomNode, i)], mixLight(kDeep, kBubble, shape * level));
    }
  };
  for (Bubble& bubble : bubbles_) {
    bubble.speed += 2.5f * dt;  // bubbles speed up as they grow
    bubble.position += bubble.speed * dt;
    if (bubble.position >= kPitches) {
      const int top = stage.layout.strips[bubble.strip].topNode;
      const int8_t next = randomWayUp(stage, top);
      if (next == Node::kNoStrip) {
        pops_[top] = 1.0f;
        release(stage, bubble);
      } else {
        bubble.lastStrip = bubble.strip;
        bubble.strip = next;
        bubble.position = std::min(bubble.position - kPitches, kPitches);
      }
    }
    draw(bubble.strip, bubble.position, bubble.level);
    if (bubble.lastStrip != Node::kNoStrip && bubble.position < kHalfSize) {
      draw(bubble.lastStrip, kPitches + bubble.position, bubble.level);
    }
  }

  // A little splash where a bubble reaches the surface.
  const float dim = std::exp2(-dt / 0.12f);
  for (int n = 0; n < kNodeCount; n++) {
    pops_[n] *= dim;
    if (pops_[n] < 0.02f) continue;
    for (const int8_t s : stage.layout.nodes[n].strips) {
      if (s == Node::kNoStrip) continue;
      for (int i = 0; i < 4; i++) {
        brighten(frame[ledFrom(stage.layout.strips[s], n, i)], kBubble * (pops_[n] * (1.0f - 0.2f * static_cast<float>(i))));
      }
    }
  }
}

}  // namespace chromance
