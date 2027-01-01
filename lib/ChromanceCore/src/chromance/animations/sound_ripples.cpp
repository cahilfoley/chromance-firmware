#include "chromance/animations/sound_ripples.h"

#include <algorithm>
#include <cmath>

namespace chromance {

/// A bass drum on every beat, a clap on every other one, hi-hats in between and a tune on top.
Music SoundRipples::pretend(float dt) {
  Music music;
  clock_.advance(music, dt, 1.9f);
  if (clock_.struck()) beats_ = (beats_ + 1) % 64;
  const float t = clock_.phase();
  const auto hit = [](float since, float fall) { return since < 0.0f ? 0.0f : fastExp2(-since * fall); };
  const float kick = hit(t, 6.0f);
  const float clap = beats_ % 2 == 1 ? hit(t, 8.0f) : 0.0f;
  const float hat = hit(t - 0.5f, 9.0f);
  const float note = 0.4f + 0.4f * fract(static_cast<float>(beats_ * beats_) * 0.618034f);
  music.bands = {kick, kick, 0.6f * kick, note * (1.0f - 0.6f * t), note * (1.0f - 0.4f * t), clap, std::max(clap, hat), hat};
  music.loudness = std::max(kick, 0.5f);
  return music;
}

void SoundRipples::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kSpeed = 2.6f;  // strips per second
  constexpr float kTurnSeconds = 40.0f;
  const Music music = stage.music.playing ? stage.music : pretend(dt);

  turn_ = fract(turn_ + dt / kTurnSeconds);
  untilNext_ -= dt * kPerSecond;
  while (untilNext_ <= 0.0f) {
    untilNext_ += 1.0f;
    const Color last = history_[newest_];
    newest_ = (newest_ + 1) % kHistory;
    // Makes the loud stand out from what is merely there.
    const auto strength = [&music](int a, int b) {
      const float v = 0.5f * (music.bands[a] + music.bands[b]);
      return v * (0.2f + 0.8f * v);
    };
    const float bass = strength(1, 2);
    const float middle = strength(3, 4);
    const float treble = strength(5, 6);
    Color mixed = Color(1.0f, 0.0f, 0.25f) * bass + Color(0.45f, 0.75f, 0.0f) * (0.75f * middle) +
                        Color(0.0f, 0.35f, 1.0f) * (0.95f * treble);
    // When everything plays at once the colours would add up to white. Take most of that out, and keep the strength.
    const float strongest = std::max(mixed.r, std::max(mixed.g, mixed.b));
    const float white = 0.85f * std::min(mixed.r, std::min(mixed.g, mixed.b));
    if (strongest > 0.0f) {
      const float scale = strongest / (strongest - white);
      mixed = {(mixed.r - white) * scale, (mixed.g - white) * scale, (mixed.b - white) * scale};
    }
    // Rises over a few steps, so that the front glides over the LEDs.
    const auto rise = [](float from, float to) { return clamp01(to > from ? lerp(from, to, 0.5f) : to); };
    history_[newest_] = {rise(last.r, mixed.r), rise(last.g, mixed.g), rise(last.b, mixed.b)};
  }

  const float age = 1.0f - untilNext_;  // of the newest, in steps
  for (int i = 0; i < kLedCount; i++) {
    const Led& led = stage.layout.leds[i];
    // A slowly turning flower instead of plain circles.
    const float reach = led.radius * (1.0f + 0.13f * sinTurns(led.bearing * 3.0f + turn_));
    const float ago = std::max(reach * (kPerSecond / kSpeed) - 1.0f + age, 0.0f);
    const int whole = std::min(static_cast<int>(ago), kHistory - 2);
    const auto at = [this](int steps) { return history_[(newest_ - steps + kHistory) % kHistory]; };
    frame[i] = mixLight(at(whole), at(whole + 1), ago - static_cast<float>(whole)) * (1.0f - 0.1f * led.radius);
  }
  glitter_.render(stage.random, frame, dt, 70.0f * music.bands[6] * music.bands[6]);
}

}  // namespace chromance
