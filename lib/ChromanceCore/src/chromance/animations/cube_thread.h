#pragma once

#include "chromance/animation.h"
#include "chromance/cube_tour.h"

namespace chromance {

/// A cube's outline is one long thread. It unwinds, runs along the strips and winds itself around another cube.
class CubeThread : public Animation {
 public:
  explicit CubeThread(const CubeTour::Config& config) : tour_(config) {}

  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kLoop = 6;  ///< Strips around a cube.
  static constexpr int kLongestPath = 8;

  /// Pick the next cube, and lay out the thread's way there.
  void aim(Stage& stage);
  /// Continue the way once around a cube, from a node on its outline.
  void addLoop(const Layout& layout, const CubeShape& cube, int node);

  CubeTour tour_;
  std::array<CubeShape::Edge, kLoop + kLongestPath + kLoop> way_{};  ///< Around the old cube, across, and around the new.
  int length_ = 0;
  int knot_ = 0;  ///< The node where the loop around the current cube begins and ends.
  float intro_ = 0.0f;
  float clock_ = 0.0f;  ///< Seconds since the thread began to unwind.
};

}  // namespace chromance
