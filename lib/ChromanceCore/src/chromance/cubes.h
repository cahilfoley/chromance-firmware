#pragma once

/// The cubes that the eye sees in the wall.

#include <array>
#include <cstdint>

#include "chromance/layout.h"

namespace chromance {

/// One cube seen corner-on: three inner edges that meet at its near corner, and a hexagonal outline of six.
struct CubeShape {
  struct Edge {
    int8_t strip;
    int8_t from;  ///< The end nearer to the corner, following the edges.
  };
  int8_t corner = 0;
  std::array<Edge, 3> inner{};
  std::array<Edge, 6> outline{};
};

/// The cube around a node, which must be one of Layout::cubeCorners.
CubeShape cubeAt(const Layout& layout, int corner);

/// The wall read as solid cubes that don't overlap: three in the top row and two hanging below them. The two strips at
/// the very bottom belong to none, so they count as a sixth, unfinished one. Neighbouring cubes share an edge.
struct SolidCubeWall {
  static constexpr int kCubeCount = 6;
  static constexpr int8_t kNoCube = -1;

  struct Side {
    int8_t cube = kNoCube;
    bool inner = false;          ///< One of the three edges that meet at the near corner.
    float bearing = 0.0f;        ///< Bearing of the strip's top end from the middle of the cube, in turns.
    float bearingChange = 0.0f;  ///< Add this to get to the bottom end.
  };

  explicit SolidCubeWall(const Layout& layout);

  /// The one or two cubes each strip belongs to. The first is always there.
  std::array<std::array<Side, 2>, kStripCount> sides;
  /// The nodes in the middle of the cubes, from the bottom of the wall to the top.
  std::array<uint8_t, kCubeCount> middles;
};

}  // namespace chromance
