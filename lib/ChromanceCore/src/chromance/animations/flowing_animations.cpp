#include "chromance/animations/flowing_animations.h"

#include <algorithm>
#include <cmath>

#include "chromance/theme.h"

namespace chromance {
namespace {

// The wall reaches from -2 at the top to 2 at the bottom, and 2.6 to either side.
constexpr float kBottom = 2.0f;
constexpr float kSide = 2.598f;

/// From black through red and orange to pale yellow.
Color flame(float heat) {
  heat = clamp01(heat);
  return {clamp01(heat * 2.2f), 0.8f * clamp01(heat * 1.35f - 0.3f), clamp01(heat * 1.2f - 0.82f)};
}

}  // namespace

// ---------------------------------------------------------------- Campfire

void Campfire::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kRates[4] = {0.83f, 1.37f, 0.41f, 0.23f};  // turns per second
  for (int i = 0; i < 4; i++) drift_[i] = fract(drift_[i] + dt * kRates[i]);
  const float gust = 0.12f * sinTurns(drift_[3]) + 0.06f * sinTurns(drift_[2] + 0.3f);

  for (int i = 0; i < kLedCount; i++) {
    const Point p = stage.layout.leds[i].position;
    const float up = (kBottom - p.y) * 0.25f;  // 0 to 1
    const float x = p.x - gust * up * 3.0f;
    // Tongues that climb. Each layer bends the next, so they never repeat.
    const float bend = 0.16f * sinTurns(up * 1.6f + drift_[0] + x * 0.2f);
    const float coarse = sinTurns(x * 0.62f + bend + 0.1f) * sinTurns(up * 1.1f + drift_[0] - x * 0.13f);
    const float fine = sinTurns(x * 1.3f - bend * 2.0f) * sinTurns(up * 2.3f + drift_[1] + x * 0.31f);
    const float reach = 0.78f - 0.2f * std::fabs(x) + 0.08f * sinTurns(drift_[2] + x * 0.11f);
    const float heat = (reach - up) * 1.25f + (0.34f * coarse + 0.2f * fine) * (0.35f + up) + 0.1f;
    frame[i] = flame(heat);
  }

  untilEmber_ -= dt;
  if (untilEmber_ <= 0.0f) {
    untilEmber_ = stage.random.between(0.25f, 0.9f);
    const auto free = std::find_if(embers_.begin(), embers_.end(), [](const Ember& e) { return e.position.y < -2.3f || e.age > 900.0f; });
    if (free != embers_.end()) *free = {{stage.random.between(-0.9f, 0.9f), 0.6f}, 0.0f, stage.random.between(0.0f, 1.0f)};
  }
  for (Ember& ember : embers_) {
    if (ember.age > 900.0f || ember.position.y < -2.3f) continue;
    ember.age += dt;
    ember.position.y -= dt * 1.1f;
    ember.position.x += dt * (0.45f * sinTurns(ember.sway + ember.age * 0.6f) + gust);
    const float glow = smooth(ember.age * 2.0f) * (0.75f + 0.25f * sinTurns(ember.age * 3.1f));
    constexpr float kSize = 0.2f;
    for (int i = 0; i < kLedCount; i++) {
      const float dx = stage.layout.leds[i].position.x - ember.position.x;
      const float dy = stage.layout.leds[i].position.y - ember.position.y;
      const float squared = dx * dx + dy * dy;
      if (squared >= kSize * kSize) continue;
      const float shine = glow * (1.0f - squared * (1.0f / (kSize * kSize)));
      frame[i] = mixLight(frame[i], Color(1.0f, 0.55f, 0.12f), shine);
    }
  }
}

// ---------------------------------------------------------------- Aurora

void Aurora::start(Stage& stage) {
  for (auto& curtain : drift_) {
    for (float& phase : curtain) phase = stage.random.between(0.0f, 1.0f);
  }
}

void Aurora::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kRates[4] = {0.031f, 0.053f, 0.11f, 0.043f};  // turns per second
  constexpr float kBase[kCurtains] = {1.35f, 0.45f, -0.45f};
  constexpr Color kLow[kCurtains] = {Color(0.0f, 1.0f, 0.4f), Color(0.05f, 0.95f, 0.6f), Color(0.0f, 0.75f, 0.85f)};
  constexpr Color kHigh[kCurtains] = {Color(0.15f, 0.2f, 0.9f), Color(0.6f, 0.0f, 0.95f), Color(0.9f, 0.05f, 0.6f)};
  constexpr float kTall = 1.9f;
  for (int c = 0; c < kCurtains; c++) {
    const float way = c % 2 == 0 ? 1.0f : -1.0f;
    for (int i = 0; i < 4; i++) drift_[c][i] = fract(drift_[c][i] + way * dt * kRates[i]);
  }

  // The curtains only change slowly from left to right, so a few columns will do. In between, blend.
  constexpr int kColumns = 33;
  constexpr float kPerColumn = 2.0f * kSide / static_cast<float>(kColumns - 1);
  struct Column {
    float hem;
    float shine;
  };
  std::array<std::array<Column, kColumns>, kCurtains> columns;
  for (int c = 0; c < kCurtains; c++) {
    const auto& drift = drift_[c];
    for (int n = 0; n < kColumns; n++) {
      const float x = static_cast<float>(n) * kPerColumn - kSide;
      const float fold = 0.5f + 0.5f * sinTurns(x * 0.85f + 0.35f * sinTurns(x * 0.3f + drift[3]) + drift[2]);
      const float presence = 0.55f + 0.45f * sinTurns(x * 0.12f - drift[3] + 0.2f);
      columns[c][n] = {kBase[c] + 0.42f * sinTurns(x * 0.16f + drift[0]) + 0.2f * sinTurns(x * 0.37f - drift[1]),
                       lerp(0.45f, 1.0f, fold) * presence};
    }
  }

  for (int i = 0; i < kLedCount; i++) {
    const Point p = stage.layout.leds[i].position;
    const float place = std::max((p.x + kSide) * (1.0f / kPerColumn), 0.0f);
    const int n = std::min(static_cast<int>(place), kColumns - 2);
    const float t = place - static_cast<float>(n);
    Color sky(0.0f, 0.015f, 0.07f);
    for (int c = 0; c < kCurtains; c++) {
      const Column& left = columns[c][n];
      const Column& right = columns[c][n + 1];
      const float up = lerp(left.hem, right.hem, t) - p.y;
      if (up <= 0.0f || up >= kTall) continue;
      // A crisp hem, and rays that fade upwards.
      const float height = up * (1.0f / kTall);
      const float shine = glide(up * 4.5f) * (1.0f - height) * lerp(left.shine, right.shine, t);
      const Color light = mix(kLow[c], kHigh[c], smooth(height * 1.3f)) * shine;
      sky = {std::max(sky.r, light.r), std::max(sky.g, light.g), std::max(sky.b, light.b)};
    }
    frame[i] = sky;
  }
}

// ---------------------------------------------------------------- Lava Lamp

void LavaLamp::start(Stage& stage) {
  for (size_t i = 0; i < blobs_.size(); i++) {
    blobs_[i] = {fract(static_cast<float>(i) * 0.382f), stage.random.between(0.0f, 1.0f)};
  }
  hue_ = stage.random.between(0.0f, 1.0f);
}

void LavaLamp::render(Stage& stage, Frame& frame, float dt) {
  constexpr int kBlobs = 6;
  constexpr float kHueSeconds = 150.0f;
  constexpr float kReach = 2.1f;  // how far a blob pulls at others, in radii
  hue_ = fract(hue_ + dt / kHueSeconds);

  std::array<Point, kBlobs> middles;
  std::array<float, kBlobs> sizes;
  std::array<Color, kBlobs> colors;
  for (int b = 0; b < kBlobs; b++) {
    Blob& blob = blobs_[b];
    const float n = static_cast<float>(b);
    blob.climb = fract(blob.climb + dt * (0.045f + 0.008f * n));
    blob.sway = fract(blob.sway + dt * (0.03f + 0.005f * n));
    // Lingers at the top and the bottom, as wax does while it cools and warms.
    const float y = 1.35f * sinTurns(blob.climb + 0.04f * sinTurns(blob.climb * 2.0f));
    // The wall is narrow at the bottom.
    const float room = lerp(1.9f, 0.55f, clamp01((y + 0.4f) * 0.55f));
    middles[b] = {room * sinTurns(n * 0.29f + 0.22f * sinTurns(blob.sway)), y};
    const float size = 0.62f + 0.16f * sinTurns(n * 0.41f);
    sizes[b] = 1.0f / (kReach * kReach * size * size);
    colors[b] = themedRainbow(hue_ + 0.03f * n - 0.07f);
  }

  const Color glass = themedRainbow(hue_ + 0.55f) * 0.2f;
  for (int i = 0; i < kLedCount; i++) {
    const Point p = stage.layout.leds[i].position;
    float field = 0.0f;
    Color wax;
    for (int b = 0; b < kBlobs; b++) {
      const float dx = p.x - middles[b].x;
      const float dy = p.y - middles[b].y;
      const float left = 1.0f - (dx * dx + dy * dy) * sizes[b];
      if (left <= 0.0f) continue;
      const float pull = left * left;
      field += pull;
      wax = wax + colors[b] * pull;
    }
    const float strongest = std::max(wax.r, std::max(wax.g, wax.b));
    if (strongest > 0.0f) wax *= 1.0f / strongest;
    const float inside = glide((field - 0.48f) * 3.0f);
    // Brighter towards the middle.
    frame[i] = mixLight(glass, wax * lerp(0.72f, 1.0f, clamp01((field - 0.8f) * 1.4f)), inside);
  }
}

// ---------------------------------------------------------------- Wave Pool

void WavePool::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kStep = 0.01f;
  constexpr float kPull = 300.0f;   // between neighbouring columns
  constexpr float kCalm = 0.35f;    // share of the movement lost per second
  constexpr float kSwing = 7.5f;    // how hard the tilted surface falls back
  constexpr float kRest = 0.1f;     // just below the middle of the wall

  untilKnock_ -= dt;
  if (untilKnock_ <= 0.0f) {
    untilKnock_ = stage.random.between(3.0f, 5.5f);
    if (stage.random.below(3) == 0) {
      // Something falls in.
      const int at = 4 + stage.random.below(kColumns - 8);
      for (int c = 0; c < kColumns; c++) {
        const float away = static_cast<float>(c - at) * 0.45f;
        speed_[c] -= 4.2f * fastExp2(-away * away);
      }
    } else {
      // Push the way it is already going, like a swing.
      const float way = tiltSpeed_ == 0.0f ? 1.0f : (tiltSpeed_ > 0.0f ? 1.0f : -1.0f);
      tiltSpeed_ += way * stage.random.between(1.0f, 1.6f);
    }
  }

  leftover_ += dt;
  while (leftover_ >= kStep) {
    leftover_ -= kStep;
    tiltSpeed_ += (-kSwing * tilt_ - 0.35f * tiltSpeed_) * kStep;
    tilt_ += tiltSpeed_ * kStep;
    float mean = 0.0f;
    for (int c = 0; c < kColumns; c++) {
      const float left = height_[std::max(c - 1, 0)];
      const float right = height_[std::min(c + 1, kColumns - 1)];
      speed_[c] = (speed_[c] + (left + right - 2.0f * height_[c]) * kPull * kStep) * (1.0f - kCalm * 2.0f * kStep);
    }
    for (int c = 0; c < kColumns; c++) mean += height_[c] += speed_[c] * kStep;
    mean *= 1.0f / static_cast<float>(kColumns);
    for (int c = 0; c < kColumns; c++) {
      height_[c] -= mean;  // water neither comes nor goes
      const float churn = std::fabs(speed_[c] + tiltSpeed_ * (static_cast<float>(c) - 12.0f) * (kSide / 12.0f));
      const float wanted = clamp01(churn * 0.7f - 0.35f);
      foam_[c] = wanted > foam_[c] ? std::min(foam_[c] + 7.0f * kStep, wanted) : std::max(foam_[c] - 0.8f * kStep, wanted);
    }
  }
  shimmer_[0] = fract(shimmer_[0] + dt * 0.21f);
  shimmer_[1] = fract(shimmer_[1] + dt * 0.13f);

  for (int i = 0; i < kLedCount; i++) {
    const Point p = stage.layout.leds[i].position;
    const float place = clamp01((p.x + kSide) * (0.5f / kSide)) * static_cast<float>(kColumns - 1);
    const int c = std::min(static_cast<int>(place), kColumns - 2);
    const float t = place - static_cast<float>(c);
    const float surface = kRest - lerp(height_[c], height_[c + 1], t) - tilt_ * p.x;
    const float depth = p.y - surface;
    if (depth <= 0.0f) {
      frame[i] = Color{};
      continue;
    }
    const float light = sinTurns(p.x * 0.45f + depth * 0.3f + shimmer_[0]) * sinTurns(depth * 0.7f - p.x * 0.25f + shimmer_[1]);
    const Color water = mix(Color(0.0f, 0.72f, 0.85f), Color(0.0f, 0.08f, 0.6f), smooth(depth * 0.45f)) * (0.82f + 0.18f * light);
    const float crest = clamp01(1.0f - depth * 3.0f) * lerp(0.35f, 1.0f, lerp(foam_[c], foam_[c + 1], t));
    frame[i] = mix(water, Color(0.85f, 0.95f, 1.0f), crest) * glide(depth * 3.6f);
  }
}

}  // namespace chromance
