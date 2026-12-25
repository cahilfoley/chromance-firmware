#pragma once

#include <optional>

#include "chromance/animation.h"
#include "chromance/cubes.h"

namespace chromance {

/// Cubes fill with colour one at a time, from the bottom of the wall up. Then light sweeps over the stack and it drains.
class CubeStack : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  std::optional<SolidCubeWall> wall_;
  float clock_ = 0.0f;
  float hue_ = 0.0f;
};

/// Every cube has its own colour, and a few of them change at once on a steady beat.
class CubeDisco : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  struct Tile {
    int color = 0;
    int lastColor = 0;
    float age = 10.0f;  ///< Seconds since it changed.
  };

  void beat(Stage& stage);

  std::optional<SolidCubeWall> wall_;
  std::array<Tile, SolidCubeWall::kCubeCount> tiles_;
  float untilBeat_ = 0.0f;
};

/// A beam of light turns inside every cube, so they all seem to spin.
class CubeSpin : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  std::optional<SolidCubeWall> wall_;
  float turn_ = 0.0f;
  float hue_ = 0.0f;
};

/// The outlines of three separate cubes swing round one way, overshoot, settle and swing back, like toys on a twisted
/// string.
class CubeSwing : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kCubes = 3;
  static constexpr int kOutlineLeds = 6 * kLedsPerStrip;

  struct Outline {
    std::array<int16_t, kOutlineLeds> leds{};
    std::array<float, kOutlineLeds> bearings{};
  };

  std::array<Outline, kCubes> outlines_;
  float clock_ = 0.0f;
  float hue_ = 0.0f;
};

}  // namespace chromance
