#pragma once

#include <array>
#include <cstdint>

#include "chromance/animation.h"
#include "chromance/cubes.h"
#include "chromance/strip_graph.h"

namespace chromance {

/// Find the shortest way between two nodes along the strips, choosing at random where there are several. Fills in the strips,
/// each with the node it is entered from, and returns how many there are.
int randomWay(Stage& stage, int from, int to, CubeShape::Edge* path, int limit);

/// Goes from cube to cube around the wall, giving each its own colour. For animations that move a cube about.
class CubeTour {
 public:
  struct Config {
    const Color* colors;  ///< To take turns with. None means the whole rainbow.
    int colorCount;
  };

  explicit CubeTour(const Config& config) : config_(config) {}

  /// Pick the first cube.
  void start(Stage& stage);
  /// What was the next cube becomes the current one, and another is picked.
  void next(Stage& stage);

  CubeShape from;
  CubeShape to;
  Color fromColor;
  Color toColor;

 private:
  static constexpr int kRemembered = 4;

  Color nextColor();
  int pickCorner(Stage& stage);

  const Config config_;
  std::array<int8_t, kRemembered> recent_{};  ///< Corners of the latest cubes, which have to wait their turn.
  int visits_ = 0;
  float hue_ = 0.0f;
  int colorIndex_ = 0;
};

extern const CubeTour::Config kRainbowTour;
extern const CubeTour::Config kChristmasTour;

}  // namespace chromance
