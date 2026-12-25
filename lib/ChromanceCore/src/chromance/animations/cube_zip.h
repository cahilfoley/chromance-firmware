#pragma once

#include "chromance/animation.h"
#include "chromance/cubes.h"
#include "chromance/strip_graph.h"

namespace chromance {

/// A cube collapses into its middle, zips along the strips as a spark, and draws itself again somewhere else.
class CubeZip : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kLongestPath = 8;

  /// Pick the next cube, and the way there along the strips.
  void aim(Stage& stage);

  CubeShape from_;
  CubeShape to_;
  std::array<CubeShape::Edge, kLongestPath> path_{};  ///< Strips from one cube's middle to the other's.
  int pathLength_ = 0;
  DistanceField toTarget_;
  Color fromColor_;
  Color toColor_;
  float hue_ = 0.0f;
  float clock_ = 0.0f;  ///< Seconds since the cube began to collapse.
};

}  // namespace chromance
