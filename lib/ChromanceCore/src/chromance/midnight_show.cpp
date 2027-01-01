#include "chromance/midnight_show.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "chromance/math.h"
#include "chromance/numerals.h"
#include "chromance/strip_graph.h"
#include "chromance/theme.h"

namespace chromance {
namespace {

// Times are in seconds after midnight, except inside the pieces, which count beats.
constexpr float kYearStart = 3.0f;
constexpr float kDigitSeconds = 1.4f;
constexpr float kPiecesStart = kYearStart + 4.0f * kDigitSeconds;
constexpr int kPieceCount = 17;
constexpr float kPieceBeats = 16.0f;
constexpr float kFinaleStart = 150.0f;
constexpr float kBeat = (kFinaleStart - kPiecesStart) / (kPieceBeats * static_cast<float>(kPieceCount));  // 0.52 s
static_assert(kBeat > MidnightShow::kBeatSeconds - 0.01f && kBeat < MidnightShow::kBeatSeconds + 0.01f);
constexpr float kChange = 0.8f;  // beats for one piece to give way to the next
constexpr float kLastBurst = 171.5f;
constexpr float kRingSeconds = 1.6f;

constexpr Color kPaleGold = Color(1.0f, 0.85f, 0.5f);
constexpr Color kGold = Color(1.0f, 0.62f, 0.12f);
constexpr Color kPink = Color(1.0f, 0.1f, 0.45f);
constexpr Color kSkyBlue = Color(0.0f, 0.75f, 1.0f);
constexpr Color kViolet = Color(0.55f, 0.0f, 1.0f);

/// What a piece has to work with.
struct Scene {
  const Layout& layout;
  Frame& frame;
  const std::array<CubeShape, 8>& cubes;
  int year;
  float beats;  ///< Since the piece began.
  float level;  ///< 0 to 1, for fading in and out.
  const Music* music = nullptr;
};
using Piece = void (*)(const Scene&);

const Color& partyColor(int n) { return palette::kNewYear[n % static_cast<int>(std::size(palette::kNewYear))]; }

/// Pass in front of what is there. Adding many colours up instead would wash them all out to white. Only for a frame that
/// starts out black, or it would build up from one frame to the next.
void cover(Color& pixel, const Color& c, float amount) { pixel = mix(pixel, c, amount); }

/// How bright something is that shows from `age` 0 for `seconds`. It fades out while the next one fades in.
float showing(float age, float seconds) {
  constexpr float kFade = 0.14f;
  return glide(age / kFade) * glide((seconds + kFade - age) / kFade);
}

/// Strong on the beat, then easing off until the next one.
float hit(float beats) {
  const float t = fract(beats);
  return smooth(t * 8.0f) * (1.0f - 0.75f * smooth((t - 0.12f) * 1.1f)) + 0.25f * (1.0f - smooth(t * 8.0f));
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

/// Rings that start `every` so many seconds in two places at once, mirror images of each other. The hub joins in.
/// None start after `last`.
void drawVolleys(const Layout& layout, Frame& frame, float age, float every, float level, float last = 1000.0f) {
  static constexpr int8_t kPairs[][2] = {{9, 7}, {16, 14}, {15, 15}, {5, 4}, {21, 19}, {12, 11}, {15, 15}, {6, 3}};
  if (level <= 0.0f || age < 0.0f) return;
  const int latest = static_cast<int>(std::min(age, last) / every);
  for (int n = std::max(0, static_cast<int>((age - kRingSeconds) / every)); n <= latest; n++) {
    const int8_t* pair = kPairs[n % static_cast<int>(std::size(kPairs))];
    const float since = age - static_cast<float>(n) * every;
    drawRing(layout, frame, pair[0], since, partyColor(n), level);
    if (pair[1] != pair[0]) drawRing(layout, frame, pair[1], since, partyColor(n + 1), level);
  }
}

/// Curved arms that turn about the hub. `turn` is how far, in turns. A fraction in `firstColor` blends into the next one.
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

// ---------------------------------------------------------------- the pieces

void volleys(const Scene& s) { drawVolleys(s.layout, s.frame, s.beats * kBeat, 1.5f * kBeat, s.level); }

/// Comets that chase each other along a closed path.
void drawChase(const Scene& s, const int8_t* path, int comets, float laps, int firstColor) {
  int edges = 0;
  while (path[edges + 1] != kPathEnd) edges++;
  const float perEdge = static_cast<float>(comets) / static_cast<float>(edges);
  const float run = fract(laps) * static_cast<float>(comets) - 2.0f * static_cast<float>(comets);
  for (int e = 0; e < edges; e++) {
    const Strip& strip = s.layout.strips[stripBetween(s.layout, path[e], path[e + 1])];
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float along = static_cast<float>(e) + ledAlong(i);
      const float phase = along * perEdge - run;
      const int comet = static_cast<int>(phase);
      const float t = phase - static_cast<float>(comet);  // 1 at the head
      const float shape = softBand((1.0f - t) * 6.0f, t * 1.5f - 0.5f);
      if (shape <= 0.0f) continue;
      brighten(s.frame[ledFrom(strip, path[e], i)], partyColor(firstColor + comet % comets) * (shape * s.level));
    }
  }
}

void chase(const Scene& s) {
  static constexpr int8_t kOutside[] = {0, 3, 10, 14, 19, 22, 24, 23, 21, 16, 13, 6, 2, 5, 1, 4, 0, kPathEnd};
  static constexpr int8_t kInside[] = {8, 5, 12, 16, 18, 23, 20, 22, 17, 14, 11, 4, 8, kPathEnd};
  drawChase(s, kOutside, 4, s.beats * 0.125f, 0);
  drawChase(s, kInside, 3, s.beats * 0.125f, 3);
  // The spokes keep the beat.
  const Color color = partyColor(static_cast<int>(s.beats)) * (hit(s.beats) * s.level);
  for (const int8_t spoke : s.layout.nodes[kHubNode].strips) {
    if (spoke == Node::kNoStrip) continue;
    for (int i = 0; i < kLedsPerStrip; i++) {
      brighten(s.frame[ledFrom(s.layout.strips[spoke], kHubNode, i)], color * (1.0f - 0.06f * static_cast<float>(i)));
    }
  }
}

/// Two cubes light up on every beat and fade.
void popCubes(const Scene& s) {
  constexpr float kPopBeats = 2.5f;
  constexpr int kCount = 8;
  if (s.beats < 0.0f) return;
  const int latest = static_cast<int>(s.beats);
  for (int n = std::max(0, latest - 2); n <= latest; n++) {
    const float since = s.beats - static_cast<float>(n);
    const float left = 1.0f - since * (1.0f / kPopBeats);
    if (left <= 0.0f) continue;
    const float shine = glide(since * 5.0f) * left * s.level;
    for (int twin = 0; twin < 2; twin++) {
      const CubeShape& cube = s.cubes[(n * 3 + twin * 4 + n / kCount) % kCount];
      const Color color = mix(partyColor(n + 2 * twin), palette::kWhite, 0.35f * clamp01(1.0f - since * 2.0f));
      const auto fill = [&](const CubeShape::Edge& edge, float share) {
        const Strip& strip = s.layout.strips[edge.strip];
        for (int i = 0; i < kLedsPerStrip; i++) cover(s.frame[strip.ledFromTop(i)], color * share, shine);
      };
      for (const CubeShape::Edge& edge : cube.outline) fill(edge, 1.0f);
      for (const CubeShape::Edge& edge : cube.inner) fill(edge, 0.6f);
    }
  }
}

/// Broad bands sweep across, each from another side. A new one sets off every beat and a half.
void sweeps(const Scene& s) {
  constexpr float kEvery = 1.5f;
  constexpr float kCrossing = 2.6f;  // beats
  constexpr float kWidth = 1.9f;
  constexpr float kFar = 3.05f;  // just beyond the corners
  const int latest = static_cast<int>(s.beats / kEvery);
  for (int n = std::max(0, latest - 1); n <= latest; n++) {
    const float t = (s.beats - static_cast<float>(n) * kEvery) * (1.0f / kCrossing);
    if (t >= 1.0f) continue;
    const float bearing = static_cast<float>(n * 5 % 12) * (1.0f / 12.0f);
    const float dx = sinTurns(bearing);
    const float dy = sinTurns(bearing + 0.25f);
    const float front = lerp(-kFar, kFar + kWidth, t);
    for (int i = 0; i < kLedCount; i++) {
      const Point p = s.layout.leds[i].position;
      const float inside = front - (p.x * dx + p.y * dy);
      const float shape = softBand(inside * 3.0f, (kWidth - inside) * (1.0f / 1.4f));
      if (shape > 0.0f) cover(s.frame[i], partyColor(n), shape * s.level);
    }
  }
}

void pinwheel(const Scene& s) {
  drawPinwheel(s.layout, s.frame, s.beats * (1.0f / 12.0f), 1.6f, s.beats * 0.125f, s.level * (0.6f + 0.4f * hit(s.beats)));
}

/// The strips point three ways, which are the three edges of every cube. They take turns, so the cubes seem to tumble.
void drawTumble(const Scene& s, float beats) {
  const int n = static_cast<int>(beats);
  const float t = smooth(fract(beats) * 4.0f);
  for (const Strip& strip : s.layout.strips) {
    const int way = strip.descent == Direction::Down ? 0 : (strip.descent == Direction::DownRight ? 1 : 2);
    const auto levelAt = [way](int beat) { return (beat + way) % 3 == 0 ? 1.0f : ((beat + way) % 3 == 1 ? 0.45f : 0.12f); };
    const float level = lerp(levelAt(n + 2), levelAt(n + 3), t);
    const Color color = mix(partyColor((n + 5) / 6 + 2 * way), partyColor((n + 6) / 6 + 2 * way), t) * (level * s.level);
    for (int i = 0; i < kLedsPerStrip; i++) brighten(s.frame[strip.ledFromTop(i)], color);
  }
}

/// Picks up speed half way.
void tumble(const Scene& s) { drawTumble(s, s.beats < 8.0f ? s.beats : 8.0f + (s.beats - 8.0f) * 1.5f); }
void steadyTumble(const Scene& s) { drawTumble(s, s.beats); }

/// Hexagons rush in towards the hub, as if flying down a tunnel.
void drawTunnel(const Scene& s, float beats) {
  constexpr float kColors = static_cast<float>(std::size(palette::kNewYear));
  const float flown = fract(beats * 0.8f / kColors) * kColors;
  for (int i = 0; i < kLedCount; i++) {
    const Point p = s.layout.leds[i].position;
    const float across = 0.5f * p.x;
    const float down = 0.8660254f * p.y;
    const float size = std::max(std::fabs(p.x), std::max(std::fabs(across + down), std::fabs(across - down)));
    const float phase = size * 0.95f + flown;
    const int ring = static_cast<int>(phase);
    const float t = phase - static_cast<float>(ring);
    const float shape = softBand(t * 4.0f, (0.75f - t) * 2.5f);
    if (shape > 0.0f) brighten(s.frame[i], partyColor(ring) * (shape * s.level));
  }
}

/// Faster and faster.
void tunnel(const Scene& s) { drawTunnel(s, s.beats + 0.02f * s.beats * s.beats); }
void steadyTunnel(const Scene& s) { drawTunnel(s, s.beats); }

/// A heart, a star, a glass and a butterfly, drawn in one go and then beating.
void pictures(const Scene& s) {
  static constexpr int8_t kHeart[] = {24, 22, 19, 14, 10, 3, 0, 4, 8, 5, 2, 6, 13, 16, 21, 23, 24, kPathEnd};
  static constexpr int8_t kStar[] = {8, 4, 11, 14, 17, 22, 20, 23, 18, 16, 12, 5, 8, kPathEnd};
  static constexpr int8_t kGlass[] = {23, 20, 22, 20, 15, 11, 4, 8, 5, 12, 15, kPathEnd};
  static constexpr int8_t kButterfly[] = {20, 15, 8, 5, 9, 16, 18, 15, 17, 14, 7, 4, 8, 15, 18, 23, 20, 22, 17, kPathEnd};
  static constexpr const int8_t* kPictures[] = {kHeart, kStar, kGlass, kButterfly};
  constexpr Color kColors[] = {Color(1.0f, 0.0f, 0.15f), kGold, kPaleGold, Color(0.35f, 0.35f, 1.0f)};
  for (int n = 0; n < 4; n++) {
    const float since = s.beats - 4.0f * static_cast<float>(n);
    const float showing = s.level * clamp01(since * 8.0f) * smooth((4.15f - since) * 4.0f);
    if (showing <= 0.0f) continue;
    const float drawn = since * 14.0f;  // strips
    const float shine = lerp(1.0f, 0.45f + 0.55f * hit(since), smooth((since - 1.4f) * 2.0f));
    int e = 0;
    for (const int8_t* path = kPictures[n]; path[1] != kPathEnd; path++, e++) {
      const Strip& strip = s.layout.strips[stripBetween(s.layout, path[0], path[1])];
      for (int i = 0; i < kLedsPerStrip; i++) {
        const float along = ledAlong(i);
        const float behind = drawn - static_cast<float>(e) - along;
        if (behind <= 0.0f) break;
        const Color color = mix(palette::kWhite, kColors[n], smooth(behind * 0.5f));
        brighten(s.frame[ledFrom(strip, path[0], i)], color * (showing * shine * glide(behind * 2.0f)));
      }
    }
  }
}

/// Every digit of the year lands with a ring.
void yearAgain(const Scene& s) {
  int place = 1000;
  for (int n = 0; n < 4; n++, place /= 10) {
    const float since = s.beats - 4.0f * static_cast<float>(n);
    drawRing(s.layout, s.frame, kHubNode, since * kBeat, partyColor(n + 2), 0.8f * s.level);
    drawRing(s.layout, s.frame, kHubNode, (since - 2.0f) * kBeat, partyColor(n + 3), 0.5f * s.level);
  }
  place = 1000;
  for (int n = 0; n < 4; n++, place /= 10) {
    const float level = showing((s.beats - 4.0f * static_cast<float>(n)) * kBeat, 4.0f * kBeat) * s.level;
    if (level <= 0.0f) continue;
    drawNumeral(s.layout, s.frame, s.year / place % 10, mix(partyColor(n), palette::kWhite, 0.25f) * level);
  }
}

/// Bands in the shape of an arrowhead that climb the wall.
void arrows(const Scene& s) {
  constexpr float kPerStrip = 0.6f;
  constexpr float kColors = static_cast<float>(std::size(palette::kNewYear));
  const float climbed = fract(s.beats * (0.5f / kColors)) * kColors;
  for (int i = 0; i < kLedCount; i++) {
    const Point p = s.layout.leds[i].position;
    const float phase = (p.y - 0.55f * std::fabs(p.x)) * kPerStrip + climbed + 2.0f * kColors;
    const int band = static_cast<int>(phase);
    const float across = phase - static_cast<float>(band);
    const float shape = softBand(across * 4.0f, (0.8f - across) * 2.0f);
    if (shape > 0.0f) brighten(s.frame[i], partyColor(band) * (shape * s.level));
  }
}

/// Seven columns that jump to the music.
void equaliser(const Scene& s) {
  constexpr int kColumns = 7;
  const int n = static_cast<int>(s.beats);
  const float t = fract(s.beats);
  std::array<float, kColumns> tops;
  for (int c = 0; c < kColumns; c++) {
    const auto height = [c](int beat) {
      return 0.4f + 0.6f * fract(static_cast<float>(beat * beat + 3 * c * beat) * 0.618034f + static_cast<float>(c) * 0.37f);
    };
    const float fallen = 0.55f * height(n + 7);  // where the last beat left it
    tops[c] = lerp(fallen, height(n + 8), smooth(t * 4.0f)) * (1.0f - 0.45f * smooth((t - 0.3f) * 1.4f));
  }
  if (s.music != nullptr && s.music->playing) {
    // The deepest octave is beyond most speakers.
    static_assert(kColumns < Music::kBands);
    for (int c = 0; c < kColumns; c++) tops[c] = 0.05f + 0.95f * s.music->bands[c + 1];
  }
  for (int i = 0; i < kLedCount; i++) {
    const Point p = s.layout.leds[i].position;
    const float place = (p.x + 2.598f) * (1.0f / 0.8660254f);
    const int column = std::min(static_cast<int>(place), kColumns - 2);
    const float top = lerp(tops[column], tops[column + 1], smooth(place - static_cast<float>(column)));
    const float up = 0.5f - 0.25f * p.y;
    const float lit = quickGlide(clamp01((top - up) * 5.0f));
    if (lit <= 0.0f) continue;
    const Color color = up < 0.5f ? mix(kSkyBlue, kViolet, up * 2.0f) : mix(kViolet, kPink, up * 2.0f - 1.0f);
    const float tip = clamp01(1.0f - (top - up) * 5.0f);
    brighten(s.frame[i], mix(color, kPaleGold, tip) * (lit * s.level));
  }
}

/// Six mirrors around the hub.
void kaleidoscope(const Scene& s) {
  const int n = static_cast<int>(s.beats * 0.25f);
  const float change = smooth(s.beats * 0.25f - static_cast<float>(n));
  const Color first = mix(partyColor(n), partyColor(n + 1), change);
  const Color second = mix(partyColor(n + 2), partyColor(n + 3), change);
  const float slow = s.beats * 0.125f;
  for (int i = 0; i < kLedCount; i++) {
    const Led& led = s.layout.leds[i];
    const float mirror = std::fabs(fract(led.bearing * 6.0f) - 0.5f) * 2.0f;
    const float petals = sinTurns(led.radius * 0.75f - 2.0f * slow + mirror * 0.4f);
    const float weave = sinTurns(led.radius * 0.5f + slow - mirror * 0.7f);
    const float shine = clamp01(0.35f + 0.8f * petals);
    if (shine > 0.0f) brighten(s.frame[i], mix(first, second, 0.5f + 0.5f * weave) * (shine * s.level));
  }
}

/// Two strands that wind around each other.
void helix(const Scene& s) {
  const float turn = s.beats * 0.125f;
  const float swell = 1.35f + 0.25f * hit(s.beats);
  const int n = static_cast<int>(s.beats * 0.25f);
  const float change = smooth((s.beats * 0.25f - static_cast<float>(n)) * 4.0f);
  for (int strand = 0; strand < 2; strand++) {
    const Color color = mix(partyColor(n + 5 + 3 * strand), partyColor(n + 6 + 3 * strand), change);
    for (int i = 0; i < kLedCount; i++) {
      const Point p = s.layout.leds[i].position;
      const float angle = p.x * 0.24f + turn + 0.5f * static_cast<float>(strand);
      const float away = std::fabs(p.y - swell * sinTurns(angle)) * (1.0f / 0.62f);
      if (away >= 1.0f) continue;
      const float nearness = 0.7f + 0.3f * sinTurns(angle + 0.25f);  // the strand in front is brighter
      cover(s.frame[i], color, quickGlide(1.0f - away) * nearness * s.level);
    }
  }
}

/// Three beams swing about from below the wall.
void searchlights(const Scene& s) {
  const float shine = s.level * (0.7f + 0.3f * hit(s.beats));
  for (int n = 0; n < 3; n++) {
    const float third = static_cast<float>(n);
    const float from = (third - 1.0f) * 1.5f;
    const float angle = 0.11f * sinTurns(s.beats * 0.125f + third * 0.33f) - 0.035f * (third - 1.0f);
    const float dx = sinTurns(angle);
    const float dy = -sinTurns(angle + 0.25f);
    const Color color = mix(partyColor(n * 2), partyColor(n * 2 + 1), smooth(s.beats - 7.5f)) * shine;
    for (int i = 0; i < kLedCount; i++) {
      const float x = s.layout.leds[i].position.x - from;
      const float y = s.layout.leds[i].position.y - 2.6f;
      const float along = x * dx + y * dy;
      const float away = std::fabs(x * dy - y * dx);
      const float shape = 1.0f - away * (1.0f / 0.42f) + 0.1f * along;
      if (shape > 0.0f) brighten(s.frame[i], color * quickGlide(std::min(shape, 1.0f)));
    }
  }
}

/// The whole rainbow, stirred.
void rainbowSwirl(const Scene& s) {
  const float turn = s.beats * 0.11f;
  for (int i = 0; i < kLedCount; i++) {
    const Led& led = s.layout.leds[i];
    const float shine = 0.5f + 0.5f * sinTurns(led.bearing * 2.0f - led.radius * 0.45f + turn * 2.0f);
    brighten(s.frame[i], rainbow(led.bearing + led.radius * 0.22f - turn) * ((0.15f + 0.85f * shine) * s.level));
  }
}

void cubesAndRings(const Scene& s) {
  popCubes(s);
  drawVolleys(s.layout, s.frame, s.beats * kBeat, 2.0f * kBeat, 0.9f * s.level);
}

void buildUp(const Scene& s) {
  Scene faster = s;
  faster.beats = s.beats + 0.04f * s.beats * s.beats;
  faster.level = 0.7f * s.level;
  tumble(faster);
  drawVolleys(s.layout, s.frame, (s.beats - 4.0f) * kBeat, kBeat, s.level * smooth((s.beats - 4.0f) * 0.25f));
}

struct Entry {
  const char* name;
  Piece draw;
  float glitter;  ///< Specks per second.
};
constexpr Entry kRunningOrder[] = {
    {"Ring volleys", volleys, 160.0f},   {"Comet chase", chase, 60.0f},          {"Popping cubes", popCubes, 160.0f},
    {"Colour sweeps", sweeps, 60.0f},    {"Pinwheel", pinwheel, 160.0f},         {"Tumbling cubes", tumble, 0.0f},
    {"Hexagon tunnel", tunnel, 60.0f},   {"Pictures", pictures, 0.0f},           {"The year again", yearAgain, 0.0f},
    {"Climbing arrows", arrows, 60.0f},  {"Equaliser", equaliser, 0.0f},         {"Kaleidoscope", kaleidoscope, 60.0f},
    {"Double helix", helix, 160.0f},     {"Searchlights", searchlights, 160.0f}, {"Rainbow swirl", rainbowSwirl, 60.0f},
    {"Cubes and rings", cubesAndRings, 160.0f}, {"Build-up", buildUp, 200.0f},
};
static_assert(std::size(kRunningOrder) == kPieceCount, "kBeat depends on the number of pieces");

struct Loop {
  Piece draw;
  float glitter;
  float beats;
  bool seamless;  ///< After so many beats everything is back where it was. The others have to fade into the next round.
};
/// Indexed by Pattern.
constexpr Loop kLoops[] = {
    {rainbowSwirl, 0.0f, 100.0f, true}, {kaleidoscope, 0.0f, 24.0f, true},   {helix, 0.0f, 24.0f, true},
    {steadyTunnel, 0.0f, 30.0f, true},  {volleys, 160.0f, 36.0f, false},     {chase, 60.0f, 24.0f, true},
    {popCubes, 160.0f, 48.0f, false},   {sweeps, 60.0f, 36.0f, false},       {pinwheel, 160.0f, 48.0f, true},
    {steadyTumble, 0.0f, 36.0f, true},  {pictures, 0.0f, 16.0f, false},      {arrows, 60.0f, 12.0f, true},
    {equaliser, 0.0f, 64.0f, false},    {searchlights, 160.0f, 16.0f, false}, {cubesAndRings, 160.0f, 48.0f, false},
};
static_assert(std::size(kLoops) == static_cast<size_t>(Pattern::Count), "A pattern is missing its loop");

/// The first burst, which leaves trails. Then the year, digit by digit, in front of a dim swirl. Every digit sends out a
/// ring.
void drawOpening(Scene s, float time) {
  constexpr Color kFirst[] = {kPaleGold, kPink, kSkyBlue, kGold};
  for (int n = 0; n < static_cast<int>(std::size(kFirst)); n++) {
    drawRing(s.layout, s.frame, kHubNode, time - 0.45f * static_cast<float>(n), kFirst[n], 1.0f, Blend::Brighten);
  }
  constexpr float kSwirlStart = kYearStart - 0.9f;  // as the burst fades, so that the wall never goes dark
  if (time < kSwirlStart) return;

  const float sinceYear = time - kYearStart;
  const float landed = sinceYear < 0.0f ? 0.0f : fract(sinceYear * (1.0f / kDigitSeconds)) * kDigitSeconds;
  s.level = smooth(time - kSwirlStart) * smooth((kPiecesStart + 0.4f - time) * 2.5f);
  s.beats = sinceYear / kBeat;
  Scene backdrop = s;
  // It flares up a little as each digit lands.
  backdrop.level *= 0.3f + 0.12f * smooth(landed * 8.0f) * (1.0f - smooth((landed - 0.15f) * 1.5f));
  rainbowSwirl(backdrop);
  for (int i = 0; i < 4; i++) {
    const float since = sinceYear - static_cast<float>(i) * kDigitSeconds;
    drawRing(s.layout, s.frame, kHubNode, since, partyColor(i + 2), 0.5f * s.level);
  }
  int place = 1000;
  for (int i = 0; i < 4; i++, place /= 10) {
    const float level = showing(sinceYear - static_cast<float>(i) * kDigitSeconds, kDigitSeconds);
    if (level > 0.0f) coverWithNumeral(s.layout, s.frame, s.year / place % 10, partyColor(i), level);
  }
}

/// The wall races through the patterns. One thing at a time plays in front of them, so that each moment stays clear: rings,
/// then cubes, then rings again, and at last ring after ring from the hub. Then it holds its breath for one last burst.
void drawFinale(Scene s, float time) {
  static constexpr Piece kMedley[] = {pinwheel, tunnel, tumble, kaleidoscope, rainbowSwirl, arrows, chase, helix, pinwheel};
  constexpr int kLastPattern = static_cast<int>(std::size(kMedley)) - 1;
  constexpr float kPatternBeats = 4.0f;
  constexpr float kCubesStart = 16.0f;
  constexpr float kRingsStart = 24.0f;
  constexpr float kHubStart = 32.0f;
  const float beats = (time - kFinaleStart) / kBeat;
  const float level = glide(beats) * glide((kLastBurst - 0.6f - time) * 3.0f);
  if (level > 0.0f) {
    const int n = std::min(static_cast<int>(beats / kPatternBeats), kLastPattern);
    const float arrived = n == 0 ? 1.0f : smooth((beats - static_cast<float>(n) * kPatternBeats) * 1.5f);
    // The patterns step back for what plays in front.
    const float behind = level * lerp(0.8f, 0.3f, smooth((beats - kCubesStart) * 0.5f));
    const auto draw = [&](int which, float shine) {
      s.beats = beats * 1.4f;  // everything runs faster than before
      s.level = behind * shine;
      if (shine > 0.0f) kMedley[which](s);
    };
    if (arrived < 1.0f) draw(n - 1, 1.0f - arrived);
    draw(n, arrived);

    drawVolleys(s.layout, s.frame, beats * kBeat, 2.0f * kBeat, level, (kCubesStart - 2.5f) * kBeat);
    if (beats >= kCubesStart) {
      s.beats = beats - kCubesStart;
      s.level = level * smooth(kRingsStart + 0.5f - beats);
      if (s.level > 0.0f) popCubes(s);
    }
    drawVolleys(s.layout, s.frame, (beats - kRingsStart) * kBeat, 2.0f * kBeat, level,
                (kHubStart - kRingsStart - 1.5f) * kBeat);
    for (int ring = 0; ring < 8; ring++) {
      drawRing(s.layout, s.frame, kHubNode, (beats - kHubStart - static_cast<float>(ring)) * kBeat, partyColor(ring), level);
    }
  }

  for (int n = 0; n < 5; n++) {
    const float since = time - kLastBurst - 0.35f * static_cast<float>(n);
    drawRing(s.layout, s.frame, kHubNode, since, n % 2 == 0 ? kPaleGold : partyColor(n));
    if (n % 2 == 0) continue;
    drawRing(s.layout, s.frame, 9, since, partyColor(n + 1));
    drawRing(s.layout, s.frame, 7, since, partyColor(n + 1));
  }
}

}  // namespace

int MidnightShow::partCount() { return kPieceCount + 3; }

MidnightShow::Part MidnightShow::part(int index) {
  if (index <= 0) return {"Midnight", 0.0f};
  if (index <= kPieceCount) {
    return {kRunningOrder[index - 1].name, kPiecesStart + static_cast<float>(index - 1) * kPieceBeats * kBeat};
  }
  return index == kPieceCount + 1 ? Part{"Finale", kFinaleStart} : Part{"Last burst", kLastBurst};
}

MidnightShow::MidnightShow(const Layout& layout) {
  for (size_t i = 0; i < cubes_.size(); i++) cubes_[i] = cubeAt(layout, layout.cubeCorners[i]);
}

float MidnightShow::loopBeats(Pattern pattern) { return kLoops[static_cast<int>(pattern)].beats; }

float MidnightShow::renderPattern(const Layout& layout, Frame& frame, Pattern pattern, float beats, bool again,
                                  const Music* music) const {
  const Loop& loop = kLoops[static_cast<int>(pattern)];
  frame.clear();
  Scene scene{layout, frame, cubes_, 0, beats, 1.0f, music};
  if (again && !loop.seamless && beats < kChange) {
    const float arrived = smooth(beats * (1.0f / kChange));
    scene.beats = beats + loop.beats;
    scene.level = 1.0f - arrived;
    loop.draw(scene);
    scene.beats = beats;
    scene.level = arrived;
  }
  loop.draw(scene);
  return loop.glitter;
}

float MidnightShow::render(const Layout& layout, Frame& frame, float time, float dt, int year) const {
  constexpr float kEncore = kFinaleStart - kPiecesStart;
  // The wall needs a moment to hand over to what comes next. Only the last glitter may show until then.
  constexpr float kEncoreStart = kSeconds + 2.0f;
  const bool isEncore = time >= kEncoreStart;
  if (isEncore) time = kPiecesStart + fract((time - kEncoreStart) * (1.0f / kEncore)) * kEncore;

  Scene scene{layout, frame, cubes_, year, 0.0f, 1.0f};
  float glitter = std::max(260.0f * smooth((kYearStart - time) * 0.5f), 80.0f * smooth(time - kYearStart));
  // The first burst leaves trails. From then on everything is painted afresh every time.
  if (time < kYearStart) {
    frame.fade(dt, 0.12f);
  } else {
    frame.clear();
  }
  if (time < kPiecesStart) {
    drawOpening(scene, time);
    return glitter;
  }

  const float beats = (time - kPiecesStart) * (1.0f / kBeat);
  const int piece = static_cast<int>(beats * (1.0f / kPieceBeats));
  const float since = beats - static_cast<float>(piece) * kPieceBeats;
  const float arrived = smooth(since * (1.0f / kChange));

  if (piece == 0 && arrived < 1.0f && !isEncore) drawOpening(scene, time);  // the year is still fading
  if (piece > 0 && piece <= kPieceCount && arrived < 1.0f) {
    scene.beats = since + kPieceBeats;
    scene.level = 1.0f - arrived;
    kRunningOrder[piece - 1].draw(scene);
  }
  if (piece < kPieceCount && time < kFinaleStart) {
    scene.beats = since;
    scene.level = arrived;
    kRunningOrder[piece].draw(scene);
    glitter = kRunningOrder[piece].glitter;
  }
  if (time >= kFinaleStart) {
    drawFinale(scene, time);
    // It snows gold, thickest after the last burst, and thins out until the wall goes back to what was on.
    const float thick = time < kLastBurst ? 1.0f - smooth((time - kLastBurst + 0.6f) * 3.0f) : 1.6f;
    const float most = time < kLastBurst ? 350.0f : 700.0f;
    glitter = lerp(200.0f, most, smooth((time - kFinaleStart) * 0.05f)) * thick * smooth((kSeconds + 1.0f - time) * 0.16f);
  }
  return glitter;
}

}  // namespace chromance
