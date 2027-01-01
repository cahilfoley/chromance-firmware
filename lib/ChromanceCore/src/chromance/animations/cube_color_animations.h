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
  Dance dance() const override { return Dance::Itself; }

 private:
  struct Tile {
    int color = 0;
    int lastColor = 0;
    float age = 10.0f;  ///< Seconds since it changed.
  };

  void beat(Stage& stage);

  std::optional<SolidCubeWall> wall_;
  std::array<Tile, SolidCubeWall::kCubeCount> tiles_;
  BeatClock clock_;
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

/// Lit edges swing round the outlines of three cubes together, one way and then the other, easing out so slowly that they
/// never quite stop.
class CubeSwing : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kCubes = 3;
  static constexpr int kOutlineLeds = 6 * kLedsPerStrip;

  struct Outline {
    std::array<int16_t, kOutlineLeds> leds{};
    std::array<float, kOutlineLeds> along{};  ///< Edges clockwise from the top.
  };

  std::array<Outline, kCubes> outlines_;
  float clock_ = 0.0f;   ///< Seconds since it last changed direction.
  bool forwards_ = true;
  float turned_ = 0.0f;  ///< Edges clockwise.
  float speed_ = 0.0f;   ///< Edges per second.
  float hue_ = 0.0f;
};

}  // namespace chromance
