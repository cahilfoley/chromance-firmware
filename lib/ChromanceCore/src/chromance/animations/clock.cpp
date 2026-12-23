#include "chromance/animations/clock.h"

#include <algorithm>

#include "chromance/strip_graph.h"

namespace chromance {
namespace {

constexpr float kLoopPitches = static_cast<float>(Clock::kHours * kPitchesPerStrip);

}  // namespace

void Clock::start(Stage& stage) {
  const Layout& layout = stage.layout;
  for (int hour = 0; hour < kHours; hour++) {
    // Even hours are one strip from the hub and odd ones sqrt(3), at the far corner of a face.
    const float radius = hour % 2 == 0 ? 1.0f : 1.7320508f;
    const float bearing = static_cast<float>(hour) / static_cast<float>(kHours);
    const Point hub = layout.nodes[kHubNode].position;
    const Point target = {hub.x + radius * sinTurns(bearing), hub.y - radius * sinTurns(bearing + 0.25f)};
    float closest = 1e6f;
    for (int n = 0; n < kNodeCount; n++) {
      const Point p = layout.nodes[n].position;
      const float distance = std::hypot(p.x - target.x, p.y - target.y);
      if (distance < closest) {
        closest = distance;
        hourNodes_[hour] = static_cast<uint8_t>(n);
      }
    }
  }
  for (int hour = 0; hour < kHours; hour++) {
    const int next = hourNodes_[(hour + 1) % kHours];
    loopStrips_[hour] = 0;
    for (const int8_t s : layout.nodes[hourNodes_[hour]].strips) {
      if (s != Node::kNoStrip && otherEnd(layout.strips[s], hourNodes_[hour]) == next) loopStrips_[hour] = s;
    }
  }
}

void Clock::drawSpoke(const Layout& layout, Frame& frame, int evenHour) const {
  const auto direction = static_cast<Direction>(evenHour / 2);
  const Strip& strip = layout.strips[layout.nodes[kHubNode].strip(direction)];
  for (int i = 0; i < kLedsPerStrip; i++) frame[ledFrom(strip, kHubNode, i)] = Color(1.0f, 0.55f, 0.05f);
}

void Clock::render(Stage& stage, Frame& frame, float dt) {
  const Layout& layout = stage.layout;
  frame.clear();

  if (stage.secondsOfDay < 0.0f) {
    breath_ = fract(breath_ + dt * 0.4f);
    const float level = 0.35f + 0.25f * sinTurns(breath_);
    for (const int8_t s : layout.nodes[kHubNode].strips) {
      if (s == Node::kNoStrip) continue;
      for (int i = 0; i < 3; i++) frame[ledFrom(layout.strips[s], kHubNode, i)] = Color(1.0f, 0.55f, 0.05f) * level;
    }
    return;
  }

  const int seconds = static_cast<int>(stage.secondsOfDay);
  const int hour = (seconds / 3600) % kHours;
  const float minutePosition = fract(stage.secondsOfDay / 3600.0f) * kLoopPitches;
  const float secondPosition = fract(stage.secondsOfDay / 60.0f) * kLoopPitches;

  if (hour % 2 == 0) {
    drawSpoke(layout, frame, hour);
  } else {
    drawSpoke(layout, frame, hour - 1);
    drawSpoke(layout, frame, (hour + 1) % kHours);
  }

  for (int h = 0; h < kHours; h++) {
    const Strip& strip = layout.strips[loopStrips_[h]];
    for (int i = 0; i < kLedsPerStrip; i++) {
      const float position = static_cast<float>(h * kPitchesPerStrip + i + 1);
      const int led = ledFrom(strip, hourNodes_[h], i);

      // Faint marks at the hours, then the filled part of the hour with a brighter tip.
      const bool mark = i == 0 || i == kLedsPerStrip - 1;
      Color color = Color(0.42f, 0.42f, 0.5f) * (mark ? 1.0f : 0.0f);
      const float filled = clamp01(minutePosition - position + 1.0f);
      const float tip = clamp01(1.0f - std::fabs(minutePosition - position) / 2.0f);
      if (filled > 0.0f) color = mix(color, mix(Color(0.0f, 0.3f, 0.8f), Color(0.3f, 0.9f, 1.0f), tip), filled);
      frame[led] = color;

      float gap = std::fabs(secondPosition - position);
      gap = std::min(gap, kLoopPitches - gap);
      frame.add(led, Color(0.8f, 0.8f, 0.8f) * clamp01(1.0f - gap));
    }
  }
}

}  // namespace chromance
