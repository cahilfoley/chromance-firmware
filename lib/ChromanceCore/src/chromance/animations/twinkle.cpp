#include "chromance/animations/twinkle.h"

#include <iterator>

#include "chromance/theme.h"

namespace chromance {
const Twinkle::Config kStarTwinkle = {palette::kStars, 1, 4.0f, 0.1f, 4.0f, 10.0f, 0.2f, 0.78f, 1, 0.0f, 0.0f};
const Twinkle::Config kChristmasSparkle = {
    palette::kChristmas, static_cast<int>(std::size(palette::kChristmas)), 0.3f, 0.3f, 1.1f, 1.6f, 0.55f, 1.0f, 3, 0.75f, 0.35f};

Twinkle::Star Twinkle::makeStar(Stage& stage, int index) const {
  // Every star has its own stretch of the strip. Stay off the end LEDs so stars never touch at a node.
  const int strip = index / config_.starsPerStrip;
  const int stretch = (kLedsPerStrip - 2) / config_.starsPerStrip;
  const int fromTop = 1 + stretch * (index % config_.starsPerStrip) + stage.random.below(stretch);

  Star star;
  star.led = stage.layout.strips[strip].ledFromTop(fromTop);
  star.peak =
      config_.colors[stage.random.below(config_.colorCount)] * stage.random.between(config_.minPeak, config_.maxPeak);
  star.hold = stage.random.between(0.0f, config_.maxHoldSeconds);
  star.shimmerRate = stage.random.between(3.0f, 6.0f);
  star.clock = -stage.random.between(0.0f, config_.maxRestSeconds);
  return star;
}

float Twinkle::brightness(const Star& star) const {
  if (star.clock <= 0.0f) return 0.0f;
  if (star.clock < config_.growSeconds) return star.clock / config_.growSeconds;
  const float fading = star.clock - config_.growSeconds - star.hold;
  return fading <= 0.0f ? 1.0f : clamp01(1.0f - fading / config_.fadeSeconds);
}

void Twinkle::start(Stage& stage) {
  for (int i = 0; i < kStripCount * config_.starsPerStrip; i++) stars_[i] = makeStar(stage, i);
}

void Twinkle::render(Stage& stage, Frame& frame, float dt) {
  frame.clear();
  for (int i = 0; i < kStripCount * config_.starsPerStrip; i++) {
    Star& star = stars_[i];
    star.clock += dt;
    if (star.clock > config_.growSeconds + star.hold + config_.fadeSeconds) star = makeStar(stage, i);
    const float level = brightness(star);
    if (level <= 0.0f) continue;
    const float flash = config_.glint * clamp01((level - 0.7f) / 0.3f);
    const float flicker = 1.0f - config_.shimmer * (0.5f + 0.5f * sinTurns(star.clock * star.shimmerRate));
    frame[star.led] = mix(star.peak, palette::kWhite, flash) * (level * flicker);
  }
}

}  // namespace chromance
