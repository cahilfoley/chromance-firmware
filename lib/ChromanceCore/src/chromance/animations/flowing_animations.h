#pragma once

#include <array>

#include "chromance/animation.h"

namespace chromance {

/// Flames lick up from the bottom of the wall, and embers rise from them.
class Campfire : public Animation {
 public:
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  struct Ember {
    Point position;
    float age = 1000.0f;
    float sway = 0.0f;
  };
  std::array<float, 4> drift_{};  ///< Turns.
  std::array<Ember, 7> embers_;
  float untilEmber_ = 1.0f;
};

/// Curtains of northern lights wander across a dark sky.
class Aurora : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kCurtains = 3;
  std::array<std::array<float, 4>, kCurtains> drift_{};  ///< Turns.
};

/// Warm blobs rise, sink and melt into each other.
class LavaLamp : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  struct Blob {
    float climb = 0.0f;  ///< Turns.
    float sway = 0.0f;   ///< Turns.
  };
  std::array<Blob, 6> blobs_;
  float hue_ = 0.0f;
};

/// The wall is a tank of water that someone keeps knocking.
class WavePool : public Animation {
 public:
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kColumns = 25;
  std::array<float, kColumns> height_{};  ///< Of the surface above its resting place, from left to right.
  std::array<float, kColumns> speed_{};
  std::array<float, kColumns> foam_{};
  float tilt_ = 0.0f;
  float tiltSpeed_ = 0.0f;
  float untilKnock_ = 0.5f;
  float leftover_ = 0.0f;  ///< Seconds not yet simulated.
  std::array<float, 2> shimmer_{};
};

}  // namespace chromance
