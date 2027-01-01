#pragma once

#include "chromance/animation.h"
#include "chromance/strip_graph.h"

namespace chromance {

/// A pulse that splits down every strip at every junction, with a spark where two fronts run into each other.
class Shockwave : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;
  Dance dance() const override { return Dance::Itself; }

 private:
  static constexpr int kMaxWaves = 3;

  struct Wave {
    DistanceField distance;
    std::array<bool, kNodeCount> collision{};
    Color color;
    float radius = 0.0f;
    bool active = false;
  };

  void launch(Stage& stage);
  static void draw(const Layout& layout, const Wave& wave, Frame& frame);

  std::array<Wave, kMaxWaves> waves_;
  BeatClock clock_;
  int beats_ = 0;
  int launches_ = 0;
  int lastNode_ = -1;
};

/// The frame draws itself, strip by strip, like current finding its way through a circuit. Then it undraws.
class Circuit : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  void route(Stage& stage, int source);

  DistanceField distance_;
  float clock_ = 0.0f;
  float hue_ = 0.5f;
};

}  // namespace chromance
