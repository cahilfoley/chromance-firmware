#pragma once

#include "chromance/animation.h"
#include "chromance/strip_graph.h"

namespace chromance {

/// Rockets climb the strips and burst, leaving crackling sparks behind.
class Fireworks : public Animation {
 public:
  struct Config {
    const Color* colors;
    int colorCount;
  };

  explicit Fireworks(const Config& config) : config_(config) {}

  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kShells = 3;
  static constexpr int kClimb = 3;  ///< Strips from launch to burst.
  struct Shell {
    std::array<int8_t, kClimb> strips{};
    int climb = 0;
    int node = 0;        ///< Where it bursts.
    float clock = 0.0f;  ///< Seconds since launch. Negative while waiting.
    Color color;
    DistanceField fromBurst;
  };

  void launch(Stage& stage, Shell& shell, float delay);
  void crackle(Stage& stage, Frame& frame, float dt);

  const Config config_;
  std::array<Shell, kShells> shells_;
  std::array<float, kLedCount> sparks_{};  ///< Brightness of the spark on each LED.
  int count_ = 0;
};

/// Bubbles rise through golden champagne and pop at the top.
class Champagne : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kBubbles = 26;
  struct Bubble {
    int8_t strip = 0;
    int8_t lastStrip = Node::kNoStrip;  ///< Where its lower edge may still be.
    float position = 0.0f;              ///< Pitches up from the bottom of the strip.
    float speed = 0.0f;
    float level = 0.0f;
  };

  void release(Stage& stage, Bubble& bubble);

  std::array<Bubble, kBubbles> bubbles_;
  std::array<float, kNodeCount> pops_{};
  float shimmer_ = 0.0f;
};

extern const Fireworks::Config kAustraliaFireworks;
extern const Fireworks::Config kNewYearFireworks;

}  // namespace chromance
