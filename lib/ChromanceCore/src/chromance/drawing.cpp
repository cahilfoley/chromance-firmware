#include "chromance/drawing.h"

#include <algorithm>
#include <cmath>

#include "chromance/math.h"

namespace chromance {

void Drawing::paint(const Layout& layout, const Stroke& stroke) {
  constexpr float kSoftness = 0.14f;  // about two LEDs
  const float dx = stroke.to.x - stroke.from.x;
  const float dy = stroke.to.y - stroke.from.y;
  const float squared = dx * dx + dy * dy;
  const float perSquared = squared > 0.0f ? 1.0f / squared : 0.0f;

  std::array<float, kLedCount> distances;  // squared
  float nearest = 1e9f;
  for (int i = 0; i < kLedCount; i++) {
    const Point p = layout.leds[i].position;
    const float along = clamp01(((p.x - stroke.from.x) * dx + (p.y - stroke.from.y) * dy) * perSquared);
    const float x = p.x - stroke.from.x - along * dx;
    const float y = p.y - stroke.from.y - along * dy;
    distances[i] = x * x + y * y;
    nearest = std::min(nearest, distances[i]);
  }

  // The gaps between the strips are wide. A small brush that misses them all reaches for the closest LEDs instead, so that
  // every touch does something.
  const float radius = std::max(stroke.radius, fastSqrt(nearest) + 0.05f);
  const float outer = radius + 0.5f * kSoftness;
  for (int i = 0; i < kLedCount; i++) {
    if (distances[i] >= outer * outer) continue;
    paint_[i] = mixLight(paint_[i], stroke.color, (outer - fastSqrt(distances[i])) * (1.0f / kSoftness));
  }
}

void Drawing::advance(float dt) {
  constexpr float kHalfLifeSeconds = 1.6f;
  if (!fading_) return;
  const float keep = std::exp2(-dt / kHalfLifeSeconds);
  for (int i = 0; i < kLedCount; i++) {
    Color& c = paint_[i];
    c *= keep;
    if (std::max({c.r, c.g, c.b}) < 0.01f) c = Color{};
  }
}

void Drawing::save(Saved& bytes) const {
  const auto toByte = [](float v) { return static_cast<uint8_t>(clamp01(v) * 255.0f + 0.5f); };
  bytes[0] = fading_;
  for (int i = 0; i < kLedCount; i++) {
    bytes[1 + 3 * i] = toByte(paint_[i].r);
    bytes[2 + 3 * i] = toByte(paint_[i].g);
    bytes[3 + 3 * i] = toByte(paint_[i].b);
  }
}

void Drawing::load(const Saved& bytes) {
  fading_ = bytes[0] != 0;
  for (int i = 0; i < kLedCount; i++) paint_[i] = Color::rgb(bytes[1 + 3 * i], bytes[2 + 3 * i], bytes[3 + 3 * i]);
}

bool readCommand(const uint8_t* message, size_t size, size_t& position, DrawCommand& command) {
  constexpr size_t kPaintBytes = 13;
  if (position >= size) return false;
  const uint8_t* in = message + position;
  const size_t left = size - position;
  // Anyone on the network can send anything, so keep the numbers sensible.
  const auto coordinate = [in](size_t at) {
    const auto raw = static_cast<int16_t>(static_cast<uint16_t>(in[at] | in[at + 1] << 8));
    return std::min(std::max(static_cast<float>(raw) * 0.001f, -5.0f), 5.0f);
  };

  command = DrawCommand{};
  command.type = static_cast<DrawCommand::Type>(in[0]);
  switch (command.type) {
    case DrawCommand::Type::Paint:
      if (left < kPaintBytes) return false;
      command.stroke.color = Color::rgb(in[1], in[2], in[3]);
      command.stroke.radius = std::max(static_cast<float>(in[4]) * 0.01f, 0.05f);
      command.stroke.from = {coordinate(5), coordinate(7)};
      command.stroke.to = {coordinate(9), coordinate(11)};
      position += kPaintBytes;
      return true;
    case DrawCommand::Type::SetFading:
      if (left < 2) return false;
      command.fading = in[1] != 0;
      position += 2;
      return true;
    case DrawCommand::Type::Clear:
    case DrawCommand::Type::Finish:
      position += 1;
      return true;
  }
  return false;
}

}  // namespace chromance
