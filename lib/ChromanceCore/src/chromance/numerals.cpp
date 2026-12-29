#include "chromance/numerals.h"

#include "chromance/strip_graph.h"

namespace chromance {
namespace {

/// An 8 is the two hexagons above and below
/// the hub, and the others are parts of it. Those with a long straight side bulge outwards, where the strips are.
constexpr int kLongestPath = 14;
constexpr int8_t kDigits[10][kLongestPath] = {
    {1, 5, 12, 16, 18, 23, 24, 22, 17, 14, 11, 4, 1, kPathEnd},  // 0
    {8, 15, 20, kPathEnd},
    {5, 1, 4, 11, 15, 18, 23, 24, 22, kPathEnd},
    {5, 1, 4, 11, 15, 17, 22, 24, 23, kPathEnd},
    {5, 12, 15, 11, 4, 11, 14, 17, 22, kPathEnd},
    {4, 1, 5, 12, 15, 17, 22, 24, 23, kPathEnd},
    {4, 1, 5, 12, 16, 18, 23, 24, 22, 17, 15, 18, kPathEnd},
    {5, 1, 4, 11, 15, 20, kPathEnd},
    {15, 12, 5, 1, 4, 11, 15, 18, 23, 24, 22, 17, 15, kPathEnd},
    {15, 12, 5, 1, 4, 11, 15, 11, 14, 17, 22, 24, 23, kPathEnd},
};

}  // namespace

void drawPath(const Layout& layout, Frame& frame, const int8_t* path, const Color& color) {
  for (; path[1] != kPathEnd; path++) {
    const Strip& strip = layout.strips[stripBetween(layout, path[0], path[1])];
    for (int i = 0; i < kLedsPerStrip; i++) brighten(frame[strip.ledFromTop(i)], color);
  }
}

void drawNumeral(const Layout& layout, Frame& frame, int numeral, const Color& color) {
  drawPath(layout, frame, kDigits[numeral], color);
}

}  // namespace chromance
