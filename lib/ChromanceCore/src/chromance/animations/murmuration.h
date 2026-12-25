#pragma once

#include <array>

#include "chromance/animation.h"

namespace chromance {

/// Shapes made of separate particles. They take off, fly across the wall as one flock and settle into the next shape. In the
/// gaps they can't be seen, and the eye fills in the rest.
class Murmuration : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kParticles = 110;
  static constexpr int kColumns = 24;
  static constexpr int kRows = 19;

  struct Particle {
    Point position;
    Point from;     ///< Where it took off.
    Point inFlock;  ///< Its place in the flock.
    Point target;   ///< Its place in the shape.
    float delay = 0.0f;
    float shade = 0.0f;  ///< From -1 to 1. No two look quite the same.
    float phase = 0.0f;
    float arrived = 0.0f;  ///< 0 to 1, for the colour.
    float haste = 0.0f;    ///< 0 at rest to 1 at full speed.
  };

  void sortLeds(const Layout& layout);
  void nextShape(Stage& stage);
  void fly(Particle& particle) const;
  void drawDot(const Layout& layout, Frame& frame, const Point& position, float radius, const Color& light) const;

  std::array<Particle, kParticles> particles_{};
  std::array<int16_t, kLedCount> leds_{};  ///< Sorted by the square of the wall they are in.
  std::array<int16_t, kColumns * kRows + 1> firstLed_{};
  int shape_ = -1;
  int lastShape_ = -1;
  float clock_ = 0.0f;
  float turn_ = 1.0f;     ///< Which way the flock wheels round.
  Point flockVia_;        ///< Where the flock's way across bends.
};

}  // namespace chromance
