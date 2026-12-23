#pragma once

#include <cmath>

namespace chromance {

// Angles are measured in turns (1.0 = full circle) throughout, so wrapping is just "drop the integer part".

constexpr float kPi = 3.14159265358979f;

constexpr float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

constexpr float lerp(float a, float b, float t) { return a + (b - a) * t; }

inline float fract(float v) { return v - std::floor(v); }

/// sin() of an angle in turns, accurate to about 0.001. Several times cheaper than sinf().
inline float sinTurns(float turns) {
  const float t = turns - std::floor(turns + 0.5f);     // [-0.5, 0.5)
  const float y = 8.0f * t - 16.0f * t * std::fabs(t);  // parabola through the zeros and peaks
  return 0.225f * (y * std::fabs(y) - y) + y;           // correction term
}

}  // namespace chromance
