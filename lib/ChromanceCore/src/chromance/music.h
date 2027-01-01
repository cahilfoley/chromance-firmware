#pragma once

#include <algorithm>
#include <array>

#include "chromance/math.h"

namespace chromance {

/// What the wall hears, for animations that dance to it. Everything is zero while there is no music.
struct Music {
  static constexpr int kBands = 8;

  /// Whether there is music with a beat that can be followed.
  bool playing = false;
  /// Position within the beat, from 0 on the beat to 1 on the next.
  float phase = 0.0f;
  float beatsPerSecond = 0.0f;

  // 0 to 1, where 1 is as loud as it has been lately. So they don't depend on the volume.
  float loudness = 0.0f;
  std::array<float, kBands> bands{};  ///< An octave each, from the deepest bass to the highest treble.

  /// How strongly to move right now: 1 on the beat, and falling away until the next one.
  float pulse() const { return playing ? (1.0f - phase) * (1.0f - phase) : 0.0f; }
};

/// Counts beats: those of the music if there is any, or else its own.
class BeatClock {
 public:
  /// Returns how many beats have gone by in `dt` seconds. It never goes backwards. When the music starts, or turns out to
  /// be a little off, it catches up or hangs back for a moment, so nothing jumps.
  float advance(const Music& music, float dt, float ownBeatsPerSecond) {
    float beats = dt * ownBeatsPerSecond;
    if (music.playing) {
      beats = dt * music.beatsPerSecond;
      float behind = fract(music.phase - phase_ - beats);
      if (behind > 0.5f) behind -= 1.0f;
      beats += std::min(std::max(behind * 5.0f * dt, -0.6f * beats), beats);
    }
    const float next = phase_ + beats;
    struck_ = next >= 1.0f;
    phase_ = fract(next);
    return beats;
  }
  float phase() const { return phase_; }
  /// Whether a beat began in the latest step.
  bool struck() const { return struck_; }

 private:
  float phase_ = 0.0f;
  bool struck_ = false;
};

}  // namespace chromance
