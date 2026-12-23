#include "chromance/animations/twinkle.h"

#include <iterator>

#include "chromance/theme.h"

namespace chromance {
const Twinkle::Config kStarTwinkle = {palette::kStars, 1, 4.0f, 0.1f, 4.0f, 10.0f, 0.2f, 0.78f};
const Twinkle::Config kChristmasSparkle = {
    palette::kChristmas, static_cast<int>(std::size(palette::kChristmas)), 2.5f, 0.2f, 3.3f, 8.0f, 0.31f, 1.0f};

Twinkle::Star Twinkle::makeStar(Stage& stage, int strip) const {
  // Stay off the end LEDs so stars on neighbouring strips never touch at a node.
  const int fromTop = 1 + stage.random.below(kLedsPerStrip - 2);

  Star star;
  star.led = stage.layout.strips[strip].ledFromTop(fromTop);
  star.peak =
      config_.colors[stage.random.below(config_.colorCount)] * stage.random.between(config_.minPeak, config_.maxPeak);
  star.hold = stage.random.between(0.0f, config_.maxHoldSeconds);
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
  for (int strip = 0; strip < kStripCount; strip++) stars_[strip] = makeStar(stage, strip);
}

void Twinkle::render(Stage& stage, Frame& frame, float dt) {
  frame.clear();
  for (int strip = 0; strip < kStripCount; strip++) {
    Star& star = stars_[strip];
    star.clock += dt;
    if (star.clock > config_.growSeconds + star.hold + config_.fadeSeconds) star = makeStar(stage, strip);
    frame[star.led] = star.peak * brightness(star);
  }
}

}  // namespace chromance
