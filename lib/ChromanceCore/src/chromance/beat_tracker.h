#pragma once

#include <array>

namespace chromance {

/// Finds the beat in a stream of numbers that say how much is starting in the music at each moment: drums, notes, chords.
///
/// Two questions are answered separately. How long is a beat? The stream is compared with itself a while ago; the delay at
/// which it looks the most like itself is a beat, or a few. And when is it? Every moment gets a score for how well it
/// ends a chain of evenly spaced, strong starts, after Daniel Ellis, "Beat Tracking by Dynamic Programming" (2007). The
/// chain is then carried on into the future, so a beat is known before it can be heard.
class BeatTracker {
 public:
  static constexpr int kStepsPerSecond = 100;
  static constexpr float kSlowest = 70.0f;  ///< Beats per minute.
  static constexpr float kFastest = 190.0f;

  /// Take in the next step. Call exactly kStepsPerSecond times for every second of sound.
  void step(float onset);

  /// How sure it is that there is a steady beat, 0 to 1.
  float confidence() const { return confidence_; }
  float beatsPerSecond() const { return static_cast<float>(kStepsPerSecond) / period_; }
  /// Steps since the last beat, as of the latest step. Jumps a little when it changes its mind.
  float sinceBeat() const { return sinceBeat_; }

 private:
  // Long enough for four of the slowest beats.
  static constexpr int kHistory = 384;
  static constexpr int kLags = 352;

  float at(int stepsAgo) const { return onsets_[(now_ - stepsAgo + kHistory) % kHistory]; }
  float scoreAt(int stepsAgo) const { return scores_[(now_ - stepsAgo + kHistory) % kHistory]; }
  void findTempo();
  void findBeat();

  std::array<float, kHistory> onsets_{};
  std::array<float, kHistory> scores_{};
  std::array<float, kLags> likeness_{};  ///< With itself so many steps ago, averaged over the last few seconds.
  int now_ = 0;
  int untilTempo_ = 0;
  float mean_ = 0.0f;
  float power_ = 0.0f;
  float period_ = 50.0f;  ///< Steps per beat.
  float confidence_ = 0.0f;
  float sinceBeat_ = 0.0f;
};

}  // namespace chromance
