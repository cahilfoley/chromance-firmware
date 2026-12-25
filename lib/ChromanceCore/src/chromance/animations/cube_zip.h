#pragma once

#include "chromance/animation.h"
#include "chromance/cubes.h"
#include "chromance/strip_graph.h"

namespace chromance {

/// A cube collapses into its middle, zips along the strips as a spark, and draws itself again somewhere else.
class CubeZip : public Animation {
 public:
  struct Config {
    const Color* colors;  ///< To take turns with. None means the whole rainbow.
    int colorCount;
  };

  explicit CubeZip(const Config& config) : config_(config) {}

  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

  /// The corner node of the cube being drawn, or about to be.
  int target() const { return to_.corner; }

 protected:
  static constexpr int kLongestPath = 8;
  static constexpr int kRemembered = 4;

  Color nextColor();
  int pickCorner(Stage& stage);
  /// Pick the next cube, and the way there along the strips.
  void aim(Stage& stage);
  float zipSeconds() const;
  float openStart() const;
  /// How far along the path the spark is, in strips.
  float headAt(float clock) const;

  const Config config_;
  CubeShape from_;
  CubeShape to_;
  std::array<CubeShape::Edge, kLongestPath> path_{};  ///< Strips from one cube's middle to the other's.
  int pathLength_ = 0;
  std::array<int8_t, kRemembered> recent_{};  ///< Corners of the latest cubes, which have to wait their turn.
  int visits_ = 0;
  DistanceField toTarget_;
  Color fromColor_;
  Color toColor_;
  float hue_ = 0.0f;
  int colorIndex_ = 0;
  float clock_ = 0.0f;  ///< Seconds since the cube began to collapse.
};

extern const CubeZip::Config kRainbowZip;
extern const CubeZip::Config kChristmasZip;

}  // namespace chromance
