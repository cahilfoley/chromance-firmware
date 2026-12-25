#include "chromance/cube_tour.h"

#include <algorithm>
#include <iterator>

#include "chromance/theme.h"

namespace chromance {

const CubeTour::Config kRainbowTour = {nullptr, 0};
const CubeTour::Config kChristmasTour = {palette::kChristmasCubes, static_cast<int>(std::size(palette::kChristmasCubes))};

int randomWay(Stage& stage, int from, int to, CubeShape::Edge* path, int limit) {
  const Layout& layout = stage.layout;
  DistanceField toTarget;
  toTarget.measure(layout, to);
  int length = 0;
  for (int node = from; node != to && length < limit;) {
    int options = 0;
    int8_t choice = 0;
    for (const int8_t strip : layout.nodes[node].strips) {
      if (strip == Node::kNoStrip) continue;
      if (toTarget.node(otherEnd(layout.strips[strip], node)) > toTarget.node(node) - 0.5f) continue;
      if (stage.random.below(++options) == 0) choice = strip;
    }
    path[length++] = {choice, static_cast<int8_t>(node)};
    node = otherEnd(layout.strips[choice], node);
  }
  return length;
}

Color CubeTour::nextColor() {
  if (config_.colorCount > 0) return config_.colors[colorIndex_++ % config_.colorCount];
  hue_ = fract(hue_ + 0.17f);
  return themedRainbow(hue_);
}

void CubeTour::start(Stage& stage) {
  hue_ = stage.random.between(0.0f, 1.0f);
  to = cubeAt(stage.layout, stage.layout.cubeCorners[stage.random.below(stage.layout.cubeCornerCount)]);
  from = to;
  recent_[0] = static_cast<int8_t>(to.corner);
  visits_ = 1;
  toColor = fromColor = nextColor();
}

void CubeTour::next(Stage& stage) {
  from = to;
  fromColor = toColor;
  toColor = nextColor();
  to = cubeAt(stage.layout, pickCorner(stage));
}

int CubeTour::pickCorner(Stage& stage) {
  // Long trips look best, but only a few cubes are far apart. Insisting on them would mean going back and forth between
  // the top corners, so they are only more likely, and the latest cubes are left out.
  constexpr int kLongTripWeight = 3;
  DistanceField fromHere;
  fromHere.measure(stage.layout, from.corner);
  int choice = from.corner;
  int total = 0;
  for (int c = 0; c < stage.layout.cubeCornerCount; c++) {
    const int corner = stage.layout.cubeCorners[c];
    const auto end = recent_.begin() + std::min(visits_, kRemembered);
    if (std::find(recent_.begin(), end, corner) != end) continue;
    const int weight = fromHere.node(corner) > 2.5f ? kLongTripWeight : 1;
    total += weight;
    if (stage.random.below(total) < weight) choice = corner;
  }
  recent_[visits_++ % kRemembered] = static_cast<int8_t>(choice);
  return choice;
}

}  // namespace chromance
