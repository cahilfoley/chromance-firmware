#pragma once

#include <array>

#include "chromance/beat_tracker.h"
#include "chromance/music.h"

namespace chromance {

/// The wall's ear: turns sound from a microphone into Music. Keeps nothing of the sound but the last 32 milliseconds.
class Listener {
 public:
  static constexpr int kSampleRate = 16000;

  /// Nothing below `silence` counts, in decibels below full scale: it is the room, or the microphone itself. Music has to be
  /// about 10 above it. The default suits digital microphones.
  explicit Listener(float silence = -78.0f);

  /// Take in samples, from -1 to 1, in chunks of any size.
  void hear(const float* samples, int count);

  /// As of the last sample. The beat is where it is now, not where it was when it was last heard: the time the analysis
  /// takes has been made up for.
  Music music() const;

  /// How much is starting right now. For tests and tuning.
  float onset() const { return onset_; }
  const BeatTracker& tracker() const { return tracker_; }

 private:
  const float silence_;
  static constexpr int kWindow = 512;
  static constexpr int kHop = kSampleRate / BeatTracker::kStepsPerSecond;

  void analyse();

  std::array<float, kWindow> recent_{};  ///< A ring.
  int next_ = 0;
  int untilAnalysis_ = kHop;

  std::array<float, kWindow / 2> shape_;  ///< First half of the window function.
  std::array<float, kWindow> sines_;      ///< A full circle.
  std::array<float, kWindow> work_;       ///< Complex numbers, real and imaginary in turn.

  std::array<float, Music::kBands> levels_{};      ///< Decibels.
  std::array<float, Music::kBands> lastLevels_{};  ///< One step earlier.
  std::array<float, Music::kBands> loudest_;       ///< Lately, in decibels.
  std::array<float, Music::kBands> shown_{};
  float loudness_ = 0.0f;
  float onset_ = 0.0f;
  float average_ = 0.0f;  ///< Power.
  float quietSeconds_ = 0.0f;
  bool playing_ = false;
  BeatTracker tracker_;
};

}  // namespace chromance
