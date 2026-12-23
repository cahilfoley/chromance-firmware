#include "chromance/renderer.h"

#include <algorithm>

namespace chromance {
namespace {

constexpr float kFadeSeconds = 0.5f;
constexpr float kBrightnessPerSecond = 400.0f;
/// After a stall (a slow flash write, a hidden browser tab) carry on from where we were instead of jumping ahead.
constexpr float kMaxStep = 0.1f;

float approach(float value, float target, float maxChange) {
  return value < target ? std::min(value + maxChange, target) : std::max(value - maxChange, target);
}

uint8_t toByte(float v) { return static_cast<uint8_t>(clamp01(v) * 255.0f + 0.5f); }

}  // namespace

bool Renderer::render(const Scene& scene, float dt) {
  dt = std::min(std::max(dt, 0.0f), kMaxStep);

  const uint8_t previousBrightness = brightness();
  brightness_ = approach(brightness_, static_cast<float>(scene.brightness), kBrightnessPerSecond * dt);
  updateFade(scene, dt);

  // While switched off there is nothing to draw, and the animation resumes where it left off.
  if (fade_ > 0.0f) {
    Stage stage{layout_, random_, secondsOfDay_};
    catalog_.get(current_.animation).render(stage, frame_, dt);
  }

  const bool pixelsChanged = writePixels();
  return pixelsChanged || brightness() != previousBrightness;
}

void Renderer::updateFade(const Scene& scene, float dt) {
  const bool wantsChange = !started_ || !sameAnimation(scene, current_);
  const float target = scene.enabled && !wantsChange ? 1.0f : 0.0f;
  fade_ = approach(fade_, target, dt / kFadeSeconds);

  if (wantsChange && fade_ <= 0.0f) {
    current_ = scene;
    started_ = true;
    frame_.clear();
    Stage stage{layout_, random_, secondsOfDay_};
    catalog_.get(current_.animation).start(stage);
  }
}

bool Renderer::writePixels() {
  bool changed = false;
  for (int i = 0; i < kLedCount; i++) {
    const Color& c = frame_[i];
    const Rgb8 pixel = {toByte(c.r * fade_), toByte(c.g * fade_), toByte(c.b * fade_)};
    changed |= pixel != pixels_[i];
    pixels_[i] = pixel;
  }
  return changed;
}

}  // namespace chromance
