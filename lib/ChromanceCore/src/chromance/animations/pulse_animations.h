#pragma once

#include "chromance/animation.h"
#include "chromance/pulses.h"

namespace chromance {

/// Shared behaviour: pulses with fading trails, launched at a regular interval.
class PulseAnimation : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) final;

 protected:
  explicit PulseAnimation(float launchInterval) : launchInterval_(launchInterval) {}

  /// Launch the next set of pulses. `count` goes up by one each time and never goes negative.
  virtual void launch(Stage& stage, PulseField& pulses, int count) = 0;

 private:
  const float launchInterval_;
  float untilLaunch_ = 0.0f;
  int launchCount_ = 0;
  PulseField pulses_;
};

/// Bursts from random nodes that wander across the wall.
class WanderingPulses : public PulseAnimation {
 public:
  struct Config {
    const Color* colors;
    int colorCount;
    float interval;
    float seconds;
    float minStrips;
    float maxStrips;
    bool mixed;  ///< Every burst uses all the colours side by side, instead of one colour per burst.
  };

  explicit WanderingPulses(const Config& config) : PulseAnimation(config.interval), config_(config) {}

 protected:
  void launch(Stage& stage, PulseField& pulses, int count) override;

 private:
  const Config config_;
  int lastNode_ = -1;
};

/// Picks an apparent cube and traces its three visible faces.
class CubePulses : public PulseAnimation {
 public:
  CubePulses() : PulseAnimation(2.0f) {}

 protected:
  void launch(Stage& stage, PulseField& pulses, int count) override;

 private:
  int lastCube_ = -1;
};

/// Six colours leave the hub together and trace the six-petalled star around it.
class StarburstPulses : public PulseAnimation {
 public:
  StarburstPulses() : PulseAnimation(2.0f) {}

 protected:
  void launch(Stage& stage, PulseField& pulses, int count) override;
};

extern const WanderingPulses::Config kRandomPulses;
extern const WanderingPulses::Config kCandyCanePulses;
extern const WanderingPulses::Config kGreenAndGold;
extern const WanderingPulses::Config kSpookyPulses;

}  // namespace chromance
