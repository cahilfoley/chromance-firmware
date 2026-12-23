#pragma once

#include "chromance/animation.h"
#include "chromance/strip_graph.h"

namespace chromance {

/// Makes the cubes look solid. A lamp circles the wall, lighting each of the three strip directions in turn, while near
/// and far slowly trade places, so the cubes turn inside out.
class SolidCubes : public Animation {
 public:
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  float lamp_ = 0.0f;
  float flip_ = 0.25f;
  float hue_ = 0.08f;
};

/// One glowing cube that rolls over to a neighbour, pivoting on the edge they share.
class CubeHop : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  struct Cube {
    std::array<float, kStripCount> level{};  ///< 0 for strips that aren't part of the cube.
  };

  static Cube buildCube(const Layout& layout, int corner);
  void hop(Stage& stage);

  int corner_ = 0;
  int previousCorner_ = -1;
  Cube cube_;
  Cube previousCube_;
  Color color_;
  Color previousColor_;
  DistanceField fromEdge_;  ///< Distance from the shared edge.
  float clock_ = 0.0f;
  float hue_ = 0.0f;
};

}  // namespace chromance
