#pragma once

#include "chromance/animation.h"

namespace chromance {

/// A rainbow that scrolls across, down, outwards, or around the hub. Each start moves on to the next style.
class RainbowWave : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  int style_ = 0;
  float phase_ = 0.0f;
};

/// Red and green bands scrolling sideways.
class FestiveWave : public Animation {
 public:
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  float phase_ = 0.0f;
};

/// The whole wall in one slowly changing colour.
class FlatRainbow : public Animation {
 public:
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  float hue_ = 0.0f;
};

}  // namespace chromance
