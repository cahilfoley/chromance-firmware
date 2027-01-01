#include "chromance/animations/front_animations.h"

#include <algorithm>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kWaveSpeed = 2.6f;  // strips per second
constexpr float kTail = 0.55f;
constexpr float kFront = 0.08f;

constexpr float kDrawSeconds = 4.5f;
constexpr float kHoldSeconds = 2.0f;
constexpr float kUndrawSeconds = 3.0f;
constexpr float kDarkSeconds = 0.4f;

}  // namespace

void Shockwave::start(Stage& stage) {
  for (Wave& wave : waves_) wave.active = false;
  beats_ = 0;
  launch(stage);
}

void Shockwave::launch(Stage& stage) {
  const auto wave = std::find_if(waves_.begin(), waves_.end(), [](const Wave& w) { return !w.active; });
  if (wave == waves_.end()) return;

  int node = 0;
  do {
    node = stage.random.below(kNodeCount);
  } while (node == lastNode_ || stage.layout.nodes[node].degree < 3);
  lastNode_ = node;

  wave->distance.measure(stage.layout, node);
  wave->color = palette::kPulses[launches_ % palette::kPulseCount];
  wave->radius = 0.0f;
  wave->active = true;
  launches_ = (launches_ + 1) % palette::kPulseCount;

  // Fronts collide at any node that the wave reaches along two or more strips at once.
  for (int n = 0; n < kNodeCount; n++) {
    int arrivals = 0;
    for (const int8_t s : stage.layout.nodes[n].strips) {
      if (s == Node::kNoStrip) continue;
      const int neighbour = otherEnd(stage.layout.strips[s], n);
      if (wave->distance.node(neighbour) < wave->distance.node(n)) arrivals++;
    }
    wave->collision[n] = arrivals >= 2;
  }
}

void Shockwave::draw(const Layout& layout, const Wave& wave, Frame& frame) {
  const float reach = wave.distance.furthest() + 1.0f;
  for (int i = 0; i < kLedCount; i++) {
    const float behind = wave.radius - wave.distance.led(i);
    if (behind < -kFront) continue;
    const float shape = behind < 0.0f ? 1.0f + behind / kFront : fastExp2(-behind / (kTail * 0.5f));
    if (shape < 0.004f) continue;
    frame.add(i, wave.color * (shape * (1.0f - wave.distance.led(i) / reach)));
  }

  constexpr float kSparkSeconds = 0.35f;
  constexpr int kSparkLeds = 4;
  for (int n = 0; n < kNodeCount; n++) {
    if (!wave.collision[n]) continue;
    const float since = (wave.radius - wave.distance.node(n)) / kWaveSpeed;
    if (since < 0.0f || since > kSparkSeconds) continue;
    const float flash = 1.0f - since / kSparkSeconds;
    for (const int8_t s : layout.nodes[n].strips) {
      if (s == Node::kNoStrip) continue;
      for (int i = 0; i < kSparkLeds; i++) {
        const float falloff = 1.0f - static_cast<float>(i) / static_cast<float>(kSparkLeds);
        frame.add(ledFrom(layout.strips[s], n, i), palette::kWhite * (flash * flash * falloff));
      }
    }
  }
}

void Shockwave::render(Stage& stage, Frame& frame, float dt) {
  constexpr int kBeats = 4;
  constexpr float kOwnBeatsPerSecond = 2.0f;
  clock_.advance(stage.music, dt, kOwnBeatsPerSecond);
  if (clock_.struck() && ++beats_ >= kBeats) {
    beats_ = 0;
    launch(stage);
  }

  frame.clear();
  for (Wave& wave : waves_) {
    if (!wave.active) continue;
    wave.radius += kWaveSpeed * dt;
    draw(stage.layout, wave, frame);
    if (wave.radius > wave.distance.furthest() + 4.0f * kTail) wave.active = false;
  }
}

void Circuit::route(Stage& stage, int source) {
  // Every strip conducts at its own speed, so the fronts spread unevenly and meet part way along.
  DistanceField::Lengths lengths;
  for (float& length : lengths) length = stage.random.between(0.5f, 1.8f);
  distance_.measure(stage.layout, source, lengths);
}

void Circuit::start(Stage& stage) {
  clock_ = 0.0f;
  route(stage, kHubNode);
}

void Circuit::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kGlow = 0.25f;  // length of the bright leading edge

  const float undrawStart = kDrawSeconds + kHoldSeconds;
  const float undrawEnd = undrawStart + kUndrawSeconds;
  const float before = clock_;
  clock_ += dt;
  if (before < undrawStart && clock_ >= undrawStart) route(stage, kHubNode);  // retreat by a different path
  if (clock_ > undrawEnd + kDarkSeconds) {
    clock_ = 0.0f;
    hue_ = fract(hue_ + 0.19f);
    route(stage, kHubNode);
  }

  const float full = distance_.furthest() + kGlow;
  float reach = full;
  if (clock_ < kDrawSeconds) {
    reach = full * clock_ / kDrawSeconds;
  } else if (clock_ >= undrawStart) {
    reach = full * (1.0f - clamp01((clock_ - undrawStart) / kUndrawSeconds));
  }

  for (int i = 0; i < kLedCount; i++) {
    const float inside = reach - distance_.led(i);
    if (inside <= 0.0f) {
      frame[i] = Color{};
      continue;
    }
    // Current keeps flowing outwards along the lit strips.
    const float flow = 0.5f + 0.5f * sinTurns(distance_.led(i) * 1.5f - clock_ * 0.8f);
    const Color line = themedRainbow(hue_ + distance_.led(i) * 0.05f) * lerp(0.55f, 0.95f, flow);
    frame[i] = mix(line, palette::kWhite, inside < kGlow ? 0.85f * (1.0f - inside / kGlow) : 0.0f);
  }
}

}  // namespace chromance
