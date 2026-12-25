#include "chromance/animations/halloween_animations.h"

#include <algorithm>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kPitches = static_cast<float>(kPitchesPerStrip);

struct Link {
  int8_t from;
  int8_t to;
};

}  // namespace

// ---------------------------------------------------------------- Spider Web

void SpiderWeb::start(Stage& stage) {
  fromHub_.measure(stage.layout, kHubNode);
  fromSpider_.measure(stage.layout, kHubNode);
  origin_ = kHubNode;
  strip_ = stage.layout.nodes[kHubNode].strip(static_cast<Direction>(stage.random.below(kDirectionCount)));
  pause_ = 3.0f;  // let it finish the web first
}

void SpiderWeb::step(Stage& stage) {
  const int node = otherEnd(stage.layout.strips[strip_], origin_);
  lastStrip_ = strip_;
  lastOrigin_ = origin_;
  int options = 0;
  for (const int8_t s : stage.layout.nodes[node].strips) {
    if (s == Node::kNoStrip || s == lastStrip_) continue;
    if (stage.random.below(++options) == 0) strip_ = s;
  }
  origin_ = static_cast<int8_t>(node);
  position_ = 0.0f;
  if (--stepsLeft_ > 0) return;
  // Stop here for a moment. The web trembles.
  stepsLeft_ = 1 + stage.random.below(4);
  pause_ = stage.random.between(0.5f, 1.8f);
  tremble_ = 0.0f;
  fromSpider_.measure(stage.layout, node);
}

void SpiderWeb::render(Stage& stage, Frame& frame, float dt) {
  constexpr Color kPurple = Color(0.42f, 0.0f, 0.72f);
  constexpr Color kOrange = Color(0.8f, 0.24f, 0.0f);
  constexpr Color kSilver = Color(0.85f, 0.78f, 1.0f);
  constexpr Color kSpider = Color(1.0f, 0.42f, 0.0f);
  constexpr float kSpinSeconds = 3.0f;
  constexpr float kPitchesPerSecond = 34.0f;
  constexpr float kBodySize = 3.2f;  // pitches

  clock_ = std::min(clock_ + dt, 100.0f);
  sway_ = fract(sway_ + dt / 6.0f);
  tremble_ = std::min(tremble_ + dt, 10.0f);
  const float spun = (fromHub_.furthest() + 0.4f) * smooth(clock_ / kSpinSeconds);

  if (pause_ > 0.0f) {
    pause_ -= dt;
  } else {
    position_ += kPitchesPerSecond * dt;
    if (position_ >= kPitches) step(stage);
  }

  // Dew catches the light here and there.
  const float dry = std::exp2(-dt / 0.25f);
  if (stage.random.between(0.0f, 1.0f) < dt * 9.0f) dew_[stage.random.below(kLedCount)] = 1.0f;

  const float wave = tremble_ * 3.2f;  // strips
  const float strength = std::exp2(-tremble_ / 0.35f);
  for (int i = 0; i < kLedCount; i++) {
    dew_[i] *= dry;
    const float distance = fromHub_.led(i);
    const float ahead = spun - distance;
    if (ahead <= 0.0f) {
      frame[i] = Color{};
      continue;
    }
    // Bands of purple and orange thread drift slowly outwards.
    const Color thread = mix(kPurple, kOrange, smooth(0.5f + 0.9f * sinTurns(distance * 0.5f - sway_)));
    const float quiver = strength * smooth(1.0f - std::fabs(fromSpider_.led(i) - wave) * 2.0f);
    const float spinning = clamp01(1.0f - ahead * 2.0f) * clamp01((kSpinSeconds - clock_) * 4.0f);
    const float shine = std::max({quiver * 0.8f, spinning, dew_[i] * 0.4f});
    frame[i] = mix(thread * 0.45f, kSilver, shine) * glide(ahead * 4.0f);
  }

  const auto drawBody = [&](int8_t s, int8_t origin, float position) {
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float shape = smooth((1.0f - std::fabs(static_cast<float>(i + 1) - position) / kBodySize) * 1.4f);
      if (shape <= 0.0f) continue;
      Color& pixel = frame[ledFrom(stage.layout.strips[s], origin, i)];
      pixel = mixLight(pixel, mix(kSpider, palette::kWhite, 0.35f * shape), shape);
    }
  };
  drawBody(strip_, origin_, position_);
  if (lastStrip_ != Node::kNoStrip && position_ < kBodySize) drawBody(lastStrip_, lastOrigin_, kPitches + position_);
}

// ---------------------------------------------------------------- Pumpkin Head

void PumpkinHead::start(Stage& stage) {
  constexpr Link kStem[] = {{1, 4}, {1, 5}};
  constexpr Link kLeft[] = {{2, 5}, {2, 6}, {5, 9}, {6, 9}};
  constexpr Link kRight[] = {{0, 3}, {0, 4}, {3, 7}, {4, 7}};
  // The zigzags above and below are its teeth.
  constexpr Link kMouth[] = {{16, 18}, {18, 15}, {15, 17}, {17, 14}, {16, 21}, {21, 23}, {23, 20}, {20, 22}, {22, 19}, {19, 14}};

  parts_.fill(Part::Skin);
  const auto set = [&](const auto& links, Part part) {
    for (const Link& link : links) parts_[stripBetween(stage.layout, link.from, link.to)] = part;
  };
  set(kStem, Part::Stem);
  set(kLeft, Part::LeftEye);
  set(kRight, Part::RightEye);
  set(kMouth, Part::Mouth);
}

void PumpkinHead::render(Stage& stage, Frame& frame, float dt) {
  constexpr Color kSkin = Color(0.3f, 0.055f, 0.0f);
  constexpr Color kStemColor = Color(0.05f, 0.5f, 0.05f);
  constexpr Color kFlame = Color(1.0f, 0.62f, 0.04f);
  constexpr Color kFlameTip = Color(1.0f, 0.36f, 0.0f);
  constexpr float kWinkSeconds = 0.7f;
  constexpr int kNose = 8;

  // A flame is never still: it heads for a new brightness every so often, and gets there gradually.
  untilFlicker_ -= dt;
  if (untilFlicker_ <= 0.0f) {
    untilFlicker_ = stage.random.between(0.06f, 0.28f);
    candleTarget_ = stage.random.between(0.72f, 1.0f);
  }
  candle_ += (candleTarget_ - candle_) * (1.0f - std::exp2(-dt / 0.06f));
  glow_ = fract(glow_ + dt / 3.0f);

  wink_ = std::min(wink_ + dt, 10.0f);
  untilWink_ -= dt;
  if (untilWink_ <= 0.0f) {
    untilWink_ = stage.random.between(4.0f, 8.0f);
    wink_ = 0.0f;
    winkLeft_ = stage.random.coinFlip();
  }
  const float closed = wink_ < kWinkSeconds ? smooth(2.5f * sinTurns(0.5f * wink_ / kWinkSeconds)) : 0.0f;

  const Layout& layout = stage.layout;
  const Point nose = layout.nodes[kNose].position;
  for (int s = 0; s < kStripCount; s++) {
    for (int i = 0; i < kLedsPerStrip; i++) {
      const int led = layout.strips[s].ledFromTop(i);
      const Point p = layout.leds[led].position;
      // The light licks upwards inside the head.
      const float lick = 0.5f + 0.5f * sinTurns(p.y * 0.5f + glow_ * 2.0f + p.x * 0.2f);
      const Color flame = mix(kFlame, kFlameTip, 0.6f * lick) * candle_;
      const Color skin = kSkin * (0.82f + 0.25f * (candle_ - 0.7f) + 0.1f * sinTurns(p.x * 0.38f));
      Color color;
      switch (parts_[s]) {
        case Part::Skin:
          color = mixLight(skin, flame, smooth((0.5f - std::hypot(p.x - nose.x, p.y - nose.y)) * 5.0f));
          break;
        case Part::Stem:
          color = kStemColor;
          break;
        case Part::LeftEye:
          color = mixLight(flame, skin, winkLeft_ ? closed : 0.0f);
          break;
        case Part::RightEye:
          color = mixLight(flame, skin, winkLeft_ ? 0.0f : closed);
          break;
        case Part::Mouth:
          color = flame;
          break;
      }
      frame[led] = color;
    }
  }
}

}  // namespace chromance
