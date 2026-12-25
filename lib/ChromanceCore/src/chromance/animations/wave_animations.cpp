#include "chromance/animations/wave_animations.h"

#include <iterator>

#include "chromance/theme.h"

namespace chromance {
namespace {

/// hue = x * perX + y * perY + radius * perRadius + bearing * perTurn - time * speed   (all in turns)
/// perTurn must be a whole number, otherwise there is a visible seam at 12:00.
struct RainbowStyle {
  float perX;
  float perY;
  float perRadius;
  float perTurn;
  float speed;
};

constexpr RainbowStyle kStyles[] = {
    {0.00f, 0.22f, 0.00f, 0.0f, 0.19f},  // downwards
    {0.00f, 0.00f, 0.33f, 0.0f, 0.33f},  // rings spreading from the hub
    {0.00f, 0.00f, 0.05f, 1.0f, 0.11f},  // pinwheel, turning clockwise
    {0.165f, 0.0f, 0.00f, 0.0f, 0.22f},  // left to right
};

constexpr float kRainbowLevel = 200.0f / 255.0f;

}  // namespace

void RainbowWave::start(Stage& stage) {
  style_ = stage.visit % static_cast<int>(std::size(kStyles));
  phase_ = 0.0f;
}

void RainbowWave::render(Stage& stage, Frame& frame, float dt) {
  const RainbowStyle& style = kStyles[style_];
  phase_ = fract(phase_ + style.speed * dt);
  for (int i = 0; i < kLedCount; i++) {
    const Led& led = stage.layout.leds[i];
    const float hue = led.position.x * style.perX + led.position.y * style.perY + led.radius * style.perRadius +
                      led.bearing * style.perTurn - phase_;
    frame[i] = themedRainbow(hue) * kRainbowLevel;
  }
}

void FestiveWave::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kBandsPerStrip = 0.33f;
  constexpr float kBandsPerSecond = 0.32f;
  constexpr float kLevel = 155.0f / 255.0f;

  phase_ = fract(phase_ + kBandsPerSecond * dt);
  for (int i = 0; i < kLedCount; i++) {
    const float wave = sinTurns(stage.layout.leds[i].position.x * kBandsPerStrip + phase_);
    // Cubing holds the middle of the transition, giving wide bands with a soft amber edge.
    const float red = 0.5f + 0.5f * wave * wave * wave;
    frame[i] = mix(palette::kGreen, palette::kRed, red) * kLevel;
  }
}

void FlatRainbow::render(Stage&, Frame& frame, float dt) {
  constexpr float kSecondsPerCycle = 30.0f;
  hue_ = fract(hue_ + dt / kSecondsPerCycle);
  frame.fill(rainbow(hue_) * kRainbowLevel);
}

}  // namespace chromance
