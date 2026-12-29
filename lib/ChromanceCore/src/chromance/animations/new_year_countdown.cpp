#include "chromance/animations/new_year_countdown.h"

#include <algorithm>
#include <iterator>

#include "chromance/numerals.h"
#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kCountdown = static_cast<float>(NewYearCountdown::kCountdownSeconds);
constexpr float kShow = MidnightShow::kSeconds;
constexpr float kRehearsalStart = -70.0f;
constexpr float kNumerals = 10.0f;  ///< Seconds.

constexpr Color kGold = Color(1.0f, 0.62f, 0.12f);
constexpr Color kPaleGold = Color(1.0f, 0.85f, 0.5f);
constexpr Color kPink = Color(1.0f, 0.1f, 0.45f);
constexpr Color kNight = Color(0.02f, 0.05f, 0.2f);

// Ten needs room for two digits, so it has narrower ones.
constexpr int8_t kTenOne[] = {9, 16, 21, kPathEnd};
constexpr int8_t kTenZero[] = {8, 4, 7, 14, 19, 22, 20, 15, 8, kPathEnd};

/// How bright something is that shows from `age` 0 for `seconds`. It fades out while the next one fades in.
float showing(float age, float seconds) {
  constexpr float kFade = 0.14f;
  return glide(age / kFade) * glide((seconds + kFade - age) / kFade);
}

/// A soft thump at the start of every second, 0 to 1.
float beat(float time) {
  const float t = fract(time);
  return smooth(t / 0.08f) * (1.0f - smooth((t - 0.08f) / 0.8f));
}

/// Keep below what the wall has always used. Cube Stack and Union Jack take 9 to 10 A, and a reset at midnight would be a
/// pity.
void limitPower(Frame& frame) {
  constexpr float kMaxAmps = 8.8f;
  constexpr float kAmpsPerChannel = 0.02f;
  float light = 0.0f;
  for (int i = 0; i < kLedCount; i++) {
    const Color& c = frame[i];
    light += c.r * c.r + c.g * c.g + c.b * c.b;
  }
  const float amps = light * kAmpsPerChannel;
  if (amps <= kMaxAmps) return;
  const float keep = fastSqrt(kMaxAmps / amps);
  for (int i = 0; i < kLedCount; i++) frame[i] *= keep;
}

}  // namespace

void NewYearCountdown::start(Stage& stage) {
  champagne_.start(stage);
  show_.emplace(stage.layout);
  time_ = 1e9f;  // so that the first frame sets it
}

/// Keep time with the clock. Between its corrections, count frames: then the picture moves evenly, and a small correction
/// just before or after midnight can't make it happen twice.
void NewYearCountdown::followClock(const Stage& stage, float dt) {
  constexpr float kDay = static_cast<float>(kDaySeconds);
  constexpr float kBigError = 1.5f;
  constexpr float kCorrection = 0.05f;  // at most this much faster or slower

  const float secondsOfDay = stage.secondsOfDay;
  const float real = secondsOfDay > 0.5f * kDay ? secondsOfDay - kDay : secondsOfDay;
  const bool isNight = secondsOfDay >= 0.0f && real >= -kCountdown - kBigError && real < 2.0f * kShow;
  const bool begins = time_ > 1e8f;
  time_ += dt;
  if (stage.onDemand) {
    if (begins) time_ = -static_cast<float>(kOnDemandLeadSeconds);
    return;
  }
  if (isNight && (begins || !rehearsing_)) {
    rehearsing_ = false;
    const float error = real - time_;
    if (std::fabs(error) > kBigError) {
      time_ = real;
    } else {
      time_ += std::min(std::max(error, -kCorrection * dt), kCorrection * dt);
    }
  } else if (begins || (rehearsing_ && time_ > kShow)) {
    rehearsing_ = true;
    time_ = kRehearsalStart;
  }
}

/// Champagne up to a level that rises with time, under a night sky.
void NewYearCountdown::drawGlass(Stage& stage, Frame& frame, float dt) {
  const float full = clamp01((time_ + kCountdown) / (kCountdown - kNumerals));
  const float half = 0.5f * stage.layout.height;
  const float surface = lerp(half - 0.25f, -half - 0.35f, full);
  const float thump = time_ > -60.0f ? beat(time_) : 0.0f;
  // It drains away as the numerals begin, and leaves just enough to see the wall by.
  const float left = 1.0f - smooth((time_ + kNumerals + 0.5f) / 0.7f);

  champagne_.render(stage, frame, dt);
  const float wave = fract(time_ * 0.17f);
  const float glow = (time_ > -60.0f ? 0.78f + 0.22f * thump : 0.9f) * left;
  const Color sky = kNight * (1.0f + 1.2f * thump);
  for (int i = 0; i < kLedCount; i++) {
    const Point p = stage.layout.leds[i].position;
    const float below = p.y - surface - 0.07f * sinTurns(wave + p.x * 0.3f);
    Color liquid = frame[i] * glow;
    const float foam = 1.0f - std::fabs(below - 0.12f) * (1.0f / 0.24f);
    if (foam > 0.0f) liquid = mix(liquid, kPaleGold * glow, 0.8f * smooth(foam));
    frame[i] = mixLight(sky, liquid, smooth(below * (1.0f / 0.3f) + 0.5f));
  }
}

void NewYearCountdown::drawNumerals(const Layout& layout, Frame& frame) const {
  // Two may show at once, while one gives way to the next.
  for (int n = 1; n <= 10; n++) {
    const float age = time_ + static_cast<float>(n);
    const float level = showing(age, 1.0f) * (1.0f - 0.35f * smooth(age));
    if (level <= 0.0f) continue;
    const Color color = mix(n > 3 ? kGold : kPink, kPaleGold, 0.7f * (1.0f - smooth(age * 2.5f))) * level;
    if (n == 10) {
      drawPath(layout, frame, kTenOne, color);
      drawPath(layout, frame, kTenZero, color);
    } else {
      drawNumeral(layout, frame, n, color);
    }
  }
}

/// Specks of light that flare up all over and die away.
void NewYearCountdown::glitter(Stage& stage, Frame& frame, float dt, float perSecond) {
  const float dim = std::exp2(-dt / 0.16f);
  for (float& speck : glitter_) speck *= dim;
  for (float due = perSecond * dt; due > 0.0f; due -= 1.0f) {
    if (stage.random.between(0.0f, 1.0f) < due) {
      glitter_[stage.random.below(kLedCount)] = stage.random.between(0.5f, 1.0f);
    }
  }
  for (int i = 0; i < kLedCount; i++) {
    if (glitter_[i] > 0.02f) brighten(frame[i], kPaleGold * glitter_[i]);
  }
}

void NewYearCountdown::render(Stage& stage, Frame& frame, float dt) {
  followClock(stage, dt);

  if (time_ < 0.0f) {
    drawGlass(stage, frame, dt);
    if (time_ >= -kNumerals) drawNumerals(stage.layout, frame);
    return;
  }

  glitter(stage, frame, dt, show_->render(stage.layout, frame, time_, dt, stage.newYear));
  limitPower(frame);
}

}  // namespace chromance
