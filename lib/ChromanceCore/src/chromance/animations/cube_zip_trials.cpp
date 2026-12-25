#include "chromance/animations/cube_zip_trials.h"

#include <algorithm>
#include <cmath>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kInnerLevel = 0.5f;
constexpr float kSoftness = 0.3f;  // strips

float along(int i) { return static_cast<float>(i + 1) / static_cast<float>(kPitchesPerStrip); }

void brighten(Color& pixel, const Color& c) {
  pixel = {std::max(pixel.r, c.r), std::max(pixel.g, c.g), std::max(pixel.b, c.b)};
}

/// Calls draw(led, distance from the middle, usual brightness) for every LED of a cube.
template <typename Draw>
void forEachLed(const Layout& layout, const CubeShape& cube, const Draw& draw) {
  for (const auto& edge : cube.inner) {
    for (int i = 0; i < kLedsPerStrip; i++) draw(ledFrom(layout.strips[edge.strip], edge.from, i), along(i), kInnerLevel);
  }
  for (const auto& edge : cube.outline) {
    for (int i = 0; i < kLedsPerStrip; i++) draw(ledFrom(layout.strips[edge.strip], edge.from, i), 1.0f + along(i), 1.0f);
  }
}

/// Light a cube out to a fraction of its size. `heat` is how white the moving end glows.
void drawCube(const Layout& layout, Frame& frame, const CubeShape& cube, float size, const Color& color, float softness,
              float heat) {
  if (size <= 0.0f) return;
  const float full = 2.0f + softness;
  const float reach = full * size;
  const float moving = heat * clamp01((full - reach) * 3.0f);
  forEachLed(layout, cube, [&](int led, float distance, float level) {
    const float inside = reach - distance;
    if (inside <= 0.0f) return;
    const float hot = moving * clamp01(1.0f - inside / 0.7f);
    brighten(frame[led], mix(color * std::max(level, hot), palette::kWhite, 0.7f * hot) * glide(inside / softness));
  });
}

// ---------------------------------------------------------------- how the spark versions move

float steady(float t) { return clamp01(t); }
float gentle(float t) {
  t = clamp01(t);
  return t * t * t * (10.0f - t * (15.0f - 6.0f * t));
}
float slowDown(float t) {
  const float left = 1.0f - clamp01(t);
  return 1.0f - left * left * left;
}
/// Creeps in under tension, then lets go.
float windUp(float t) {
  constexpr float kTension = 0.4f;
  constexpr float kRelease = 0.72f;
  if (t < kRelease) return kTension * smooth(t / kRelease);
  const float rest = clamp01((t - kRelease) / (1.0f - kRelease));
  return kTension + (1.0f - kTension) * rest * rest;
}
/// Reaches the end, falls back, and settles, like a dropped ball.
float bounce(float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  constexpr float kHits = 3.0f;
  const float height = std::fabs(sinTurns(0.25f + t * (kHits - 0.5f) * 0.5f));
  return 1.0f - std::exp2(-1.6f * t) * (1.0f - t) * height;
}

using Ease = float (*)(float);

struct Motion {
  float collapseSeconds;
  Ease collapse;
  float zipLead;  ///< How long before the end of the collapse the spark leaves.
  float zipSeconds;
  float zipSecondsPerStrip;
  Ease zip;
  float openLead;  ///< How long before the spark arrives the next cube starts to open.
  float openSeconds;
  Ease open;
  float restSeconds;
  float softness;
  float heat;
  float tailSeconds;
};

// Steady: everything moves at 4.5 strips a second.
constexpr Motion kSteady = {0.51f, steady, 0.12f, 0.0f, 0.222f, steady, 0.12f, 0.51f, steady, 0.45f, 0.3f, 0.0f, 0.22f};
constexpr Motion kBreathe = {1.3f, gentle, 0.75f, 0.7f, 0.2f, gentle, 0.75f, 1.6f, gentle, 0.3f, 0.45f, 0.0f, 0.4f};
constexpr Motion kSnap = {0.24f, gentle, 0.18f, 0.16f, 0.055f, gentle, 0.08f, 0.34f, slowDown, 1.5f, 0.9f, 1.0f, 0.1f};
constexpr Motion kBounce = {0.5f, gentle, 0.28f, 0.3f, 0.1f, gentle, 0.12f, 1.7f, bounce, 0.35f, 0.4f, 0.0f, 0.18f};
constexpr Motion kWindUp = {1.35f, windUp, 0.16f, 0.2f, 0.09f, slowDown, 0.12f, 1.1f, slowDown, 0.1f, 0.5f, 1.0f, 0.2f};

const Motion& motionOf(CubeZipTrial::Style style) {
  switch (style) {
    case CubeZipTrial::Style::Breathe:
      return kBreathe;
    case CubeZipTrial::Style::Snap:
      return kSnap;
    case CubeZipTrial::Style::Bounce:
      return kBounce;
    case CubeZipTrial::Style::WindUp:
      return kWindUp;
    default:
      return kSteady;
  }
}

}  // namespace

void CubeZipTrial::start(Stage& stage) {
  CubeZip::start(stage);
  clock_ = 0.0f;
}

/// Find the shortest way between two nodes, choosing at random where there are several. Returns its length.
int CubeZipTrial::walk(Stage& stage, int from, int to, CubeShape::Edge* path, int limit) {
  const Layout& layout = stage.layout;
  toTarget_.measure(layout, to);
  int length = 0;
  for (int node = from; node != to && length < limit;) {
    int options = 0;
    int8_t choice = 0;
    for (const int8_t strip : layout.nodes[node].strips) {
      if (strip == Node::kNoStrip) continue;
      if (toTarget_.node(otherEnd(layout.strips[strip], node)) > toTarget_.node(node) - 0.5f) continue;
      if (stage.random.below(++options) == 0) choice = strip;
    }
    path[length++] = {choice, static_cast<int8_t>(node)};
    node = otherEnd(layout.strips[choice], node);
  }
  return length;
}

/// Continue the thread once around a cube, starting and ending at a node on its outline. Returns the new length.
int CubeZipTrial::addLoop(const Layout& layout, const CubeShape& cube, int node, int length) {
  int8_t previous = Node::kNoStrip;
  for (int step = 0; step < 6; step++) {
    for (const auto& edge : cube.outline) {
      const Strip& strip = layout.strips[edge.strip];
      if (edge.strip == previous || (strip.topNode != node && strip.bottomNode != node)) continue;
      thread_[length++] = {edge.strip, static_cast<int8_t>(node)};
      previous = edge.strip;
      node = otherEnd(strip, node);
      break;
    }
  }
  return length;
}

/// Work out the way from the old cube to the new one.
void CubeZipTrial::prepare(Stage& stage) {
  const Layout& layout = stage.layout;
  switch (style_) {
    case Style::Thread: {
      if (threadNode_ < 0) threadNode_ = otherEnd(layout.strips[from_.inner[0].strip], from_.corner);
      threadLength_ = addLoop(layout, from_, threadNode_, 0);
      DistanceField fromHere;
      fromHere.measure(layout, threadNode_);
      int entrance = -1;
      for (const auto& edge : to_.outline) {
        for (const int node : {static_cast<int>(edge.from), otherEnd(layout.strips[edge.strip], edge.from)}) {
          if (entrance < 0 || fromHere.node(node) < fromHere.node(entrance)) entrance = node;
        }
      }
      threadLength_ += walk(stage, threadNode_, entrance, &thread_[threadLength_], kLongestPath);
      threadLength_ = addLoop(layout, to_, entrance, threadLength_);
      threadNode_ = entrance;
      break;
    }
    case Style::Pour:
    case Style::Stretch: {
      const auto measure = [&layout](DistanceField& field, const CubeShape& cube, int node) {
        DistanceField::Lengths lengths;
        lengths.fill(100.0f);  // too far to go round by any other strip
        for (const auto& edge : cube.inner) lengths[edge.strip] = 1.0f;
        for (const auto& edge : cube.outline) lengths[edge.strip] = 1.0f;
        field.measure(layout, node, lengths);
      };
      // The path runs from middle to middle, so its first and last strips are inside the cubes.
      measure(fromField_, from_, otherEnd(layout.strips[path_[0].strip], path_[0].from));
      measure(toField_, to_, path_[pathLength_ - 1].from);
      break;
    }
    case Style::Swarm:
      for (Path& path : sparkPaths_) walk(stage, from_.corner, to_.corner, path.data(), kLongestPath);
      break;
    case Style::Ripple:
      fromField_.measure(layout, from_.corner);
      break;
    default:
      break;
  }
}

void CubeZipTrial::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kIntroSeconds = 1.4f;
  frame.clear();
  if (intro_ < kIntroSeconds) {
    // The first cube has nowhere to come from, so it just draws itself.
    intro_ += dt;
    drawCube(stage.layout, frame, to_, gentle(intro_ / (0.7f * kIntroSeconds)), toColor_, kSoftness, 0.0f);
    if (intro_ >= kIntroSeconds) {
      aim(stage);
      prepare(stage);
      clock_ = 0.0f;
    }
    return;
  }

  clock_ += dt;
  bool done = false;
  switch (style_) {
    case Style::Thread:
      done = renderThread(stage.layout, frame);
      break;
    case Style::Pour:
    case Style::Stretch:
      done = renderFlow(stage.layout, frame);
      break;
    case Style::Swarm:
      done = renderSwarm(stage.layout, frame);
      break;
    case Style::Ripple:
      done = renderRipple(stage.layout, frame);
      break;
    default:
      done = renderSpark(stage.layout, frame);
      break;
  }
  if (done) {
    aim(stage);
    prepare(stage);
    clock_ = 0.0f;
  }
}

/// A cube shrinks into its middle, a spark runs along the strips, and the next cube grows from where it stops.
bool CubeZipTrial::renderSpark(const Layout& layout, Frame& frame) {
  const Motion& m = motionOf(style_);
  const float path = static_cast<float>(pathLength_);
  const float zipStart = m.collapseSeconds - m.zipLead;
  const float zipSeconds = m.zipSeconds + m.zipSecondsPerStrip * path;
  const float openStart = zipStart + zipSeconds - m.openLead;
  const auto headAt = [&](float clock) { return path * m.zip((clock - zipStart) / zipSeconds); };

  drawCube(layout, frame, from_, 1.0f - m.collapse(clock_ / m.collapseSeconds), fromColor_, m.softness, m.heat);
  const float opened = m.open((clock_ - openStart) / m.openSeconds);
  drawCube(layout, frame, to_, opened, toColor_, m.softness, m.heat);

  // The tail is where the spark was a moment ago, but never too short to see.
  constexpr float kShortestTail = 0.6f;
  // It glows before it moves, and until the next cube has taken over, so that the wall is never dark.
  const float appear = smooth((clock_ - zipStart) / 0.15f);
  const float vanish = clock_ > openStart + 0.6f * m.openSeconds ? 0.0f : 1.0f - smooth((opened - 0.15f) / 0.3f);
  const float head = std::max(headAt(clock_), 0.6f * appear);
  const float strength = appear * vanish;
  const float tail = std::max(head - headAt(clock_ - m.tailSeconds), kShortestTail);
  if (strength > 0.0f) {
    const Color color = mix(fromColor_, toColor_, head / path);
    for (int p = 0; p < pathLength_; p++) {
      for (int i = 0; i < kLedsPerStrip; i++) {
        const float behind = head - static_cast<float>(p) - along(i);
        if (behind <= 0.0f || behind >= tail) continue;
        const float level = strength * (1.0f - behind / tail) * glide(behind / m.softness);
        const float white = (0.35f + 0.65f * m.heat) * clamp01(1.0f - behind / 0.5f);
        brighten(frame[ledFrom(layout.strips[path_[p].strip], path_[p].from, i)], mix(color, palette::kWhite, white) * level);
      }
    }
  }
  return clock_ > openStart + m.openSeconds + m.restSeconds;
}

/// The outline is one long thread. It unwinds from the old cube, runs across, and winds around the new one.
bool CubeZipTrial::renderThread(const Layout& layout, Frame& frame) {
  constexpr float kLoop = 6.0f;
  constexpr float kRest = 0.35f;
  const float end = static_cast<float>(threadLength_);
  const float seconds = 1.7f + 0.13f * (end - 2.0f * kLoop);
  const float t = clamp01(clock_ / seconds);
  const float head = lerp(kLoop, end + kSoftness, smooth(t));
  const float tail = head - kLoop - kSoftness;

  // The three edges inside aren't part of the thread, so they fade.
  const float oldInside = kInnerLevel * (1.0f - smooth(t / 0.3f));
  const float newInside = kInnerLevel * smooth((t - 0.7f) / 0.3f);
  for (int e = 0; e < 3; e++) {
    for (int i = 0; i < kLedsPerStrip; i++) {
      brighten(frame[ledFrom(layout.strips[from_.inner[e].strip], from_.inner[e].from, i)], fromColor_ * oldInside);
      brighten(frame[ledFrom(layout.strips[to_.inner[e].strip], to_.inner[e].from, i)], toColor_ * newInside);
    }
  }
  const Color color = mix(fromColor_, toColor_, smooth(t));
  for (int p = 0; p < threadLength_; p++) {
    const bool oldLoop = p < 6;
    const bool newLoop = p >= threadLength_ - 6;
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float at = static_cast<float>(p) + along(i);
      // The ends of a finished loop meet, and must not show.
      const float level = glide(oldLoop ? (at - tail) / kSoftness
                                        : newLoop ? (head - at) / kSoftness : std::min(at - tail, head - at) / kSoftness);
      if (level > 0.0f) brighten(frame[ledFrom(layout.strips[thread_[p].strip], thread_[p].from, i)], color * level);
    }
  }
  return clock_ > seconds + kRest;
}

/// All of the light runs across as one body. It leaves the old cube on the near side and fills the new one from there.
/// Pour keeps the body the same length. Stretch sends the front ahead, so that it spans both cubes before the back lets go.
bool CubeZipTrial::renderFlow(const Layout& layout, Frame& frame) {
  constexpr float kCubeDepth = 3.0f + kSoftness;  // from one side to the other
  const int between = std::max(pathLength_ - 2, 0);
  const float gap = static_cast<float>(between);

  float head, tail, seconds, rest;
  if (style_ == Style::Pour) {
    seconds = 1.35f + 0.16f * gap;
    rest = 0.3f;
    const float moved = (gap + kCubeDepth) * smooth(clock_ / seconds);
    head = moved;
    tail = moved - kCubeDepth;
  } else {
    const float reach = 0.8f + 0.12f * gap;
    const float letGo = reach * 0.85f;
    const float pull = 0.65f + 0.08f * gap;
    seconds = letGo + pull;
    rest = 0.45f;
    head = (gap + kCubeDepth) * smooth(clock_ / reach);
    const float t = clamp01((clock_ - letGo) / pull);
    tail = (gap + kCubeDepth) * t * t * (2.2f - 1.2f * t) - kCubeDepth;  // hangs on, then snaps across
  }

  const auto colorAt = [&](float at) { return mix(fromColor_, toColor_, smooth((at + 0.5f) / (gap + 1.0f))); };
  forEachLed(layout, from_, [&](int led, float, float level) {
    const float at = -fromField_.led(led);
    brighten(frame[led], fromColor_ * (level * glide((at - tail) / kSoftness)));
  });
  forEachLed(layout, to_, [&](int led, float, float level) {
    brighten(frame[led], toColor_ * (level * glide((head - gap - toField_.led(led)) / kSoftness)));
  });
  for (int p = 0; p < between; p++) {
    const CubeShape::Edge& edge = path_[p + 1];
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float at = static_cast<float>(p) + along(i);
      const float level = glide(std::min(at - tail, head - at) / kSoftness);
      if (level > 0.0f) brighten(frame[ledFrom(layout.strips[edge.strip], edge.from, i)], colorAt(at) * level);
    }
  }
  return clock_ > seconds + rest;
}

/// The cube breaks up into sparks that each find their own way. The next cube grows as they come in.
bool CubeZipTrial::renderSwarm(const Layout& layout, Frame& frame) {
  constexpr float kFirst = 0.25f;
  constexpr float kApart = 0.13f;
  constexpr float kTail = 0.8f;
  const float path = static_cast<float>(pathLength_);
  const float travel = 0.55f + 0.14f * path;
  const float lastLeaves = kFirst + kApart * static_cast<float>(kSparks - 1);
  const float opens = kFirst + 0.75f * travel;
  const float openSeconds = lastLeaves - kFirst + 0.6f;

  drawCube(layout, frame, from_, 1.0f - smooth(clock_ / (lastLeaves + 0.2f)), fromColor_, kSoftness, 0.0f);
  drawCube(layout, frame, to_, smooth((clock_ - opens) / openSeconds), toColor_, kSoftness, 0.0f);
  for (int s = 0; s < kSparks; s++) {
    const float t = (clock_ - kFirst - kApart * static_cast<float>(s)) / travel;
    if (t <= 0.0f || t >= 1.0f) continue;
    const float head = (path + kTail) * smooth(t);
    const Color color = mix(mix(fromColor_, toColor_, smooth(t)), palette::kWhite, 0.25f);
    for (int p = 0; p < pathLength_; p++) {
      const CubeShape::Edge& edge = sparkPaths_[s][p];
      for (int i = 0; i < kLedsPerStrip; i++) {
        const float behind = head - static_cast<float>(p) - along(i);
        if (behind <= 0.0f || behind >= kTail) continue;
        brighten(frame[ledFrom(layout.strips[edge.strip], edge.from, i)],
                 color * (glide(behind / kSoftness) * (1.0f - behind / kTail)));
      }
    }
  }
  return clock_ > opens + openSeconds + 0.35f;
}

/// The cube bursts outwards as a wave along every strip. Where it passes the next cube, that stays lit.
bool CubeZipTrial::renderRipple(const Layout& layout, Frame& frame) {
  constexpr float kBand = 1.0f + kSoftness;
  constexpr float kRest = 0.5f;
  const float distance = static_cast<float>(pathLength_);
  const float end = distance + 2.0f + kBand;
  const float seconds = 1.1f + 0.2f * distance;
  const float t = clamp01(clock_ / seconds);
  const float head = lerp(1.0f, end, t * t * (2.0f - t) * 0.5f + 0.5f * t * (2.0f - t));  // off quickly, then easing
  const float tail = head - kBand;

  const Color color = mix(fromColor_, toColor_, smooth((head - 1.0f) / distance));
  const float strength = 0.6f * (1.0f - smooth((head - distance) / (2.0f + kBand)));
  for (int led = 0; led < kLedCount; led++) {
    const float at = fromField_.led(led);
    const float inside = std::min(head - at, at - tail);
    if (inside > 0.0f) brighten(frame[led], color * (strength * glide(inside / kSoftness)));
  }
  forEachLed(layout, from_, [&](int led, float middle, float level) {
    brighten(frame[led], fromColor_ * (level * glide((middle - tail) / kSoftness)));
  });
  forEachLed(layout, to_, [&](int led, float, float level) {
    brighten(frame[led], toColor_ * (level * glide((head - fromField_.led(led)) / kSoftness)));
  });
  return clock_ > seconds + kRest;
}

}  // namespace chromance
