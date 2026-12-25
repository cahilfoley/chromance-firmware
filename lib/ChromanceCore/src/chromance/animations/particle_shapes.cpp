#include "chromance/animations/particle_shapes.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace chromance {
namespace {

constexpr float kCell = 0.25f;  // strips
constexpr float kDotRadius = 0.13f;
constexpr float kFastDotRadius = 0.21f;  // softer, or they would flicker from LED to LED
constexpr float kFlySeconds = 2.9f;
constexpr float kMoveSeconds = 3.9f;  ///< Until the last particle is in place.
constexpr float kHoldSeconds = 1.9f;

struct Shape {
  const int8_t (*edges)[2];  ///< Pairs of nodes. See layout.h for where they are.
  int edgeCount;
  Color color;
  Color otherColor;  ///< Particles are a mixture of the two.
};

constexpr int8_t kHeart[][2] = {{8, 5},   {5, 2},   {2, 6},   {6, 13},  {13, 16}, {16, 21}, {21, 23}, {23, 24},
                                {24, 22}, {22, 19}, {19, 14}, {14, 10}, {10, 3},  {3, 0},   {0, 4},   {4, 8}};
constexpr int8_t kStar[][2] = {{12, 5},  {5, 8},   {8, 4},   {4, 11},  {11, 14}, {14, 17},
                               {17, 22}, {22, 20}, {20, 23}, {23, 18}, {18, 16}, {16, 12}};
constexpr int8_t kButterfly[][2] = {{15, 8},  {8, 5},   {5, 9},   {9, 16},  {16, 18}, {18, 15}, {8, 4},   {4, 7},
                                    {7, 14},  {14, 17}, {17, 15}, {18, 23}, {23, 20}, {20, 22}, {22, 17}, {15, 20}};
constexpr int8_t kCube[][2] = {{8, 4}, {8, 5}, {8, 15}, {1, 4}, {1, 5}, {5, 12}, {12, 15}, {15, 11}, {11, 4}};

constexpr Shape kShapes[] = {
    {kHeart, static_cast<int>(std::size(kHeart)), Color(1.0f, 0.05f, 0.12f), Color(1.0f, 0.1f, 0.55f)},
    {kStar, static_cast<int>(std::size(kStar)), Color(1.0f, 0.68f, 0.08f), Color(1.0f, 0.4f, 0.0f)},
    {kButterfly, static_cast<int>(std::size(kButterfly)), Color(0.0f, 0.65f, 1.0f), Color(0.6f, 0.1f, 1.0f)},
    {kCube, static_cast<int>(std::size(kCube)), Color(0.0f, 1.0f, 0.35f), Color(0.0f, 0.75f, 0.85f)},
};
constexpr int kShapeCount = static_cast<int>(std::size(kShapes));

Color shaded(const Shape& shape, float shade) { return mix(shape.color, shape.otherColor, 0.5f + 0.5f * shade); }

Point blend(const Point& a, const Point& b, float t) { return {lerp(a.x, b.x, t), lerp(a.y, b.y, t)}; }

int column(float x) { return static_cast<int>((x + 3.0f) * (1.0f / kCell)); }
int row(float y) { return static_cast<int>((y + 2.375f) * (1.0f / kCell)); }

}  // namespace

/// Sort the LEDs into squares, so that a particle only has to look at the few that are close to it.
void ParticleShapes::sortLeds(const Layout& layout) {
  int next = 0;
  for (int cell = 0; cell < kColumns * kRows; cell++) {
    firstLed_[cell] = static_cast<int16_t>(next);
    for (int led = 0; led < kLedCount; led++) {
      const Point& p = layout.leds[led].position;
      if (row(p.y) * kColumns + column(p.x) == cell) leds_[next++] = static_cast<int16_t>(led);
    }
  }
  firstLed_[kColumns * kRows] = static_cast<int16_t>(next);
}

Point ParticleShapes::pointAt(const Layout& layout, const Place& place) {
  const Strip& strip = layout.strips[place.strip];
  return blend(layout.nodes[strip.topNode].position, layout.nodes[strip.bottomNode].position, place.down);
}

void ParticleShapes::start(Stage& stage) {
  const Layout& layout = stage.layout;
  sortLeds(layout);
  for (int from = 0; from < kNodeCount; from++) {
    DistanceField field;
    field.measure(layout, from);
    for (int to = 0; to < kNodeCount; to++) steps_[from][to] = static_cast<uint8_t>(field.node(to) + 0.5f);
  }
  for (Particle& p : particles_) {
    p.at = {static_cast<int8_t>(stage.random.below(kStripCount)), stage.random.between(0.05f, 0.95f)};
    p.position = pointAt(layout, p.at);
    p.shade = stage.random.between(-1.0f, 1.0f);
    p.phase = stage.random.between(0.0f, 1.0f);
  }
  shape_ = stage.random.below(kShapeCount);
  nextShape(stage);
}

/// Strips to travel from one place to another.
float ParticleShapes::stepsBetween(const Layout& layout, const Place& a, const Place& b) const {
  if (a.strip == b.strip) return std::fabs(a.down - b.down);
  const Strip& from = layout.strips[a.strip];
  const Strip& to = layout.strips[b.strip];
  const float intoTop = std::min(a.down + static_cast<float>(steps_[from.topNode][to.topNode]),
                                 1.0f - a.down + static_cast<float>(steps_[from.bottomNode][to.topNode]));
  const float intoBottom = std::min(a.down + static_cast<float>(steps_[from.topNode][to.bottomNode]),
                                    1.0f - a.down + static_cast<float>(steps_[from.bottomNode][to.bottomNode]));
  return std::min(intoTop + b.down, intoBottom + 1.0f - b.down);
}

void ParticleShapes::nextShape(Stage& stage) {
  const Layout& layout = stage.layout;
  lastShape_ = shape_;
  shape_ = (shape_ + 1) % kShapeCount;
  clock_ = 0.0f;
  const Shape& shape = kShapes[shape_];

  // Space the places out evenly. Each goes to the closest of a few particles, so that most don't have to cross the whole
  // wall, but there is still plenty of traffic.
  constexpr int kTries = 5;
  for (int i = 0; i < kParticles; i++) {
    const float along = (static_cast<float>(i) + 0.5f) * static_cast<float>(shape.edgeCount) / static_cast<float>(kParticles);
    const int edge = static_cast<int>(along);
    const int8_t strip = stripBetween(layout, shape.edges[edge][0], shape.edges[edge][1]);
    const float down = along - static_cast<float>(edge);
    const Place place = {strip, layout.strips[strip].topNode == shape.edges[edge][0] ? down : 1.0f - down};
    int best = i;
    float shortest = 1e9f;
    for (int attempt = 0; attempt < kTries; attempt++) {
      const int candidate = i + stage.random.below(kParticles - i);
      const float distance = stepsBetween(layout, particles_[candidate].at, place);
      if (distance < shortest) {
        shortest = distance;
        best = candidate;
      }
    }
    std::swap(particles_[i], particles_[best]);
    particles_[i].target = place;
  }

  // The shape comes apart from one side to the other.
  const float bearing = stage.random.between(0.0f, 1.0f);
  const float dx = sinTurns(bearing);
  const float dy = sinTurns(bearing + 0.25f);
  for (Particle& p : particles_) {
    const float side = clamp01(0.5f + 0.2f * (p.position.x * dx + p.position.y * dy));
    p.delay = 0.8f * side + stage.random.between(0.0f, 0.25f);
    p.from = p.position;
    p.arrived = 0.0f;
    p.speed = 0.0f;
    p.heading = kUndecided;
    const float angle = stage.random.between(0.0f, 1.0f);
    const float radius = 1.05f * fastSqrt(stage.random.between(0.0f, 1.0f));
    p.inFlock = {radius * sinTurns(angle), 0.7f * radius * sinTurns(angle + 0.25f)};
  }
  turn_ = stage.random.coinFlip() ? 1.0f : -1.0f;
  flockVia_ = {turn_ * 1.5f, stage.random.between(-0.6f, 0.6f)};
}

/// Swim one step closer to the target, along the strips.
void ParticleShapes::swim(Stage& stage, Particle& p, float dt) {
  if (clock_ < p.delay) return;
  const Layout& layout = stage.layout;
  const float left = stepsBetween(layout, p.at, p.target);
  const float topSpeed = 2.5f + 0.5f * p.shade;
  const float wanted = std::min(topSpeed, 3.5f * left);  // slow down at the end
  p.speed += (wanted - p.speed) * clamp01(dt * 6.0f);
  p.arrived += (clamp01(1.0f - 0.4f * left) - p.arrived) * clamp01(dt * 5.0f);
  p.haste = clamp01(p.speed * 0.4f);
  float move = std::min(p.speed * dt, left);
  for (int hop = 0; hop < 4 && move > 0.0f; hop++) {
    const Strip& strip = layout.strips[p.at.strip];
    if (p.at.strip == p.target.strip) {
      p.at.down += p.target.down > p.at.down ? std::min(move, p.target.down - p.at.down) : -std::min(move, p.at.down - p.target.down);
      break;
    }
    const auto toGo = [&](int node) {
      const Strip& target = layout.strips[p.target.strip];
      return std::min(static_cast<float>(steps_[node][target.topNode]) + p.target.down,
                      static_cast<float>(steps_[node][target.bottomNode]) + 1.0f - p.target.down);
    };
    if (p.heading == kUndecided) {
      const bool bottomIsCloser = 1.0f - p.at.down + toGo(strip.bottomNode) < p.at.down + toGo(strip.topNode);
      p.heading = static_cast<int8_t>(bottomIsCloser ? strip.bottomNode : strip.topNode);
    }
    const bool down = p.heading == strip.bottomNode;
    const float toNode = down ? 1.0f - p.at.down : p.at.down;
    if (move < toNode) {
      p.at.down += down ? move : -move;
      break;
    }
    // At a junction, take any strip that leads closer.
    move -= toNode;
    const int node = p.heading;
    int8_t choice = p.target.strip;
    const Strip& target = layout.strips[p.target.strip];
    if (node != target.topNode && node != target.bottomNode) {
      int options = 0;
      for (const int8_t next : layout.nodes[node].strips) {
        if (next == Node::kNoStrip || toGo(otherEnd(layout.strips[next], node)) > toGo(node) - 0.5f) continue;
        if (stage.random.below(++options) == 0) choice = next;
      }
    }
    p.at = {choice, layout.strips[choice].topNode == node ? 0.0f : 1.0f};
    p.heading = static_cast<int8_t>(otherEnd(layout.strips[choice], node));
  }
  p.position = pointAt(layout, p.at);
}

/// Take off, join the flock while it wheels across the wall, and peel off to land.
void ParticleShapes::fly(const Layout& layout, Particle& p) const {
  const Point target = pointAt(layout, p.target);
  const float t = clamp01((clock_ - p.delay) / kFlySeconds);
  p.arrived = smooth((t - 0.4f) * 2.0f);
  p.haste = smooth(t * 5.0f) * smooth((1.0f - t) * 4.0f);
  if (t >= 1.0f) {
    p.position = target;
    p.at = p.target;
    return;
  }
  // The flock comes from one side, sweeps over to the other and turns as it goes.
  const float journey = clamp01(clock_ / (kFlySeconds + 0.9f));
  const Point centre = {flockVia_.x * sinTurns(0.25f + 0.5f * journey), flockVia_.y + 0.9f * sinTurns(journey) * turn_};
  const float angle = turn_ * 0.9f * journey;
  const float c = sinTurns(angle + 0.25f);
  const float s = sinTurns(angle);
  const float squeeze = 0.75f + 0.25f * sinTurns(2.0f * journey + 0.1f);
  const Point spot = {centre.x + p.inFlock.x * c - squeeze * p.inFlock.y * s, centre.y + p.inFlock.x * s + squeeze * p.inFlock.y * c};
  p.position = blend(blend(p.from, spot, smooth(t * 2.2f)), blend(spot, target, smooth((t - 0.5f) * 2.0f)), smooth(t));
}

void ParticleShapes::drawDot(const Layout& layout, Frame& frame, const Point& at, float radius, const Color& light) const {
  const float perSquare = 1.0f / (radius * radius);
  const int left = std::max(column(at.x - radius), 0);
  const int right = std::min(column(at.x + radius), kColumns - 1);
  const int top = std::max(row(at.y - radius), 0);
  const int bottom = std::min(row(at.y + radius), kRows - 1);
  for (int r = top; r <= bottom; r++) {
    // Squares in a row follow each other in the list.
    if (left > right) return;
    for (int n = firstLed_[r * kColumns + left]; n < firstLed_[r * kColumns + right + 1]; n++) {
      const Point& led = layout.leds[leds_[n]].position;
      const float x = led.x - at.x;
      const float y = led.y - at.y;
      const float near = 1.0f - (x * x + y * y) * perSquare;
      if (near > 0.0f) {
        Color& pixel = frame[leds_[n]];
        pixel = pixel + light * (near * near);
      }
    }
  }
}

void ParticleShapes::render(Stage& stage, Frame& frame, float dt) {
  clock_ += dt;
  if (clock_ > kMoveSeconds + kHoldSeconds) nextShape(stage);

  // Light from several particles adds up, so add first and convert to Color's scale afterwards.
  frame.clear();
  for (Particle& p : particles_) {
    p.phase = fract(p.phase + dt * (0.45f + 0.2f * p.shade));
    if (flow_ == Flow::Shoal) {
      swim(stage, p, dt);
    } else {
      fly(stage.layout, p);
    }
    const float twinkle = 0.62f + 0.38f * sinTurns(p.phase);
    const Color color = mix(shaded(kShapes[lastShape_], p.shade), shaded(kShapes[shape_], p.shade), p.arrived) * twinkle;
    const float light = lerp(1.0f, 0.5f, p.haste);
    drawDot(stage.layout, frame, p.position, lerp(kDotRadius, kFastDotRadius, p.haste),
            {color.r * color.r * light, color.g * color.g * light, color.b * color.b * light});
  }
  for (int i = 0; i < kLedCount; i++) {
    Color& pixel = frame[i];
    pixel = {fastSqrt(std::min(pixel.r, 1.0f)), fastSqrt(std::min(pixel.g, 1.0f)), fastSqrt(std::min(pixel.b, 1.0f))};
  }
}

}  // namespace chromance
