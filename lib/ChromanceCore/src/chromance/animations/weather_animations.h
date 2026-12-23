#pragma once

#include "chromance/animation.h"
#include "chromance/strip_graph.h"

namespace chromance {

/// Drops run down the strips, choosing a side at each junction, and collect in a pool at the lowest point.
class Rain : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kMaxDrops = 14;

  struct Drop {
    Color color;
    float position = 0.0f;  ///< LED pitches below the node it last passed.
    float speed = 0.0f;     ///< Pitches per second.
    int8_t strip = 0;
    bool active = false;
  };

  void release(Stage& stage);

  std::array<Drop, kMaxDrops> drops_;
  Frame trails_;
  DistanceField fromBottom_;
  float untilDrop_ = 0.0f;
  float pool_ = 0.0f;    ///< Depth of the pool, in strip lengths.
  float splash_ = 0.0f;  ///< 1 when a drop lands, fading to 0.
  float ripple_ = 0.0f;
};

/// A bolt feels its way down the strips, flashes a few times, and leaves its route glowing.
class Lightning : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kMaxSegments = 24;

  struct Segment {
    int8_t strip = 0;
    uint8_t from = 0;     ///< Node it starts at.
    float start = 0.0f;   ///< Distance along the bolt, in strip lengths.
    float length = 1.0f;  ///< Less than 1 for a branch that fizzles out.
    float level = 1.0f;
  };

  void strike(Stage& stage);
  void addSegment(int strip, int from, float start, float length, float level);
  void drawBolt(const Layout& layout, Frame& frame, float reach, const Color& color) const;

  std::array<Segment, kMaxSegments> segments_;
  int segmentCount_ = 0;
  float boltLength_ = 0.0f;
  float clock_ = 0.0f;
  float untilStrike_ = 0.0f;
  float untilFlash_ = 0.0f;
  int flashesLeft_ = 0;
  bool landed_ = false;
};

}  // namespace chromance
