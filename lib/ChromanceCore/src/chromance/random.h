#pragma once

#include <cstdint>

namespace chromance {

/// Small, fast xorshift32 generator. Seeded by the host: from the hardware RNG on the ESP32, fixed in tests.
class Random {
 public:
  explicit Random(uint32_t seed) : state_(seed != 0 ? seed : 0x9E3779B9u) {}

  uint32_t next() {
    state_ ^= state_ << 13;
    state_ ^= state_ >> 17;
    state_ ^= state_ << 5;
    return state_;
  }

  /// Uniform integer in [0, bound).
  int below(int bound) {
    return static_cast<int>((static_cast<uint64_t>(next()) * static_cast<uint32_t>(bound)) >> 32);
  }

  /// Uniform float in [low, high).
  float between(float low, float high) {
    return low + (high - low) * (static_cast<float>(next() >> 8) * (1.0f / 16777216.0f));
  }

  bool coinFlip() { return (next() >> 31) != 0; }

 private:
  uint32_t state_;
};

}  // namespace chromance
