#pragma once

#include "chromance/animation.h"
#include "chromance/strip_graph.h"

namespace chromance {

/// Australia's floral emblem: fluffy gold blossoms open and fade on green branches.
class GoldenWattle : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kBlossoms = 7;
  struct Blossom {
    int node = 0;
    float age = 0.0f;
    float size = 0.0f;
  };

  void open(Stage& stage, Blossom& blossom);

  std::array<Blossom, kBlossoms> blossoms_;
  std::array<float, kLedCount> fluff_{};
  float breeze_ = 0.0f;
};

/// The crosses of the Union Jack on blue, rippling like cloth in the wind.
class UnionJack : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  std::array<Color, kLedCount> cloth_{};  ///< The flag lying flat.
  float wind_ = 0.0f;
};

/// The Australian flag, as far as 40 strips allow: the Jack in the top left cube, the Commonwealth Star below it, and the
/// Southern Cross on the right.
class AustralianFlag : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  std::array<Color, kLedCount> cloth_{};  ///< The flag lying flat.
  float wind_ = 0.0f;
  float twinkle_ = 0.0f;
};

/// Green and gold rockets climb the strips and burst.
class AussieFireworks : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kShells = 3;
  static constexpr int kClimb = 3;  ///< Strips from launch to burst.
  struct Shell {
    std::array<int8_t, kClimb> strips{};
    int climb = 0;
    int node = 0;         ///< Where it bursts.
    float clock = 0.0f;   ///< Seconds since launch. Negative while waiting.
    Color color;
    DistanceField fromBurst;
  };

  void launch(Stage& stage, Shell& shell, float delay);

  std::array<Shell, kShells> shells_;
  int count_ = 0;
};

}  // namespace chromance
