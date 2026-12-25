#pragma once

#include "chromance/animations/cube_zip.h"

namespace chromance {

/// Ten other ways for Cube Zip to move, to choose from. The winner goes into cube_zip.cpp, and then this file can go.
class CubeZipTrial : public CubeZip {
 public:
  enum class Style : uint8_t { Steady, Breathe, Snap, Bounce, WindUp, Thread, Pour, Stretch, Swarm, Ripple };

  explicit CubeZipTrial(Style style) : CubeZip(kRainbowZip), style_(style) {}

  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kSparks = 7;
  static constexpr int kLongestThread = 6 + kLongestPath + 6;
  using Path = std::array<CubeShape::Edge, kLongestPath>;

  void prepare(Stage& stage);
  int walk(Stage& stage, int from, int to, CubeShape::Edge* path, int limit);
  int addLoop(const Layout& layout, const CubeShape& cube, int node, int length);
  /// Each draws one moment and returns true once the next cube has been there for long enough.
  bool renderSpark(const Layout& layout, Frame& frame);
  bool renderThread(const Layout& layout, Frame& frame);
  bool renderFlow(const Layout& layout, Frame& frame);
  bool renderSwarm(const Layout& layout, Frame& frame);
  bool renderRipple(const Layout& layout, Frame& frame);

  const Style style_;
  float intro_ = 0.0f;
  DistanceField fromField_;  ///< Meaning depends on the style: where light leaves the old cube, or its middle.
  DistanceField toField_;    ///< Where light enters the new cube.
  std::array<CubeShape::Edge, kLongestThread> thread_{};
  int threadLength_ = 0;
  int threadNode_ = -1;  ///< Where the thread's loop around the current cube begins and ends.
  std::array<Path, kSparks> sparkPaths_{};
};

}  // namespace chromance
