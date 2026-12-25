#pragma once

#include "chromance/animation.h"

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

/// A kangaroo, side on, hopping over grass and red earth.
class Kangaroo : public Animation {
 public:
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  float clock_ = 0.0f;      ///< Hops, from landing to landing.
  float travelled_ = 0.0f;  ///< Tufts of grass gone by.
};

}  // namespace chromance
