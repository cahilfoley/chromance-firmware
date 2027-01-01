#pragma once

#include <array>

#include "chromance/animation.h"

namespace chromance {

/// The arcade classic, played by the wall itself. The muncher eats every dot while two ghosts hunt it. After a big dot it
/// is the ghosts' turn to run.
class DotMuncher : public Animation {
 public:
  void start(Stage& stage) override;
  void render(Stage& stage, Frame& frame, float dt) override;

 private:
  static constexpr int kDotsPerStrip = 4;
  static constexpr int kGhosts = 2;

  /// Someone on their way along a strip.
  struct Walker {
    int8_t strip = 0;
    int8_t from = 0;      ///< The node it left last.
    int8_t before = -1;   ///< The strip it came from, or -1.
    int8_t beforeFrom = 0;
    float position = 0.0f;  ///< LED pitches from that node.
  };
  enum class Mood : uint8_t { Play, Won, Caught };

  void deal(Stage& stage);
  void placeGhost(Stage& stage, int ghost, int node);
  template <typename Choose>
  static void walk(const Layout& layout, Walker& walker, float pitches, Choose choose);
  int8_t munchersWay(const Layout& layout, int node, Random& random) const;
  int8_t ghostsWay(const Layout& layout, int node, int8_t cameFrom, Random& random) const;
  static int nextNode(const Layout& layout, const Walker& walker);
  static void drawWalker(const Layout& layout, Frame& frame, const Walker& walker, const Color& color, float size);

  std::array<uint8_t, kStripCount> dots_{};  ///< A bit for each, from the top.
  Walker muncher_;
  std::array<Walker, kGhosts> ghosts_;
  std::array<float, kGhosts> waiting_{};  ///< Seconds until an eaten ghost comes back.
  std::array<int8_t, 4> bigDots_{};       ///< Nodes, or -1 once eaten.
  float power_ = 0.0f;                    ///< Seconds left.
  Mood mood_ = Mood::Play;
  float since_ = 0.0f;  ///< Seconds in this mood.
  float chomp_ = 0.0f;
};

}  // namespace chromance
