#pragma once

/// Pictures drawn along the strips.

#include <algorithm>

#include "chromance/frame.h"
#include "chromance/layout.h"

namespace chromance {

/// Marks the end of a path, which is a list of nodes that are joined by strips. See layout.h for where the nodes are.
constexpr int8_t kPathEnd = -1;

/// Take the brighter of two colours, channel by channel.
inline void brighten(Color& pixel, const Color& c) {
  pixel = {std::max(pixel.r, c.r), std::max(pixel.g, c.g), std::max(pixel.b, c.b)};
}

/// Light all the strips of a path.
void drawPath(const Layout& layout, Frame& frame, const int8_t* path, const Color& color);

/// A numeral from 0 to 9, in the middle of the wall.
void drawNumeral(const Layout& layout, Frame& frame, int numeral, const Color& color);

/// The same, but in front of what is there, which it hides by `amount` from 0 to 1.
void coverWithNumeral(const Layout& layout, Frame& frame, int numeral, const Color& color, float amount);

}  // namespace chromance
