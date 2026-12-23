#pragma once

#include "chromance/animation.h"
#include "chromance/strip_graph.h"

namespace chromance {

/// Flakes drift down the strips against a night sky and settle on the slopes.
class Snowfall : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kFlakes = 18;

  struct Flake {
    float position = 0.0f;  ///< LED pitches below the node it last passed.
    float speed = 0.0f;     ///< Pitches per second.
    float level = 1.0f;
    float sway = 0.0f;
    float settleAt = 0.0f;  ///< Where on this strip it will come to rest. Past the end if it won't.
    int8_t strip = 0;
  };

  static void enterStrip(Stage& stage, Flake& flake, int8_t strip);
  static void release(Stage& stage, Flake& flake);

  std::array<Flake, kFlakes> flakes_;
  std::array<float, kLedCount> settled_{};
  float shimmer_ = 0.0f;
};

/// A tree picked out of the wall's own lines: green boughs, drooping garlands, baubles at the joints and a gold star.
class ChristmasTree : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  enum class Part : uint8_t { Sky, Bough, Garland, Trunk };

  std::array<Part, kStripCount> parts_{};
  std::array<float, kLedCount> snow_{};
  float grown_ = 0.0f;  ///< 0 to 1 while the tree lights up from the bottom.
  float chase_ = 0.0f;
  float breath_ = 0.0f;
  float baubles_ = 0.0f;
};

/// Strings of coloured bulbs that work through the patterns of an old plug-in controller.
class FairyLights : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kBulbsPerStrip = 3;
  static constexpr int kPatterns = 4;

  float level(int pattern, int strip, int bulb) const;

  std::array<float, kStripCount * kBulbsPerStrip> offsets_{};
  float clock_ = 0.0f;
  float show_ = 0.0f;
};

/// An ice crystal that grows from the hub with six matching arms, glitters, and melts. Every one is different.
class Snowflake : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kSteps = 2 * kLedsPerStrip;

  void grow(Stage& stage);

  DistanceField fromHub_;
  std::array<float, kSteps> pattern_{};  ///< Brightness along an arm. All six arms share it.
  std::array<float, kLedCount> sparks_{};   ///< Jumps up when a sparkle starts, then dies away.
  std::array<float, kLedCount> glitter_{};  ///< Follows sparks_ softly. This is what gets drawn.
  float clock_ = 0.0f;
};

/// Red and white stripes winding down every strip.
class CandyStripes : public Animation {
 public:
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  float phase_ = 0.0f;
  float gleam_ = 0.0f;
};

}  // namespace chromance
