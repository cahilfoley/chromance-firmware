#pragma once

#include "chromance/animation.h"
#include "chromance/strip_graph.h"

namespace chromance {

/// A web spun outwards from the centre, with a spider that scuttles about on it and makes it tremble.
class SpiderWeb : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  void step(Stage& stage);

  DistanceField fromHub_;
  DistanceField fromSpider_;  ///< Measured from the node where it last stopped.
  std::array<float, kLedCount> dew_{};
  int8_t strip_ = 0;
  int8_t lastStrip_ = Node::kNoStrip;
  int8_t origin_ = 0;      ///< The node it is walking away from.
  int8_t lastOrigin_ = 0;
  float position_ = 0.0f;  ///< Pitches from there.
  int stepsLeft_ = 0;      ///< Strips to go before it stops again.
  float pause_ = 0.0f;
  float tremble_ = 10.0f;  ///< Seconds since it last stopped.
  float clock_ = 0.0f;
  float sway_ = 0.0f;
};

/// A redback spider that fills the wall. The bottom cube is its body, with the red stripe down the middle.
class RedbackSpider : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  enum class Part : uint8_t { None, Leg, Body, Stripe, Head };
  struct Piece {
    Part part = Part::None;
    int8_t from = 0;     ///< The end nearest to the head.
    int8_t reach = 0;    ///< Strips between the head and that end.
    float beat = 0.0f;   ///< When this leg steps, in turns.
  };

  std::array<Piece, kStripCount> pieces_;
  float walk_ = 0.0f;
  float breath_ = 0.0f;
  float untilStartle_ = 5.0f;
  float startle_ = 10.0f;  ///< Seconds since it last reared up.
};

/// A jack-o'-lantern as big as the wall, lit by a flickering candle. It winks now and then.
class PumpkinHead : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  enum class Part : uint8_t { Skin, Stem, LeftEye, RightEye, Mouth };

  std::array<Part, kStripCount> parts_{};
  float candle_ = 0.8f;
  float candleTarget_ = 0.8f;
  float untilFlicker_ = 0.0f;
  float glow_ = 0.0f;
  float untilWink_ = 4.0f;
  float wink_ = 10.0f;  ///< Seconds since the last wink began.
  bool winkLeft_ = false;
};

}  // namespace chromance
