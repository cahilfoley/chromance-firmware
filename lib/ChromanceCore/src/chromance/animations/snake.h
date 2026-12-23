#pragma once

#include "chromance/animation.h"

namespace chromance {

/// A snake that hunts for food along the strips. It can't cross itself, so sooner or later it gets stuck, dissolves, and
/// a new one starts.
class Snake : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

  int length() const { return length_; }

 private:
  static constexpr int kMaxLength = 280;
  static constexpr int kStartLength = 9;

  void hatch(Stage& stage);
  void placeFood(Stage& stage);
  void step(Stage& stage);
  /// Choose the strip to take out of a node, or Node::kNoStrip if every way is blocked.
  int8_t chooseStrip(Stage& stage, int node) const;

  int bodyLed(int fromHead) const { return body_[(head_ - fromHead + kMaxLength) % kMaxLength]; }
  bool onStrip(const Strip& strip) const;
  bool crosses(int node) const { return steps_ - visitedAt_[node] < length_; }

  std::array<int16_t, kMaxLength> body_{};  ///< Ring buffer of LED indices, newest at head_.
  std::array<int, kNodeCount> visitedAt_{};  ///< Step at which the head last passed each node.
  std::array<float, kMaxLength> dissolveAt_{};
  int head_ = 0;
  int length_ = 0;  ///< LEDs in the body, once it has uncoiled.
  int grown_ = 0;   ///< LEDs actually laid down so far.
  int steps_ = 0;
  int8_t strip_ = 0;
  int origin_ = 0;    ///< Node the head entered the current strip from.
  int position_ = 0;  ///< LED on the current strip, counted from origin_.
  int8_t foodStrip_ = 0;
  int16_t foodLed_ = 0;
  float untilStep_ = 0.0f;
  float pulse_ = 0.0f;
  float dying_ = -1.0f;  ///< Seconds since it got stuck, or negative while alive.
};

}  // namespace chromance
