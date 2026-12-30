#include "chromance/glitter.h"

#include <cmath>

#include "chromance/math.h"
#include "chromance/numerals.h"

namespace chromance {

void Glitter::render(Random& random, Frame& frame, float dt, float perSecond) {
  constexpr Color kPaleGold = Color(1.0f, 0.85f, 0.5f);
  const float dim = std::exp2(-dt / 0.16f);
  for (float& speck : specks_) speck *= dim;
  for (float due = perSecond * dt; due > 0.0f; due -= 1.0f) {
    if (random.between(0.0f, 1.0f) < due) specks_[random.below(kLedCount)] = random.between(0.5f, 1.0f);
  }
  for (int i = 0; i < kLedCount; i++) {
    if (specks_[i] > 0.02f) brighten(frame[i], kPaleGold * specks_[i]);
  }
}

void limitPower(Frame& frame) {
  constexpr float kMaxAmps = 8.8f;
  constexpr float kAmpsPerChannel = 0.02f;
  float light = 0.0f;
  for (int i = 0; i < kLedCount; i++) {
    const Color& c = frame[i];
    light += c.r * c.r + c.g * c.g + c.b * c.b;
  }
  const float amps = light * kAmpsPerChannel;
  if (amps <= kMaxAmps) return;
  const float keep = fastSqrt(kMaxAmps / amps);
  for (int i = 0; i < kLedCount; i++) frame[i] *= keep;
}

}  // namespace chromance
