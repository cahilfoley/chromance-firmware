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

// ---------------------------------------------------------------- Redback Spider

void RedbackSpider::start(Stage& stage) {
  // The head is the hub. Four legs a side leave it through two shared joints, and end at the outer corners.
  struct Leg {
    Link link;
    int8_t reach;
    float beat;
  };
  constexpr Leg kLegs[] = {
      {{15, 12}, 0, 0.0f},  {{12, 5}, 1, 0.0f},  {{5, 2}, 2, 0.0f},    {{5, 9}, 2, 0.5f},  {{9, 6}, 3, 0.5f},
      {{12, 16}, 1, 0.25f}, {{16, 13}, 2, 0.25f}, {{16, 21}, 2, 0.75f},  // left
      {{15, 11}, 0, 0.5f},  {{11, 4}, 1, 0.5f},  {{4, 0}, 2, 0.5f},    {{4, 7}, 2, 0.0f},  {{7, 3}, 3, 0.0f},
      {{11, 14}, 1, 0.75f}, {{14, 10}, 2, 0.75f}, {{14, 19}, 2, 0.25f},  // right, half a step behind
  };
  constexpr Link kBody[] = {{15, 17}, {17, 22}, {22, 24}, {15, 18}, {18, 23}, {23, 24}};
  constexpr Link kStripe[] = {{15, 20}, {20, 22}, {20, 23}};

  const auto set = [&](const Link& link, Part part, int8_t reach, float beat) {
    pieces_[stripBetween(stage.layout, link.from, link.to)] = {part, link.from, reach, beat};
  };
  for (const Leg& leg : kLegs) set(leg.link, Part::Leg, leg.reach, leg.beat);
  for (const Link& link : kBody) set(link, Part::Body, 0, 0.0f);
  for (const Link& link : kStripe) set(link, Part::Stripe, link.from == kHubNode ? 0 : 1, 0.0f);
  set({15, 8}, Part::Head, 0, 0.0f);
}

void RedbackSpider::render(Stage& stage, Frame& frame, float dt) {
  constexpr Color kLegColor = Color(0.22f, 0.03f, 0.4f);
  constexpr Color kKnee = Color(0.62f, 0.4f, 0.85f);
  constexpr Color kBodyColor = Color(0.5f, 0.1f, 0.75f);
  constexpr Color kRedStripe = Color(1.0f, 0.0f, 0.02f);

  walk_ = fract(walk_ + dt / 1.8f);
  breath_ = fract(breath_ + dt / 2.6f);
  startle_ = std::min(startle_ + dt, 10.0f);
  untilStartle_ -= dt;
  if (untilStartle_ <= 0.0f) {
    untilStartle_ = stage.random.between(5.0f, 9.0f);
    startle_ = 0.0f;
  }
  // It rears up: a flash runs from the head to the tips of its legs.
  const float rush = startle_ * 9.0f;  // strips
  const float fright = std::exp2(-startle_ / 0.4f) * smooth(startle_ / 0.08f);

  frame.clear();
  for (int s = 0; s < kStripCount; s++) {
    const Piece& piece = pieces_[s];
    if (piece.part == Part::None) continue;
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float along = static_cast<float>(piece.reach) + static_cast<float>(i + 1) / kPitches;
      Color color;
      switch (piece.part) {
        case Part::None:
          break;
        case Part::Leg: {
          // Each step travels down the leg, and the four legs of a side take turns.
          const float step = smooth(1.6f * sinTurns(along * 0.3f - walk_ + piece.beat) - 0.5f);
          const float flash = fright * smooth(1.0f - std::fabs(along - rush) * 0.8f);
          color = mix(kLegColor, kKnee, std::max(0.75f * step, flash));
          break;
        }
        case Part::Body:
          color = kBodyColor * (0.85f + 0.15f * sinTurns(breath_));
          break;
        case Part::Stripe:
          color = mix(kRedStripe * (0.82f + 0.18f * sinTurns(breath_ - along * 0.2f)), palette::kWhite, 0.25f * fright);
          // The stripe is widest at the front and tapers off at the back.
          if (piece.reach > 0) color = mixLight(color, Color{}, smooth((along - 1.35f) / 0.35f));
          break;
        case Part::Head: {
          // Only a short head, with two eyes for a face.
          const float shape = smooth((0.55f - along) / 0.2f);
          color = mix(kBodyColor, kRedStripe, smooth(1.0f - std::fabs(along - 0.36f) / 0.14f)) * shape;
          break;
        }
      }
      frame[ledFrom(stage.layout.strips[s], piece.from, i)] = color;
    }
  }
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
