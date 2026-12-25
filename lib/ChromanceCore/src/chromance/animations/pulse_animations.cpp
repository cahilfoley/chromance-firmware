#include "chromance/animations/pulse_animations.h"

#include <iterator>

#include "chromance/theme.h"

namespace chromance {
namespace {

constexpr float kTrailHalfLife = 0.53f;

/// A face is a rhombus with four sides, so a pulse that covers four strips stops exactly where it began.
constexpr float kFacePerimeter = 4.0f;

}  // namespace

const WanderingPulses::Config kRandomPulses = {palette::kPulses, palette::kPulseCount, 2.0f, 3.0f, 5.0f, 6.7f, false};
const WanderingPulses::Config kCandyCanePulses = {
    palette::kCandyCane, static_cast<int>(std::size(palette::kCandyCane)), 1.5f, 2.5f, 4.9f, 6.3f, true};

const WanderingPulses::Config kGreenAndGold = {
    palette::kAustralia, static_cast<int>(std::size(palette::kAustralia)), 1.6f, 2.8f, 4.9f, 6.3f, true};
// Light from two pulses adds up, and orange and purple make a pinkish red. So one colour per burst, and each burst has all
// but gone before the next one leaves.
const WanderingPulses::Config kSpookyPulses = {
    palette::kHalloween, static_cast<int>(std::size(palette::kHalloween)), 2.5f, 2.8f, 4.9f, 6.3f, false};

void PulseAnimation::start(Stage&) {
  pulses_.clear();
  untilLaunch_ = 0.0f;
  launchCount_ = 0;
}

void PulseAnimation::render(Stage& stage, Frame& frame, float dt) {
  frame.fade(dt, kTrailHalfLife);

  untilLaunch_ -= dt;
  if (untilLaunch_ <= 0.0f) {
    untilLaunch_ += launchInterval_;
    launch(stage, pulses_, launchCount_);
    launchCount_ = (launchCount_ + 1) & 0x7FFF;
  }

  pulses_.advance(stage, frame, dt);
}

void WanderingPulses::launch(Stage& stage, PulseField& pulses, int count) {
  // Start somewhere with at least three ways out, and not where we just were.
  int node = 0;
  do {
    node = stage.random.below(kNodeCount);
  } while (node == lastNode_ || stage.layout.nodes[node].degree < 3);
  lastNode_ = node;

  PulseStyle style;
  style.seconds = config_.seconds;
  style.steering = Steering::Wander;
  int color = count;
  for (int i = 0; i < kDirectionCount; i++) {
    style.color = config_.colors[color % config_.colorCount];
    style.strips = stage.random.between(config_.minStrips, config_.maxStrips);
    // Only count the ways that exist, so that even a node with three ways out shows three colours.
    if (pulses.launch(stage.layout, node, static_cast<Direction>(i), style) && config_.mixed) color++;
  }
}

void CubePulses::launch(Stage& stage, PulseField& pulses, int count) {
  int cube = 0;
  do {
    cube = stage.random.below(stage.layout.cubeCornerCount);
  } while (cube == lastCube_);
  lastCube_ = cube;

  PulseStyle style;
  style.color = palette::kPulses[count % palette::kPulseCount];
  style.strips = kFacePerimeter;
  style.seconds = 2.0f;
  style.steering = stage.random.coinFlip() ? Steering::SharpLeft : Steering::SharpRight;
  pulses.burst(stage.layout, stage.layout.cubeCorners[cube], style);
}

void StarburstPulses::launch(Stage& stage, PulseField& pulses, int count) {
  PulseStyle style;
  style.strips = kFacePerimeter;
  style.seconds = 1.8f;
  style.steering = Steering::SharpRight;
  for (int i = 0; i < kDirectionCount; i++) {
    style.color = palette::kPulses[(count + i) % palette::kPulseCount];
    pulses.launch(stage.layout, kHubNode, static_cast<Direction>(i), style);
  }
}

}  // namespace chromance
