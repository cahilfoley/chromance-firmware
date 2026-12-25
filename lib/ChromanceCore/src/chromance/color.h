#pragma once

#include <cmath>
#include <cstdint>

#include "chromance/math.h"

namespace chromance {

/// The light one LED gives off, where 65535 is a channel's full output. Unlike Color this is linear: twice the number is
/// twice the light. The LEDs can show about 13 bits of it (see apa102.h), so 8 would make slow, dim fades step.
struct Light {
  uint16_t r = 0;
  uint16_t g = 0;
  uint16_t b = 0;

  constexpr bool operator==(const Light& o) const { return r == o.r && g == o.g && b == o.b; }
  constexpr bool operator!=(const Light& o) const { return !(*this == o); }
};

/// Working colour used by animations. 1.0 is full drive on a channel. The scale is perceptual: Renderer squares it to get
/// Light, so 0.5 looks about half as bright but is a quarter of the light.
///
/// Floats matter here: long fades in 8 bits lose at least one whole step per frame, so their length depended on the
/// frame rate. The ESP32 has a single-precision FPU, so this is cheap as long as nobody writes a `double` literal.
struct Color {
  float r = 0.0f;
  float g = 0.0f;
  float b = 0.0f;

  constexpr Color() = default;
  constexpr Color(float red, float green, float blue) : r(red), g(green), b(blue) {}

  /// Build from familiar 0-255 components.
  static constexpr Color rgb(int red, int green, int blue) {
    return {static_cast<float>(red) / 255.0f, static_cast<float>(green) / 255.0f, static_cast<float>(blue) / 255.0f};
  }

  constexpr Color operator*(float s) const { return {r * s, g * s, b * s}; }
  constexpr Color operator+(const Color& o) const { return {r + o.r, g + o.g, b + o.b}; }
  constexpr Color& operator*=(float s) {
    r *= s;
    g *= s;
    b *= s;
    return *this;
  }
};

constexpr Color mix(const Color& a, const Color& b, float t) {
  return {lerp(a.r, b.r, t), lerp(a.g, b.g, t), lerp(a.b, b.b, t)};
}

/// Like mix(), but even in light instead of in Color's perceptual scale. Use it where an edge moves over the LEDs: halfway
/// is then half the light, so the edge glides. With mix() each LED would seem to start late and then rush.
inline Color mixLight(const Color& a, const Color& b, float t) {
  if (t <= 0.0f) return a;
  if (t >= 1.0f) return b;
  return {std::sqrt(lerp(a.r * a.r, b.r * b.r, t)), std::sqrt(lerp(a.g * a.g, b.g * b.g, t)),
          std::sqrt(lerp(a.b * a.b, b.b * b.b, t))};
}

/// Fully saturated colour for a hue in turns (any value; it wraps). Follows FastLED's "rainbow" hue spacing, which
/// gives yellow and orange a fairer share of the wheel than plain HSV does.
Color rainbow(float hueTurns);

}  // namespace chromance
