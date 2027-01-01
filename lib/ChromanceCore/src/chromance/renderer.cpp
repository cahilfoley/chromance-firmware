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

}  // namespace

bool Renderer::render(const Scene& scene, float dt) {
  dt = std::min(std::max(dt, 0.0f), kMaxStep);

  brightness_ = approach(brightness_, static_cast<float>(scene.brightness), kBrightnessPerSecond * dt);
  updateFade(scene, dt);

  if (music_.playing) music_.phase = fract(music_.phase + dt * music_.beatsPerSecond);

  // While switched off there is nothing to draw, and the animation resumes where it left off.
  if (fade_ > 0.0f) {
    Stage stage = this->stage();
    Animation& animation = *catalog_.current();
    float lit = 1.0f;
    if (music_.playing && animation.dance() == Dance::Surge) {
      // Three times as fast on the beat as just before the next. On average time passes at its usual speed for a song with
      // 120 beats a minute, and the faster the song, the faster it goes.
      const float pulse = music_.pulse();
      dt *= music_.beatsPerSecond * 0.5f * (0.6f + 1.2f * pulse);
      lit = 0.78f + 0.22f * pulse;
    }
    surge_ = approach(surge_, lit, 0.02f);
    animation.render(stage, frame_, std::min(dt, kMaxStep));
  }

  return writePixels();
}

Stage Renderer::stage() {
  return {layout_,   random_, secondsOfDay_, visit_, newYear_, &drawing_, current_.onDemand, current_.party,
          music_};
}

void Renderer::draw(const DrawCommand& command) {
  switch (command.type) {
    case DrawCommand::Type::Paint:
      return drawing_.paint(layout_, command.stroke);
    case DrawCommand::Type::Clear:
      return drawing_.clear();
    case DrawCommand::Type::SetFading:
      return drawing_.setFading(command.fading);
    case DrawCommand::Type::Finish:
      return;  // for Show
  }
}

void Renderer::updateFade(const Scene& scene, float dt) {
  const bool wantsChange = !started_ || !sameAnimation(scene, current_);
  const float target = scene.enabled && !wantsChange ? 1.0f : 0.0f;
  fade_ = approach(fade_, target, dt / kFadeSeconds);

  if (wantsChange && fade_ <= 0.0f) {
    current_ = scene;
    started_ = true;
    frame_.clear();
    visit_ = (visit_ + 1) & 0x7FFF;
    Stage stage = this->stage();
    catalog_.load(current_.animation).start(stage);
  }
}

bool Renderer::writePixels() {
  const float fullLight = 65535.0f * brightness_ / 255.0f;
  const float shown = fade_ * surge_;
  const auto toLight = [shown, fullLight](float channel) {
    const float level = clamp01(channel * shown);
    return static_cast<uint16_t>(level * level * fullLight + 0.5f);
  };

  bool changed = false;
  for (int i = 0; i < kLedCount; i++) {
    const Color& c = frame_[i];
    const Light pixel = {toLight(c.r), toLight(c.g), toLight(c.b)};
    changed |= pixel != pixels_[i];
    pixels_[i] = pixel;
  }
  return changed;
}

}  // namespace chromance
