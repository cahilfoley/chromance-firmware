#pragma once

#include <array>

#include "chromance/animation.h"
#include "chromance/strip_graph.h"

namespace chromance {

/// Shapes made of separate particles, which let go, flow away and gather into the next shape.
class ParticleShapes : public Animation {
 public:
  enum class Flow : uint8_t {
    Shoal,        ///< They run along the strips.
    Murmuration,  ///< They fly as one flock, across the gaps, and only show where they pass a strip.
  };

  explicit ParticleShapes(Flow flow) : flow_(flow) {}

  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kParticles = 110;
  static constexpr int kColumns = 24;
  static constexpr int kRows = 19;

  static constexpr int8_t kUndecided = -1;

  /// A place on a strip: how far it is from the strip's top node, in strips.
  struct Place {
    int8_t strip = 0;
    float down = 0.0f;
  };
  struct Particle {
    Point position;
    Point from;        ///< Murmuration: where it took off.
    Point inFlock;     ///< Murmuration: its place in the flock.
    Place at;          ///< Shoal: where it is.
    Place target;
    int8_t heading = kUndecided;  ///< Shoal: the node it is on its way to.
    float delay = 0.0f;
    float speed = 0.0f;
    float shade = 0.0f;  ///< From -1 to 1. No two look quite the same.
    float phase = 0.0f;
    float arrived = 0.0f;  ///< 0 to 1, for the colour.
    float haste = 0.0f;    ///< 0 at rest to 1 at full speed.
  };

  void sortLeds(const Layout& layout);
  void nextShape(Stage& stage);
  static Point pointAt(const Layout& layout, const Place& place);
  float stepsBetween(const Layout& layout, const Place& a, const Place& b) const;
  void swim(Stage& stage, Particle& particle, float dt);
  void fly(const Layout& layout, Particle& particle) const;
  void drawDot(const Layout& layout, Frame& frame, const Point& position, float radius, const Color& light) const;

  const Flow flow_;
  std::array<Particle, kParticles> particles_{};
  std::array<std::array<uint8_t, kNodeCount>, kNodeCount> steps_{};  ///< Strips between every two nodes.
  std::array<int16_t, kLedCount> leds_{};                            ///< Sorted by the square of the wall they are in.
  std::array<int16_t, kColumns * kRows + 1> firstLed_{};
  int shape_ = -1;
  int lastShape_ = -1;
  float clock_ = 0.0f;
  float turn_ = 1.0f;     ///< Which way the flock wheels round.
  Point flockVia_;        ///< Where the flock's way across bends.
};

}  // namespace chromance
