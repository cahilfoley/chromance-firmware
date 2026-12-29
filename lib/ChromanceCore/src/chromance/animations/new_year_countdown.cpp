#include "chromance/animations/new_year_countdown.h"

#include <algorithm>
#include <iterator>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kCountdown = static_cast<float>(NewYearCountdown::kCountdownSeconds);
constexpr float kShow = static_cast<float>(NewYearCountdown::kShowSeconds);
constexpr float kRehearsalStart = -70.0f;
constexpr float kNumerals = 10.0f;  ///< Seconds.

// The show, in seconds after midnight.
constexpr float kYearStart = 3.0f;
constexpr float kDigitSeconds = 1.4f;
constexpr float kFireworksStart = kYearStart + 4.0f * kDigitSeconds;
constexpr float kFinaleStart = 150.0f;
constexpr float kFinaleEnd = 172.0f;
constexpr float kRingSeconds = 1.6f;

constexpr Color kGold = Color(1.0f, 0.62f, 0.12f);
constexpr Color kPaleGold = Color(1.0f, 0.85f, 0.5f);
constexpr Color kPink = Color(1.0f, 0.1f, 0.45f);
constexpr Color kNight = Color(0.02f, 0.05f, 0.2f);

/// Numerals as paths from node to node. See layout.h for where the nodes are. An 8 is the two hexagons above and below
/// the hub, and the others are parts of it. Those with a long straight side bulge outwards, where the strips are.
constexpr int8_t kEnd = -1;
constexpr int kLongestPath = 14;
constexpr int8_t kDigits[10][kLongestPath] = {
    {1, 5, 12, 16, 18, 23, 24, 22, 17, 14, 11, 4, 1, kEnd},  // 0
    {8, 15, 20, kEnd},
    {5, 1, 4, 11, 15, 18, 23, 24, 22, kEnd},
    {5, 1, 4, 11, 15, 17, 22, 24, 23, kEnd},
    {5, 12, 15, 11, 4, 11, 14, 17, 22, kEnd},
    {4, 1, 5, 12, 15, 17, 22, 24, 23, kEnd},
    {4, 1, 5, 12, 16, 18, 23, 24, 22, 17, 15, 18, kEnd},
    {5, 1, 4, 11, 15, 20, kEnd},
    {15, 12, 5, 1, 4, 11, 15, 18, 23, 24, 22, 17, 15, kEnd},
    {15, 12, 5, 1, 4, 11, 15, 11, 14, 17, 22, 24, 23, kEnd},
};
// Ten needs room for two digits, so it has narrower ones.
constexpr int8_t kTenOne[] = {9, 16, 21, kEnd};
constexpr int8_t kTenZero[] = {8, 4, 7, 14, 19, 22, 20, 15, 8, kEnd};

void brighten(Color& pixel, const Color& c) {
  pixel = {std::max(pixel.r, c.r), std::max(pixel.g, c.g), std::max(pixel.b, c.b)};
}

void drawPath(const Layout& layout, Frame& frame, const int8_t* path, const Color& color) {
  for (; path[1] != kEnd; path++) {
    const Strip& strip = layout.strips[stripBetween(layout, path[0], path[1])];
    for (int i = 0; i < kLedsPerStrip; i++) brighten(frame[strip.ledFromTop(i)], color);
  }
}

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

}  // namespace

void NewYearCountdown::start(Stage& stage) {
  champagne_.start(stage);
  time_ = 1e9f;  // so that the first frame sets it
}

/// Keep time with the clock. Between its corrections, count frames: then the picture moves evenly, and a small correction
/// just before or after midnight can't make it happen twice.
void NewYearCountdown::followClock(float secondsOfDay, float dt) {
  constexpr float kDay = static_cast<float>(kDaySeconds);
  constexpr float kBigError = 1.5f;
  constexpr float kCorrection = 0.05f;  // at most this much faster or slower

  const float real = secondsOfDay > 0.5f * kDay ? secondsOfDay - kDay : secondsOfDay;
  const bool isNight = secondsOfDay >= 0.0f && real >= -kCountdown - kBigError && real < 2.0f * kShow;
  const bool begins = time_ > 1e8f;
  time_ += dt;
  if (isNight && (begins || !rehearsing_)) {
    rehearsing_ = false;
    const float error = real - time_;
    if (std::fabs(error) > kBigError) {
      time_ = real;
      fireworks_.reset();
    } else {
      time_ += std::min(std::max(error, -kCorrection * dt), kCorrection * dt);
    }
  } else if (begins || (rehearsing_ && time_ > kShow)) {
    rehearsing_ = true;
    fireworks_.reset();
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
      drawPath(layout, frame, kDigits[n], color);
    }
  }
}

void NewYearCountdown::drawYear(const Layout& layout, Frame& frame, int year) const {
  int place = 1000;
  for (int i = 0; i < 4; i++, place /= 10) {
    const float age = time_ - kYearStart - static_cast<float>(i) * kDigitSeconds;
    const float level = showing(age, kDigitSeconds);
    if (level > 0.0f) drawPath(layout, frame, kDigits[year / place % 10], palette::kNewYear[i] * level);
  }
}

/// A ring of light that races out from a node and slows down as it fades.
void NewYearCountdown::drawRing(const Layout& layout, Frame& frame, int centre, float age, const Color& color) const {
  if (age <= 0.0f || age >= kRingSeconds) return;
  constexpr float kReach = 4.2f;
  constexpr float kWidth = 1.2f;
  constexpr float kStrength = 0.9f;  // brighter or wider would use more power than anything else the wall shows
  const float left = 1.0f - age * (1.0f / kRingSeconds);
  const float front = kReach * (1.0f - left * left);
  const float power = glide(left * 1.6f);
  const Point middle = layout.nodes[centre].position;
  for (int i = 0; i < kLedCount; i++) {
    const float x = layout.leds[i].position.x - middle.x;
    const float y = layout.leds[i].position.y - middle.y;
    const float inside = front - fastSqrt(x * x + y * y);
    if (inside <= 0.0f || inside >= kWidth) continue;
    const float shape = glide(inside * (1.0f / 0.35f)) * glide((kWidth - inside) * (1.0f / (kWidth - 0.35f)));
    brighten(frame[i], color * (kStrength * shape * power));
  }
}

/// Rings from all over the wall, faster than they fade.
void NewYearCountdown::drawFinale(const Layout& layout, Frame& frame) const {
  constexpr float kEvery = 0.8f;
  constexpr int8_t kCentres[] = {15, 4, 16, 5, 14, 15, 18, 7, 9, 17};
  constexpr int kColors = static_cast<int>(std::size(palette::kNewYear));
  const float since = time_ - kFinaleStart;
  const int latest = static_cast<int>(std::min(since, kFinaleEnd - kFinaleStart - kRingSeconds) / kEvery);
  for (int n = std::max(0, latest - 2); n <= latest; n++) {
    const int centre = kCentres[n % static_cast<int>(std::size(kCentres))];
    drawRing(layout, frame, centre, since - static_cast<float>(n) * kEvery, palette::kNewYear[n % kColors]);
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
  followClock(stage.secondsOfDay, dt);

  if (time_ < 0.0f) {
    drawGlass(stage, frame, dt);
    if (time_ >= -kNumerals) drawNumerals(stage.layout, frame);
    return;
  }

  const bool fireworks = (time_ >= kFireworksStart && time_ < kFinaleStart) || time_ >= kShow;
  if (fireworks) {
    if (!fireworks_) fireworks_.emplace(kNewYearFireworks).start(stage);
    fireworks_->render(stage, frame, dt);
    return;
  }

  frame.fade(dt, 0.12f);
  if (time_ < kFireworksStart) {
    constexpr Color kFirst[] = {kPaleGold, kPink, Color(0.0f, 0.75f, 1.0f), kGold};
    for (int n = 0; n < static_cast<int>(std::size(kFirst)); n++) {
      drawRing(stage.layout, frame, kHubNode, time_ - 0.45f * static_cast<float>(n), kFirst[n]);
    }
    drawYear(stage.layout, frame, stage.newYear);
    glitter(stage, frame, dt, 260.0f * smooth((kYearStart - time_) * 0.5f));
    return;
  }
  drawFinale(stage.layout, frame);
  // Gold glitter, thinning out until the wall goes back to what was on.
  glitter(stage, frame, dt, 260.0f * smooth((time_ - kFinaleStart) * 0.2f) * smooth((kShow + 1.5f - time_) * 0.25f));
}

}  // namespace chromance
