#include "chromance/beat_tracker.h"

#include <algorithm>
#include <cmath>

#include "chromance/math.h"

namespace chromance {
namespace {

constexpr float kSteps = static_cast<float>(BeatTracker::kStepsPerSecond);
constexpr float kMemorySeconds = 5.0f;  ///< For the tempo.
constexpr int kTempoEvery = 10;         ///< Steps.

}  // namespace

void BeatTracker::step(float onset) {
  // Only what stands out from the average counts.
  mean_ += (onset - mean_) * (1.0f / (1.5f * kSteps));
  const float value = onset - mean_;

  now_ = (now_ + 1) % kHistory;
  onsets_[now_] = value;
  constexpr float kForget = 1.0f / (kMemorySeconds * kSteps);
  power_ += (value * value - power_) * kForget;
  if (value != 0.0f) {
    for (int lag = 0; lag < kLags; lag++) likeness_[lag] += (value * at(lag) - likeness_[lag]) * kForget;
  } else {
    for (float& likeness : likeness_) likeness -= likeness * kForget;
  }

  if (--untilTempo_ <= 0) {
    untilTempo_ = kTempoEvery;
    findTempo();
  }

  // The best chain that ends here: this start, plus the best earlier one about a beat ago.
  constexpr float kChain = 0.95f;
  constexpr float kTightness = 6.0f;
  float best = 0.0f;
  const int first = static_cast<int>(0.6f * period_);
  const int last = std::min(static_cast<int>(1.6f * period_) + 1, kHistory - 1);
  for (int ago = first; ago <= last; ago++) {
    const float earlier = scoreAt(ago);
    if (earlier <= best) continue;
    const float off = kTightness * std::log2(static_cast<float>(ago) / period_);
    best = std::max(best, earlier * fastExp2(-off * off));
  }
  scores_[now_] = (1.0f - kChain) * std::max(value, 0.0f) + kChain * best;

  sinceBeat_ += 1.0f;
  if (sinceBeat_ >= period_) sinceBeat_ -= period_;
  findBeat();
}

void BeatTracker::findTempo() {
  constexpr int kMultiples = 4;
  constexpr float kFiner = 1.004f;
  const auto likenessAt = [this](float lag) {
    const int whole = static_cast<int>(lag);
    if (whole + 1 >= kLags) return 0.0f;
    return lerp(likeness_[whole], likeness_[whole + 1], lag - static_cast<float>(whole));
  };

  float best = 0.0f;
  float bestPeriod = period_;
  for (float tempo = kSlowest; tempo <= kFastest; tempo *= kFiner) {
    const float period = 60.0f * kSteps / tempo;
    float sum = 0.0f;
    for (int k = 1; k <= kMultiples; k++) {
      // Nobody plays like a machine, so a little early or late counts too.
      const float lag = period * static_cast<float>(k);
      sum += likenessAt(lag) + 0.5f * (likenessAt(lag - 1.0f) + likenessAt(lag + 1.0f));
    }
    // A beat at half or twice the speed fits nearly as well. Prefer what people would tap along to.
    const float octaves = std::log2(tempo / 125.0f);
    sum *= fastExp2(-1.2f * octaves * octaves);
    // Changing its mind needs a good reason.
    if (std::fabs(period / period_ - 1.0f) < 0.04f) sum *= 1.2f;
    if (sum > best) {
      best = sum;
      bestPeriod = period;
    }
  }
  const bool same = std::fabs(bestPeriod / period_ - 1.0f) < 0.04f;
  period_ = same ? lerp(period_, bestPeriod, 0.2f) : bestPeriod;
  const float clarity = power_ > 1e-9f ? best / (static_cast<float>(kMultiples) * power_) : 0.0f;
  confidence_ += (clamp01(clarity) - confidence_) * 0.1f;
}

/// Lay a comb over the recent scores and see where its teeth fit best.
void BeatTracker::findBeat() {
  constexpr int kTeeth = 4;
  const int candidates = static_cast<int>(period_);
  float best = -1.0f;
  int bestAgo = 0;
  for (int ago = 0; ago < candidates; ago++) {
    float sum = 0.0f;
    for (int tooth = 0; tooth < kTeeth; tooth++) {
      const int steps = ago + static_cast<int>(period_ * static_cast<float>(tooth) + 0.5f);
      if (steps < kHistory) sum += scoreAt(steps);
    }
    if (sum > best) {
      best = sum;
      bestAgo = ago;
    }
  }
  float error = static_cast<float>(bestAgo) - sinceBeat_;
  if (error > 0.5f * period_) error -= period_;
  if (error < -0.5f * period_) error += period_;
  sinceBeat_ += error * 0.05f;
  if (sinceBeat_ < 0.0f) sinceBeat_ += period_;
  if (sinceBeat_ >= period_) sinceBeat_ -= period_;
}

}  // namespace chromance
