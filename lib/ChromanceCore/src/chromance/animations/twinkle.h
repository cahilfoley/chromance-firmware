#pragma once

#include <array>

#include "chromance/animation.h"

namespace chromance {

/// Points of light that come and go, each reappearing somewhere new on its strip once it has faded.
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
    int starsPerStrip;  ///< Up to kMaxStarsPerStrip.
    float glint;        ///< How white a star flashes at its brightest, from 0 to 1.
    float shimmer;      ///< How much it flickers, from 0 to 1.
  };

  explicit Twinkle(const Config& config) : config_(config) {}

  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kMaxStarsPerStrip = 3;
  struct Star {
    Color peak;
    float hold = 0.0f;
    float clock = 0.0f;  ///< Negative while resting, then seconds since it began to grow.
    int led = 0;
    float shimmerRate = 0.0f;  ///< Flickers per second.
  };

  Star makeStar(Stage& stage, int index) const;
  float brightness(const Star& star) const;

  const Config config_;
  std::array<Star, kStripCount * kMaxStarsPerStrip> stars_{};
};

extern const Twinkle::Config kStarTwinkle;
extern const Twinkle::Config kChristmasSparkle;

}  // namespace chromance
