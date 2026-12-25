#include "chromance/cubes.h"

#include <cmath>

#include "chromance/strip_graph.h"

namespace chromance {
namespace {

float bearingBetween(Point from, Point to) {
  return fract(std::atan2(to.x - from.x, from.y - to.y) / (2.0f * kPi));  // y points down
}

}  // namespace

CubeShape cubeAt(const Layout& layout, int corner) {
  CubeShape cube;
  cube.corner = static_cast<int8_t>(corner);
  int inner = 0;
  int outline = 0;
  for (int i = 0; i < kDirectionCount; i++) {
    const auto direction = static_cast<Direction>(i);
    const int8_t strip = layout.nodes[corner].strip(direction);
    if (strip == Node::kNoStrip) continue;
    const auto end = static_cast<int8_t>(otherEnd(layout.strips[strip], corner));
    cube.inner[inner++] = {strip, static_cast<int8_t>(corner)};
    // From the end of an inner edge, the outline bends back around the corner on both sides.
    for (const int turn : {-2, 2}) cube.outline[outline++] = {layout.nodes[end].strip(rotate(direction, turn)), end};
  }
  return cube;
}

SolidCubeWall::SolidCubeWall(const Layout& layout) : middles{20, 18, 17, 9, 8, 7} {
  const auto claim = [&](int strip, int cube, bool inner) {
    const Point middle = layout.nodes[middles[cube]].position;
    Side side;
    side.cube = static_cast<int8_t>(cube);
    side.inner = inner;
    if (inner) {
      side.bearing = bearingBetween(middle, layout.nodes[otherEnd(layout.strips[strip], middles[cube])].position);
    } else {
      side.bearing = bearingBetween(middle, layout.nodes[layout.strips[strip].topNode].position);
      const float end = bearingBetween(middle, layout.nodes[layout.strips[strip].bottomNode].position);
      side.bearingChange = fract(end - side.bearing + 0.5f) - 0.5f;
    }
    sides[strip][sides[strip][0].cube == kNoCube ? 0 : 1] = side;
  };

  for (int cube = 1; cube < kCubeCount; cube++) {
    const CubeShape shape = cubeAt(layout, middles[cube]);
    for (const auto& edge : shape.inner) claim(edge.strip, cube, true);
    for (const auto& edge : shape.outline) claim(edge.strip, cube, false);
  }
  for (int strip = 0; strip < kStripCount; strip++) {
    if (sides[strip][0].cube == kNoCube) claim(strip, 0, false);
  }
}

}  // namespace chromance
