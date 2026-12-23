#include "chromance/animations/weather_animations.h"

#include <algorithm>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr int kTopNodes[] = {0, 1, 2};
constexpr int kBottomNode = 24;
constexpr float kPitches = static_cast<float>(kPitchesPerStrip);
constexpr Direction kDownwards[] = {Direction::DownLeft, Direction::Down, Direction::DownRight};

}  // namespace

// ---------------------------------------------------------------- Rain

void Rain::start(Stage& stage) {
  drops_.fill(Drop{});
  trails_.clear();
  fromBottom_.measure(stage.layout, kBottomNode);
  untilDrop_ = 0.0f;
  pool_ = 0.0f;
  splash_ = 0.0f;
}

void Rain::release(Stage& stage) {
  const auto drop = std::find_if(drops_.begin(), drops_.end(), [](const Drop& d) { return !d.active; });
  if (drop == drops_.end()) return;
  const float tint = stage.random.between(0.0f, 1.0f);
  drop->color = mix(Color(0.05f, 0.25f, 1.0f), Color(0.3f, 0.85f, 1.0f), tint) * stage.random.between(0.55f, 1.0f);
  drop->position = 0.0f;
  drop->speed = stage.random.between(14.0f, 24.0f);
  drop->strip = randomWayDown(stage, kTopNodes[stage.random.below(3)]);
  drop->active = true;
}

void Rain::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kGravity = 45.0f;       // pitches per second, per second
  constexpr float kSpeedKept = 0.55f;     // after hitting a junction
  constexpr float kPoolPerDrop = 0.09f;   // strip lengths
  constexpr float kPoolHalfLife = 4.0f;
  constexpr float kMaxPool = 0.9f;

  untilDrop_ -= dt;
  if (untilDrop_ <= 0.0f) {
    untilDrop_ = stage.random.between(0.1f, 0.6f);
    release(stage);
  }

  trails_.fade(dt, 0.09f);
  pool_ *= std::exp2(-dt / kPoolHalfLife);
  splash_ *= std::exp2(-dt / 0.09f);
  ripple_ = fract(ripple_ + dt * 1.3f);

  for (Drop& drop : drops_) {
    if (!drop.active) continue;
    drop.speed += kGravity * dt;
    float distance = drop.speed * dt;
    while (distance > 0.0f) {
      const Strip& strip = stage.layout.strips[drop.strip];
      const float step = std::min(distance, kPitches - drop.position);
      paintSpan(trails_, strip, strip.topNode, drop.position, drop.position + step, drop.color);
      drop.position += step;
      distance -= step;
      if (drop.position < kPitches) break;

      const int8_t next = randomWayDown(stage, strip.bottomNode);
      if (next == Node::kNoStrip) {
        drop.active = false;
        pool_ = std::min(pool_ + kPoolPerDrop, kMaxPool);
        splash_ = 1.0f;
        break;
      }
      drop.strip = next;
      drop.position = 0.0f;
      drop.speed *= kSpeedKept;
    }
  }

  frame = trails_;
  for (int i = 0; i < kLedCount; i++) {
    const float distance = fromBottom_.led(i);
    if (distance > 1.0f) continue;
    const float depth = clamp01((pool_ - distance) * kPitches);  // soft surface, one LED deep
    const float shimmer = 0.75f + 0.25f * sinTurns(distance * 3.0f - ripple_);
    frame.add(i, Color(0.02f, 0.3f, 0.75f) * (depth * shimmer));
    frame.add(i, Color(0.7f, 0.9f, 1.0f) * (splash_ * clamp01(1.0f - std::fabs(distance - pool_) * 5.0f)));
  }
}

// ---------------------------------------------------------------- Lightning

void Lightning::start(Stage&) {
  segmentCount_ = 0;
  untilStrike_ = 0.3f;
  flashesLeft_ = 0;
  landed_ = true;
}

void Lightning::addSegment(int strip, int from, float start, float length, float level) {
  if (segmentCount_ == kMaxSegments) return;
  Segment& segment = segments_[segmentCount_++];
  segment.strip = static_cast<int8_t>(strip);
  segment.from = static_cast<uint8_t>(from);
  segment.start = start;
  segment.length = length;
  segment.level = level;
}

void Lightning::strike(Stage& stage) {
  segmentCount_ = 0;
  boltLength_ = 0.0f;
  clock_ = 0.0f;
  landed_ = false;
  flashesLeft_ = 2 + stage.random.below(2);

  int node = kTopNodes[stage.random.below(3)];
  while (node != kBottomNode) {
    // Pick one way down for the bolt. Any others may get a branch that dies out.
    int main = Node::kNoStrip;
    int options = 0;
    for (const Direction d : kDownwards) {
      const int strip = stage.layout.nodes[node].strip(d);
      if (strip != Node::kNoStrip && stage.random.below(++options) == 0) main = strip;
    }
    for (const Direction d : kDownwards) {
      const int strip = stage.layout.nodes[node].strip(d);
      if (strip == Node::kNoStrip || strip == main || !stage.random.coinFlip()) continue;
      addSegment(strip, node, boltLength_, stage.random.between(0.3f, 0.95f), 0.65f);
    }
    addSegment(main, node, boltLength_, 1.0f, 1.0f);
    boltLength_ += 1.0f;
    node = otherEnd(stage.layout.strips[main], node);
  }
}

void Lightning::drawBolt(const Layout& layout, Frame& frame, float reach, const Color& color) const {
  for (int s = 0; s < segmentCount_; s++) {
    const Segment& segment = segments_[s];
    const float length = std::min(segment.length, reach - segment.start);
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float along = static_cast<float>(i + 1) / kPitches;
      if (along > length) break;
      // Branches fade towards their tips.
      const float taper = segment.length < 1.0f ? 1.0f - along / segment.length : 1.0f;
      const Color light = color * (segment.level * taper);
      Color& pixel = frame[ledFrom(layout.strips[segment.strip], segment.from, i)];
      pixel = {std::max(pixel.r, light.r), std::max(pixel.g, light.g), std::max(pixel.b, light.b)};
    }
  }
}

void Lightning::render(Stage& stage, Frame& frame, float dt) {
  constexpr float kLeaderSpeed = 26.0f;  // strips per second
  constexpr Color kLeader = Color(0.35f, 0.3f, 0.8f);
  constexpr Color kFlash = Color(0.9f, 0.92f, 1.0f);

  // White dies away faster than violet, so the route cools as it fades.
  const float slow = std::exp2(-dt / 0.45f);
  const float fast = std::exp2(-dt / 0.14f);
  for (int i = 0; i < kLedCount; i++) {
    Color& p = frame[i];
    p = {p.r * lerp(fast, slow, 0.45f), p.g * fast, p.b * slow};
  }

  untilStrike_ -= dt;
  if (untilStrike_ <= 0.0f) {
    untilStrike_ = stage.random.between(1.5f, 3.5f);
    strike(stage);
  }
  if (flashesLeft_ == 0) return;

  clock_ += dt;
  if (!landed_) {
    drawBolt(stage.layout, frame, clock_ * kLeaderSpeed, kLeader);
    if (clock_ * kLeaderSpeed < boltLength_) return;
    landed_ = true;
    untilFlash_ = 0.0f;
  }
  untilFlash_ -= dt;
  if (untilFlash_ <= 0.0f) {
    drawBolt(stage.layout, frame, boltLength_ + 1.0f, kFlash);
    flashesLeft_--;
    untilFlash_ = stage.random.between(0.12f, 0.28f);
  }
}

}  // namespace chromance
