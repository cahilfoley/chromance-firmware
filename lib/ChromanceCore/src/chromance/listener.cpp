#include "chromance/listener.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "chromance/math.h"

namespace chromance {
namespace {

/// How far below the recent peak a band still counts. Less than that is hiss between the notes.
constexpr float kRange = 40.0f;
constexpr float kStepSeconds = 1.0f / static_cast<float>(BeatTracker::kStepsPerSecond);

}  // namespace

Listener::Listener(float silence) : silence_(silence) {
  for (int i = 0; i < kWindow / 2; i++) {
    shape_[i] = 0.5f - 0.5f * std::cos(2.0f * kPi * (static_cast<float>(i) + 0.5f) / static_cast<float>(kWindow));
  }
  for (int i = 0; i < kWindow; i++) sines_[i] = std::sin(2.0f * kPi * static_cast<float>(i) / static_cast<float>(kWindow));
  loudest_.fill(silence_);
  levels_.fill(silence_);
  lastLevels_.fill(silence_);
}

void Listener::hear(const float* samples, int count) {
  for (int i = 0; i < count; i++) {
    recent_[next_] = samples[i];
    next_ = (next_ + 1) % kWindow;
    if (--untilAnalysis_ == 0) {
      untilAnalysis_ = kHop;
      analyse();
    }
  }
}

void Listener::analyse() {
  // A Fourier transform of kWindow real numbers, done as one of half as many complex ones.
  constexpr int kHalf = kWindow / 2;
  for (int i = 0; i < kHalf; i++) {
    const auto windowed = [this](int at) {
      return recent_[(next_ + at) % kWindow] * shape_[at < kHalf ? at : kWindow - 1 - at];
    };
    work_[2 * i] = windowed(2 * i);
    work_[2 * i + 1] = windowed(2 * i + 1);
  }
  for (int i = 1, j = 0; i < kHalf; i++) {
    int bit = kHalf >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) {
      std::swap(work_[2 * i], work_[2 * j]);
      std::swap(work_[2 * i + 1], work_[2 * j + 1]);
    }
  }
  for (int size = 2; size <= kHalf; size *= 2) {
    const int turn = kWindow / size;
    for (int k = 0; k < size / 2; k++) {
      const float c = sines_[(k * turn + kWindow / 4) % kWindow];
      const float s = -sines_[k * turn];
      for (int start = k; start < kHalf; start += size) {
        float* a = &work_[2 * start];
        float* b = a + size;
        const float re = b[0] * c - b[1] * s;
        const float im = b[0] * s + b[1] * c;
        b[0] = a[0] - re;
        b[1] = a[1] - im;
        a[0] += re;
        a[1] += im;
      }
    }
  }
  const auto powerAt = [this](int bin) {
    const float* a = &work_[2 * bin];
    const float* b = &work_[2 * (kHalf - bin)];
    const float evenRe = 0.5f * (a[0] + b[0]);
    const float evenIm = 0.5f * (a[1] - b[1]);
    const float oddRe = 0.5f * (a[1] + b[1]);
    const float oddIm = -0.5f * (a[0] - b[0]);
    const float c = sines_[(bin + kWindow / 4) % kWindow];
    const float s = -sines_[bin];
    const float re = evenRe + oddRe * c - oddIm * s;
    const float im = evenIm + oddRe * s + oddIm * c;
    return re * re + im * im;
  };

  constexpr float kScale = 16.0f / (static_cast<float>(kWindow) * static_cast<float>(kWindow));
  float total = 0.0f;
  float onset = 0.0f;
  int bin = 1;
  for (int band = 0; band < Music::kBands; band++) {
    float power = 0.0f;
    for (const int end = 2 << band; bin < std::min(end, kHalf); bin++) power += powerAt(bin) * kScale;
    total += power;
    float& loudest = loudest_[band];
    const float level = std::max(10.0f * std::log10(power + 1e-10f), std::max(silence_, loudest - kRange));
    loudest = std::max(level, loudest - 1.5f * kStepSeconds);
    onset += std::max(level - lastLevels_[band], 0.0f);
    lastLevels_[band] = levels_[band];
    levels_[band] = level;

    const float height = loudest > silence_ + 6.0f ? clamp01(1.0f + (level - loudest) * (1.0f / 24.0f)) : 0.0f;
    shown_[band] = std::max(height, shown_[band] - 4.0f * kStepSeconds);
  }
  onset_ = onset;
  tracker_.step(onset);

  const float level = 10.0f * std::log10(total + 1e-10f);
  float highest = silence_;
  for (const float loudest : loudest_) highest = std::max(highest, loudest);
  loudness_ = highest > silence_ + 6.0f ? std::max(clamp01(1.0f + (level - highest) * (1.0f / 30.0f)), loudness_ - 3.0f * kStepSeconds) : 0.0f;

  // A break in a song is no reason to stop dancing, but the end of it is.
  // Judged by the average, because electrical ticks can be loud and regular too, but they are over in an instant.
  average_ += (total - average_) * (kStepSeconds / 0.4f);
  quietSeconds_ = 10.0f * std::log10(average_ + 1e-10f) > silence_ + 10.0f ? 0.0f : quietSeconds_ + kStepSeconds;
  playing_ = quietSeconds_ < 1.5f && tracker_.confidence() > (playing_ ? 0.18f : 0.3f);
}

Music Listener::music() const {
  // The middle of the window is when things are heard, and a start shows most clearly a step or so after that.
  constexpr float kLate = 1.6f;
  Music music;
  music.playing = playing_;
  music.beatsPerSecond = playing_ ? tracker_.beatsPerSecond() : 0.0f;
  music.phase = playing_ ? fract((tracker_.sinceBeat() + kLate) * kStepSeconds * tracker_.beatsPerSecond()) : 0.0f;
  music.loudness = loudness_;
  music.bands = shown_;
  return music;
}

}  // namespace chromance
