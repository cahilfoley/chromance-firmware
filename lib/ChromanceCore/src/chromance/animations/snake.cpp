#include "chromance/animations/snake.h"

#include <algorithm>

#include "chromance/strip_graph.h"
#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kStepSeconds = 1.0f / 24.0f;
constexpr float kDissolveSeconds = 1.6f;
constexpr int kGrowth = 7;
constexpr int kNever = -100000;

}  // namespace

bool Snake::onStrip(const Strip& strip) const {
  const int first = std::min(strip.ledFromTop(0), strip.ledFromTop(kLedsPerStrip - 1));
  for (int i = 0; i < grown_; i++) {
    const int led = bodyLed(i);
    if (led >= first && led < first + kLedsPerStrip) return true;
  }
  return false;
}

void Snake::start(Stage& stage) { hatch(stage); }

void Snake::hatch(Stage& stage) {
  visitedAt_.fill(kNever);
  head_ = 0;
  length_ = kStartLength;
  grown_ = 0;
  steps_ = 0;
  untilStep_ = 0.0f;
  dying_ = -1.0f;

  strip_ = static_cast<int8_t>(stage.random.below(kStripCount));
  const Strip& strip = stage.layout.strips[strip_];
  origin_ = stage.random.coinFlip() ? strip.topNode : strip.bottomNode;
  visitedAt_[origin_] = 0;
  position_ = -1;
  placeFood(stage);
}

void Snake::placeFood(Stage& stage) {
  // The snake covers at most half the wall, so a free strip always turns up quickly.
  for (int attempt = 0; attempt < 200; attempt++) {
    foodStrip_ = static_cast<int8_t>(stage.random.below(kStripCount));
    if (foodStrip_ != strip_ && !onStrip(stage.layout.strips[foodStrip_])) break;
  }
  const int fromTop = 3 + stage.random.below(kLedsPerStrip - 6);
  foodLed_ = static_cast<int16_t>(stage.layout.strips[foodStrip_].ledFromTop(fromTop));
}

int8_t Snake::chooseStrip(Stage& stage, int node) const {
  DistanceField toFood;
  const Strip& foodStrip = stage.layout.strips[foodStrip_];
  toFood.measure(stage.layout, foodStrip.topNode, foodStrip.bottomNode);

  int8_t best = Node::kNoStrip;
  float bestCost = 1e6f;
  for (const int8_t candidate : stage.layout.nodes[node].strips) {
    if (candidate == Node::kNoStrip) continue;
    const Strip& strip = stage.layout.strips[candidate];
    const int end = otherEnd(strip, node);
    if (onStrip(strip) || crosses(end)) continue;
    // A pinch of randomness stops it from taking the same route every time two are equally short.
    const float cost = (candidate == foodStrip_ ? -1.0f : toFood.node(end)) + stage.random.between(0.0f, 0.4f);
    if (cost < bestCost) {
      bestCost = cost;
      best = candidate;
    }
  }
  return best;
}

void Snake::step(Stage& stage) {
  if (++position_ == kLedsPerStrip) {
    const int node = otherEnd(stage.layout.strips[strip_], origin_);
    const int8_t next = chooseStrip(stage, node);
    if (next == Node::kNoStrip) {
      dying_ = 0.0f;
      for (float& when : dissolveAt_) when = stage.random.between(0.0f, kDissolveSeconds);
      return;
    }
    strip_ = next;
    origin_ = node;
    position_ = 0;
    visitedAt_[node] = steps_;
  }

  steps_++;
  head_ = (head_ + 1) % kMaxLength;
  body_[head_] = static_cast<int16_t>(ledFrom(stage.layout.strips[strip_], origin_, position_));
  grown_ = std::min(grown_ + 1, length_);

  if (body_[head_] == foodLed_) {
    length_ = std::min(length_ + kGrowth, kMaxLength - 1);
    placeFood(stage);
  }
}

void Snake::render(Stage& stage, Frame& frame, float dt) {
  constexpr Color kHead = Color(0.75f, 1.0f, 0.35f);
  constexpr Color kBody = Color(0.05f, 0.85f, 0.1f);
  constexpr Color kTailEnd = Color(0.0f, 0.3f, 0.35f);

  pulse_ = fract(pulse_ + dt * 1.2f);
  if (dying_ >= 0.0f) {
    dying_ += dt;
    if (dying_ > kDissolveSeconds + 0.6f) hatch(stage);
  } else {
    untilStep_ -= dt;
    while (untilStep_ <= 0.0f && dying_ < 0.0f) {
      untilStep_ += kStepSeconds;
      step(stage);
    }
  }

  frame.clear();
  for (int i = grown_ - 1; i >= 0; i--) {
    Color color = i < 2 ? kHead : mix(kBody, kTailEnd, static_cast<float>(i) / static_cast<float>(length_));
    if (dying_ >= 0.0f) {
      // Turn red, then blink out one LED at a time.
      const float left = 1.0f - (dying_ - dissolveAt_[i]) * 5.0f;
      color = mix(color, palette::kRed, clamp01(dying_ * 4.0f)) * clamp01(left);
    }
    frame[bodyLed(i)] = color;
  }

  if (dying_ < 0.0f) {
    const float glow = 0.55f + 0.45f * sinTurns(pulse_);
    const Strip& strip = stage.layout.strips[foodStrip_];
    for (int i = 0; i < kLedsPerStrip; i++) {
      const int led = strip.ledFromTop(i);
      const int away = std::abs(led - foodLed_);
      if (away <= 1) frame.add(led, Color(1.0f, 0.25f, 0.0f) * (away == 0 ? 1.0f : 0.3f * glow));
    }
  }
}

}  // namespace chromance
