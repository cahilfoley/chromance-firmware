#include "chromance/pulses.h"

#include <algorithm>

#include "chromance/strip_graph.h"

namespace chromance {
namespace {

constexpr float kPitches = static_cast<float>(kPitchesPerStrip);

Direction chooseExit(const Node& node, Direction heading, Steering steering, Random& random) {
  // Turns to try in order, in sixths of a turn to the right. Every list ends with a U-turn, which always exists.
  static constexpr int kTurnCount = 6;
  static constexpr int kSharp[kTurnCount] = {2, 1, 0, -1, -2, 3};
  static constexpr int kGentle[kTurnCount] = {1, -1, 2, -2, 0, 3};

  const int* turns = steering == Steering::Wander ? kGentle : kSharp;
  int side = 1;
  if (steering == Steering::SharpLeft) side = -1;
  if (steering == Steering::Wander && random.coinFlip()) side = -1;

  for (int i = 0; i < kTurnCount; i++) {
    const Direction exit = rotate(heading, turns[i] * side);
    if (node.has(exit)) return exit;
  }
  return opposite(heading);
}

}  // namespace

void PulseField::clear() { pulses_.fill(Pulse{}); }

bool PulseField::launch(const Layout& layout, int node, Direction direction, const PulseStyle& style) {
  if (!layout.nodes[node].has(direction)) return false;
  const auto slot = std::find_if(pulses_.begin(), pulses_.end(), [](const Pulse& p) { return !p.active; });
  if (slot == pulses_.end()) return false;

  slot->style = style;
  slot->age = 0.0f;
  slot->position = 0.0f;
  slot->strip = layout.nodes[node].strip(direction);
  slot->heading = direction;
  slot->active = true;
  return true;
}

void PulseField::burst(const Layout& layout, int node, const PulseStyle& style) {
  for (int i = 0; i < kDirectionCount; i++) launch(layout, node, static_cast<Direction>(i), style);
}

void PulseField::advance(Stage& stage, Frame& frame, float dt) {
  for (Pulse& pulse : pulses_) {
    if (pulse.active) move(pulse, stage, frame, dt);
  }
}

int PulseField::activeCount() const {
  return static_cast<int>(std::count_if(pulses_.begin(), pulses_.end(), [](const Pulse& p) { return p.active; }));
}

void PulseField::move(Pulse& pulse, Stage& stage, Frame& frame, float dt) {
  // Speed falls linearly to zero over the lifetime, so distance travelled is a parabola in age. Working from the exact
  // curve instead of adding up speeds means every pulse covers exactly `style.strips`, whatever the frame rate.
  const auto travelled = [&pulse](float age) {
    const float remaining = 1.0f - age / pulse.style.seconds;
    return pulse.style.strips * kPitches * (1.0f - remaining * remaining);
  };
  const float before = travelled(pulse.age);
  pulse.age = std::min(pulse.age + dt, pulse.style.seconds);
  float distance = travelled(pulse.age) - before;
  const Color color = pulse.style.color * (1.0f - pulse.age / pulse.style.seconds);

  while (distance > 0.0f) {
    const Strip& strip = stage.layout.strips[pulse.strip];
    const int origin = pointsUp(pulse.heading) ? strip.bottomNode : strip.topNode;
    const float step = std::min(distance, kPitches - pulse.position);
    paintSpan(frame, strip, origin, pulse.position, pulse.position + step, color);
    pulse.position += step;
    distance -= step;
    if (pulse.position < kPitches) break;

    const Node& node = stage.layout.nodes[otherEnd(strip, origin)];
    pulse.heading = chooseExit(node, pulse.heading, pulse.style.steering, stage.random);
    pulse.strip = node.strip(pulse.heading);
    pulse.position = 0.0f;
  }

  if (pulse.age >= pulse.style.seconds) pulse.active = false;
}

}  // namespace chromance
