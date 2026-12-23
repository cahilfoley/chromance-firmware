#pragma once

#include <array>

#include "chromance/animation.h"

namespace chromance {

/// One slowly breathing point of light per strip, each reappearing somewhere new once it has faded.
class Twinkle : public Animation {
 public:
  struct Config {
    const Color* colors;
    int colorCount;
    float growSeconds;
    float maxHoldSeconds;
    float fadeSeconds;
    float maxRestSeconds;
    float minPeak;
    float maxPeak;
  };

  explicit Twinkle(const Config& config) : config_(config) {}

  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  struct Star {
    Color peak;
    float hold = 0.0f;
    float clock = 0.0f;  ///< Negative while resting, then seconds since it began to grow.
    int led = 0;
  };

  Star makeStar(Stage& stage, int strip) const;
  float brightness(const Star& star) const;

  const Config config_;
  std::array<Star, kStripCount> stars_{};
};

extern const Twinkle::Config kStarTwinkle;
extern const Twinkle::Config kChristmasSparkle;

}  // namespace chromance
