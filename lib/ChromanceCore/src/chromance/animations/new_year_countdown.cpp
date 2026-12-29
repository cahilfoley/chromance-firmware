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
constexpr float kOpeningSeconds = kYearStart + 4.0f * kDigitSeconds;
constexpr float kFinaleStart = 150.0f;
constexpr float kLastBurst = 171.5f;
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

/// Pass in front of what is there. Adding many colours up instead would wash them all out to white. Only for a frame that
/// starts out black, or it would build up from one frame to the next.
void cover(Color& pixel, const Color& c, float amount) { pixel = mix(pixel, c, amount); }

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

/// glide(), to within 0.02, without the square root. The finale draws so much that it matters.
inline float quickGlide(float t) { return t >= 1.0f ? 1.0f : t * (1.75f - 0.75f * t); }

/// The brightness across something with two soft edges.
inline float softBand(float rise, float fall) {
  return rise <= 0.0f || fall <= 0.0f ? 0.0f : quickGlide(rise) * quickGlide(fall);
}

enum class Blend { Brighten, Cover };

/// A ring of light that races out from a node and slows down as it fades.
void drawRing(const Layout& layout, Frame& frame, int centre, float age, const Color& color, float level = 1.0f,
              Blend blend = Blend::Cover) {
  if (age <= 0.0f || age >= kRingSeconds || level <= 0.0f) return;
  constexpr float kReach = 4.2f;
  constexpr float kWidth = 1.2f;
  constexpr float kStrength = 0.9f;
  const float left = 1.0f - age * (1.0f / kRingSeconds);
  const float front = kReach * (1.0f - left * left);
  const float back = std::max(front - kWidth, 0.0f);
  const Color light = color * kStrength;
  const float power = level * glide(left * 1.6f);
  const Point middle = layout.nodes[centre].position;
  for (int i = 0; i < kLedCount; i++) {
    const float x = layout.leds[i].position.x - middle.x;
    const float y = layout.leds[i].position.y - middle.y;
    const float squared = x * x + y * y;
    if (squared >= front * front || squared <= back * back) continue;  // most of them, so they skip the square root
    const float inside = front - fastSqrt(squared);
    const float shape = power * softBand(inside * (1.0f / 0.35f), (kWidth - inside) * (1.0f / (kWidth - 0.35f)));
    if (blend == Blend::Cover) {
      cover(frame[i], light, shape);
    } else {
      brighten(frame[i], light * shape);
    }
  }
}

const Color& partyColor(int n) { return palette::kNewYear[n % static_cast<int>(std::size(palette::kNewYear))]; }

/// Rings that start `every` so many seconds in two places at once, mirror images of each other. The hub joins in.
/// None start after `last`.
void drawVolleys(const Layout& layout, Frame& frame, float age, float every, float level, float last = 1000.0f) {
  constexpr int8_t kPairs[][2] = {{9, 7}, {16, 14}, {15, 15}, {5, 4}, {21, 19}, {12, 11}, {15, 15}, {6, 3}};
  if (level <= 0.0f || age < 0.0f) return;
  const int latest = static_cast<int>(std::min(age, last) / every);
  for (int n = std::max(0, static_cast<int>((age - kRingSeconds) / every)); n <= latest; n++) {
    const int8_t* pair = kPairs[n % static_cast<int>(std::size(kPairs))];
    const float since = age - static_cast<float>(n) * every;
    drawRing(layout, frame, pair[0], since, partyColor(n), level);
    if (pair[1] != pair[0]) drawRing(layout, frame, pair[1], since, partyColor(n + 1), level);
  }
}

/// Curved arms that turn about the hub. A fraction in `firstColor` blends into the next one. `turn` is how far they have turned, in turns.
void drawPinwheel(const Layout& layout, Frame& frame, float turn, float curl, float firstColor, float level) {
  if (level <= 0.0f) return;
  constexpr float kArms = 6.0f;
  const float turned = fract(turn) * kArms;
  Color colors[3];
  const int whole = static_cast<int>(firstColor);
  const float change = smooth(firstColor - static_cast<float>(whole));
  for (int i = 0; i < 3; i++) colors[i] = mix(partyColor(whole + i), partyColor(whole + i + 1), change) * level;
  for (int i = 0; i < kLedCount; i++) {
    const Led& led = layout.leds[i];
    const float phase = led.bearing * kArms + led.radius * curl - turned + 4.0f * kArms;
    const int arm = static_cast<int>(phase);
    const float across = phase - static_cast<float>(arm);
    // A bright leading edge and a tail.
    const float shape = curl > 0.0f ? softBand((1.0f - across) * 5.0f, across * 1.4f - 0.3f)
                                    : softBand(across * 5.0f, (1.0f - across) * 1.4f - 0.3f);
    if (shape > 0.0f) brighten(frame[i], colors[arm % 3] * shape);
  }
}

/// Bands in the shape of an arrowhead that climb the wall.
void drawWaves(const Layout& layout, Frame& frame, float age, float level) {
  if (level <= 0.0f) return;
  constexpr float kBandsPerSecond = 1.1f;
  constexpr float kPerStrip = 0.6f;
  constexpr float kColors = static_cast<float>(std::size(palette::kNewYear));
  const float climbed = fract(age * (kBandsPerSecond / kColors)) * kColors;
  for (int i = 0; i < kLedCount; i++) {
    const Point p = layout.leds[i].position;
    const float phase = (p.y - 0.55f * std::fabs(p.x)) * kPerStrip + climbed + 2.0f * kColors;
    const int band = static_cast<int>(phase);
    const float across = phase - static_cast<float>(band);
    const float shape = softBand(across * 4.0f, (0.8f - across) * 2.0f);
    if (shape > 0.0f) brighten(frame[i], partyColor(band) * (shape * level));
  }
}

void drawYear(const Layout& layout, Frame& frame, int year, float age) {
  int place = 1000;
  for (int i = 0; i < 4; i++, place /= 10) {
    const float level = showing(age - static_cast<float>(i) * kDigitSeconds, kDigitSeconds);
    if (level > 0.0f) drawPath(layout, frame, kDigits[year / place % 10], palette::kNewYear[i] * level);
  }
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
  for (size_t i = 0; i < cubes_.size(); i++) cubes_[i] = cubeAt(stage.layout, stage.layout.cubeCorners[i]);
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
      drawPath(layout, frame, kDigits[n], color);
    }
  }
}

void NewYearCountdown::drawOpening(Stage& stage, Frame& frame, float time) const {
  constexpr Color kFirst[] = {kPaleGold, kPink, Color(0.0f, 0.75f, 1.0f), kGold};
  for (int n = 0; n < static_cast<int>(std::size(kFirst)); n++) {
    drawRing(stage.layout, frame, kHubNode, time - 0.45f * static_cast<float>(n), kFirst[n], 1.0f, Blend::Brighten);
  }
  drawYear(stage.layout, frame, stage.newYear, time - kYearStart);
}

/// Two cubes light up on every beat and fade.
void NewYearCountdown::drawCubes(const Layout& layout, Frame& frame, float age, float every, float level) const {
  constexpr float kPopSeconds = 1.3f;
  constexpr int kCount = 8;
  if (level <= 0.0f || age < 0.0f) return;
  const int latest = static_cast<int>(age / every);
  for (int n = std::max(0, latest - static_cast<int>(kPopSeconds / every)); n <= latest; n++) {
    const float since = age - static_cast<float>(n) * every;
    const float left = 1.0f - since * (1.0f / kPopSeconds);
    if (left <= 0.0f) continue;
    const float shine = glide(since / 0.1f) * left * level;
    for (int twin = 0; twin < 2; twin++) {
      const CubeShape& cube = cubes_[(n * 3 + twin * 4 + n / kCount) % kCount];
      const Color color = mix(partyColor(n + 2 * twin), palette::kWhite, 0.35f * clamp01(1.0f - since * 4.0f));
      const auto fill = [&](const CubeShape::Edge& edge, float share) {
        const Strip& strip = layout.strips[edge.strip];
        for (int i = 0; i < kLedsPerStrip; i++) cover(frame[strip.ledFromTop(i)], color * share, shine);
      };
      for (const CubeShape::Edge& edge : cube.outline) fill(edge, 1.0f);
      for (const CubeShape::Edge& edge : cube.inner) fill(edge, 0.6f);
    }
  }
}

/// From the first sight of the year until the finale.
void NewYearCountdown::drawSetPieces(const Layout& layout, Frame& frame, float time) const {
  // Each piece fades out while the next fades in.
  constexpr float kOverlap = 0.7f;
  const auto during = [time](float from, float to) {
    return glide((time - from) * (1.0f / kOverlap)) * glide((to + kOverlap - time) * (1.0f / kOverlap));
  };
  const auto since = [time](float from) { return time - from; };

  drawVolleys(layout, frame, since(kOpeningSeconds), 0.75f, during(kOpeningSeconds, 27.0f));

  drawPinwheel(layout, frame, since(27.0f) * 0.16f, 1.6f, 0.0f, during(27.0f, 46.0f));
  drawVolleys(layout, frame, since(36.0f), 1.6f, 0.9f * during(36.0f, 46.0f));

  drawCubes(layout, frame, since(46.0f), 0.42f, during(46.0f, 65.0f));

  // 65 to 74: the opening again

  drawWaves(layout, frame, since(73.6f), during(73.6f, 92.0f));

  drawPinwheel(layout, frame, 1000.0f - since(92.0f) * 0.22f, -1.6f, 2.0f, during(92.0f, 111.0f));
  drawVolleys(layout, frame, since(101.0f), 1.2f, 0.9f * during(101.0f, 111.0f));

  drawCubes(layout, frame, since(111.0f), 0.42f, during(111.0f, 131.0f));
  drawVolleys(layout, frame, since(118.0f), 1.26f, 0.9f * during(118.0f, 131.0f));

  drawWaves(layout, frame, since(131.0f), 0.9f * during(131.0f, kFinaleStart - 0.5f));
  drawVolleys(layout, frame, since(138.0f), 0.8f, during(138.0f, kFinaleStart - 0.5f));
}

/// Everything at once, faster and faster. Then the wall holds its breath for one last burst.
void NewYearCountdown::drawFinale(const Layout& layout, Frame& frame, float time) const {
  const float age = time - kFinaleStart;
  const float level = glide(age * 2.0f) * glide((kLastBurst - 0.6f - time) * 3.0f);
  // The wheel spins up from a sixth of a turn a second to two thirds.
  drawPinwheel(layout, frame, age * (0.16f + 0.0125f * age), 1.6f, age * 0.4f, 0.8f * level);
  constexpr float kFaster = 9.5f;
  drawVolleys(layout, frame, age, 0.6f, level, kFaster);
  drawCubes(layout, frame, age - kFaster, 0.42f, level);
  drawVolleys(layout, frame, age - kFaster, 0.42f, level);

  for (int n = 0; n < 5; n++) {
    const float since = time - kLastBurst - 0.35f * static_cast<float>(n);
    drawRing(layout, frame, kHubNode, since, n % 2 == 0 ? kPaleGold : partyColor(n));
    if (n % 2 == 0) continue;
    drawRing(layout, frame, 9, since, partyColor(n + 1));
    drawRing(layout, frame, 7, since, partyColor(n + 1));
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

  // Someone who chose this by hand on the night may still be watching when it is over. Then the set pieces come round again.
  constexpr float kEncore = kFinaleStart - kOpeningSeconds;
  const float time = time_ < kShow ? time_ : kOpeningSeconds + fract((time_ - kShow) * (1.0f / kEncore)) * kEncore;
  constexpr float kReprise = 65.0f;

  // The opening leaves trails. The rest is painted afresh every time.
  const bool trails = time < kOpeningSeconds || (time > kReprise + 0.7f && time < kReprise + kOpeningSeconds);
  if (trails) {
    frame.fade(dt, 0.12f);
  } else {
    frame.clear();
  }
  float specks = 260.0f * smooth((kYearStart - time) * 0.5f);
  if (time < kOpeningSeconds + 0.5f) drawOpening(stage, frame, time);
  if (time >= kReprise && time < kReprise + kOpeningSeconds + 0.5f) drawOpening(stage, frame, time - kReprise);
  if (time >= kOpeningSeconds && time < kFinaleStart + 0.5f) {
    drawSetPieces(stage.layout, frame, time);
    // Not while the year shows.
    if (time < kReprise + kYearStart || time > kReprise + kOpeningSeconds) specks = 160.0f;
  }
  if (time >= kFinaleStart) {
    drawFinale(stage.layout, frame, time);
    // It snows gold, thicker and thicker, and thins out until the wall goes back to what was on.
    const float thick = time < kLastBurst ? 1.0f - smooth((time - kLastBurst + 0.6f) * 3.0f) : 1.6f;
    specks = lerp(200.0f, 700.0f, smooth((time - kFinaleStart) * 0.05f)) * thick * smooth((kShow + 1.0f - time) * 0.16f);
  }
  glitter(stage, frame, dt, specks);
  limitPower(frame);
}

}  // namespace chromance
