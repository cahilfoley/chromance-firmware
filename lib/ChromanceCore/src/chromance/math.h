#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>

namespace chromance {

// Angles are measured in turns (1.0 = full circle) throughout, so wrapping is just "drop the integer part".

constexpr float kPi = 3.14159265358979f;

constexpr float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

constexpr float lerp(float a, float b, float t) { return a + (b - a) * t; }

/// Ease from 0 to 1 as t does, starting and stopping gently.
constexpr float smooth(float t) {
  t = clamp01(t);
  return t * t * (3.0f - 2.0f * t);
}

/// Square root of a positive number, accurate to 0.001%. For code that runs once per LED: the library version is two
/// functions in flash, and when they happen to compete with other code for the ESP32's cache, every call reads slow flash.
inline float fastSqrt(float v) {
  if (v <= 0.0f) return 0.0f;
  uint32_t bits;
  std::memcpy(&bits, &v, sizeof(bits));
  bits = 0x5F375A86u - (bits >> 1);  // a rough guess at 1 / sqrt(v), then two rounds of Newton's method
  float inverse;
  std::memcpy(&inverse, &bits, sizeof(inverse));
  const float half = 0.5f * v;
  inverse *= 1.5f - half * inverse * inverse;
  inverse *= 1.5f - half * inverse * inverse;
  return v * inverse;
}

/// Ease from 0 to 1 so that the *light* rises smoothly: the square root cancels the squaring in Renderer. For the moving
/// edge of something on a dark background. Spread it over about three LEDs or more, or it will hop from LED to LED.
inline float glide(float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;  // most LEDs are not on an edge, and square roots are slow
  return t * fastSqrt(3.0f - 2.0f * t);
}

/// std::floor() for values that fit in an int. The ESP32 compiler turns the standard one into a slow library call.
constexpr float fastFloor(float v) {
  const float truncated = static_cast<float>(static_cast<int>(v));
  return truncated > v ? truncated - 1.0f : truncated;
}

constexpr float fract(float v) { return v - fastFloor(v); }

/// 2 to the power v, accurate to 0.3%, for the falling curves of trails and glows. Use where it runs once per LED.
inline float fastExp2(float v) {
  if (v < -100.0f) return 0.0f;
  const float whole = fastFloor(v);
  const float t = v - whole;
  return std::ldexp(1.0f + t * (0.6565f + 0.3435f * t), static_cast<int>(whole));
}

/// sin() of an angle in turns, accurate to about 0.001. Several times cheaper than sinf().
inline float sinTurns(float turns) {
  const float t = turns - fastFloor(turns + 0.5f);      // [-0.5, 0.5)
  const float y = 8.0f * t - 16.0f * t * std::fabs(t);  // parabola through the zeros and peaks
  return 0.225f * (y * std::fabs(y) - y) + y;           // correction term
}

}  // namespace chromance
