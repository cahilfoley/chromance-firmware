#pragma once

#include "chromance/animation.h"
#include "chromance/cubes.h"
#include "chromance/strip_graph.h"

namespace chromance {

/// A cube collapses into its middle, zips along the strips as a spark, and draws itself again somewhere else.
class CubeZip : public Animation {
 public:
  using Ease = float (*)(float);

  /// How the three moves follow each other. The leads are how long before the end of one move the next one starts.
  struct Motion {
    float collapseSeconds;
    Ease collapse;
    float zipLead;
    float zipSeconds;
    float zipSecondsPerStrip;
    Ease zip;
    float tailSeconds;  ///< The spark's tail reaches back to where it was this long ago.
    float openLead;
    float openSeconds;
    Ease open;
    float restSeconds;
    bool unfold;  ///< Open from where the spark first touches the cube, instead of from its middle.
  };

  struct Config {
    const Color* colors;  ///< To take turns with. None means the whole rainbow.
    int colorCount;
    const Motion& motion;
  };

  explicit CubeZip(const Config& config) : config_(config) {}

  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

  /// The corner node of the cube being drawn, or about to be.
  int target() const { return to_.corner; }

 private:
  static constexpr int kLongestPath = 8;
  static constexpr int kRemembered = 4;

  Color nextColor();
  int pickCorner(Stage& stage);
  /// Measure along the edges of the new cube only.
  void measureCube(const Layout& layout, int source);
  /// Pick the next cube, and the way there along the strips.
  void aim(Stage& stage);
  float zipStart() const { return config_.motion.collapseSeconds - config_.motion.zipLead; }
  float zipSeconds() const;
  float openStart() const;
  /// How far along the path the spark is, in strips.
  float headAt(float clock) const;

  const Config config_;
  CubeShape from_;
  CubeShape to_;
  std::array<CubeShape::Edge, kLongestPath> path_{};  ///< Strips from one cube's middle to where the other opens.
  int pathLength_ = 0;
  std::array<int8_t, kRemembered> recent_{};  ///< Corners of the latest cubes, which have to wait their turn.
  int visits_ = 0;
  DistanceField distances_;  ///< Along the new cube's own edges, from where it starts to open.
  Color fromColor_;
  Color toColor_;
  float hue_ = 0.0f;
  int colorIndex_ = 0;
  float clock_ = 0.0f;  ///< Seconds since the cube began to collapse.
};

extern const CubeZip::Config kRainbowZip;
extern const CubeZip::Config kChristmasZip;
// Other ways to move, to choose from.
extern const CubeZip::Config kRelayZip;
extern const CubeZip::Config kCometZip;
extern const CubeZip::Config kWhipZip;
extern const CubeZip::Config kWhipCentreZip;
extern const CubeZip::Config kWhipUnfoldZip;

}  // namespace chromance
