#pragma once

#include "chromance/animation.h"
#include "chromance/cube_tour.h"

namespace chromance {

/// A cube collapses into its middle, zips along the strips as a spark, and draws itself again somewhere else.
class CubeZip : public Animation {
 public:
  explicit CubeZip(const CubeTour::Config& config) : tour_(config) {}

  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

  /// The corner node of the cube being drawn, or about to be.
  int target() const { return tour_.to.corner; }

 private:
  static constexpr int kLongestPath = 8;

  float zipSeconds() const;
  float openStart() const;
  /// How far along the path the spark is, in strips.
  float headAt(float clock) const;

  CubeTour tour_;
  std::array<CubeShape::Edge, kLongestPath> path_{};  ///< Strips from one cube's middle to the other's.
  int pathLength_ = 0;
  float clock_ = 0.0f;  ///< Seconds since the cube began to collapse.
};

}  // namespace chromance
