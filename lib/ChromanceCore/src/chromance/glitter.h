#pragma once

#include <array>

#include "chromance/frame.h"
#include "chromance/random.h"

namespace chromance {

/// Specks of pale gold that flare up all over the wall and die away.
class Glitter {
 public:
  void render(Random& random, Frame& frame, float dt, float perSecond);

 private:
  std::array<float, kLedCount> specks_{};
};

/// Dim a very bright frame, to keep below what the wall has always used. Cube Stack and Union Jack take 9 to 10 A.
void limitPower(Frame& frame);

}  // namespace chromance
