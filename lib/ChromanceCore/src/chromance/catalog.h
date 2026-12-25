#pragma once

/// The list of animations. To add one:
///   1. write the class under animations/,
///   2. add an id to AnimationId and a name to kAnimationNames in the same position,
///   3. add the class to Catalog's slot_ and make it in catalog.cpp,
///   4. optionally add the id to a playlist so it shows up in the automatic cycle.
/// Home Assistant and the simulator pick it up from here.

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <variant>

#include "chromance/animations/australia_animations.h"
#include "chromance/animations/celebration_animations.h"
#include "chromance/animations/christmas_animations.h"
#include "chromance/animations/clock.h"
#include "chromance/animations/cube_animations.h"
#include "chromance/animations/cube_color_animations.h"
#include "chromance/animations/cube_zip.h"
#include "chromance/animations/cube_zip_trials.h"
#include "chromance/animations/front_animations.h"
#include "chromance/animations/halloween_animations.h"
#include "chromance/animations/live_draw.h"
#include "chromance/animations/pulse_animations.h"
#include "chromance/animations/snake.h"
#include "chromance/animations/twinkle.h"
#include "chromance/animations/utility_animations.h"
#include "chromance/animations/wave_animations.h"
#include "chromance/animations/weather_animations.h"

namespace chromance {

/// Values are the option indices in Home Assistant. Add new ones just before LayoutTest.
enum class AnimationId : uint8_t {
  RandomPulses,
  CubePulses,
  RainbowWave,
  StarburstPulses,
  FlatRainbow,
  StarTwinkle,
  ReadingMode,
  ChristmasSparkle,
  CandyCanePulses,
  FestiveWave,
  SolidCubes,
  Shockwave,
  CubeHop,
  Rain,
  Lightning,
  Snake,
  Circuit,
  Clock,
  Snowfall,
  ChristmasTree,
  FairyLights,
  Snowflake,
  CandyStripes,
  CubeZip,
  CubeStack,
  CubeDisco,
  CubeSpin,
  GreenAndGold,
  GoldenWattle,
  UnionJack,
  AustralianFlag,
  AussieFireworks,
  ChristmasCubeZip,
  NewYearFireworks,
  Champagne,
  CubeSwing,
  SpookyPulses,
  SpiderWeb,
  PumpkinHead,
  Kangaroo,
  LiveDraw,
  ZipSteady,
  ZipBreathe,
  ZipSnap,
  ZipBounce,
  ZipWindUp,
  ZipThread,
  ZipPour,
  ZipStretch,
  ZipSwarm,
  ZipRipple,
  LayoutTest,
  Count,
};
constexpr int kAnimationCount = static_cast<int>(AnimationId::Count);

/// Home Assistant automations refer to these names. Renaming one breaks them.
constexpr std::array<const char*, kAnimationCount> kAnimationNames = {
    "Random Pulses", "Cube Pulses",       "Rainbow Wave",      "Starburst Pulses", "Flat Rainbow", "Star Twinkle",
    "Reading Mode",  "Christmas Sparkle", "Candy Cane Pulses", "Festive Wave",     "Solid Cubes",  "Shockwave",
    "Cube Hop",      "Rain",              "Lightning",         "Snake",            "Circuit",      "Clock",
    "Snowfall",      "Christmas Tree",    "Fairy Lights",      "Snowflake",        "Candy Stripes", "Cube Zip",
    "Cube Stack",    "Cube Disco",        "Cube Spin",         "Green And Gold",   "Golden Wattle", "Union Jack",
    "Australian Flag", "Aussie Fireworks", "Christmas Cube Zip", "New Year Fireworks", "Champagne", "Cube Swing",
    "Spooky Pulses", "Spider Web",        "Pumpkin Head",     "Kangaroo",
    "Live Draw",
    "Zip 1 Steady", "Zip 2 Breathe", "Zip 3 Snap", "Zip 4 Bounce", "Zip 5 Wind Up",
    "Zip 6 Thread", "Zip 7 Pour", "Zip 8 Stretch", "Zip 9 Swarm", "Zip 10 Ripple",
    "Layout Test",
};
static_assert(kAnimationNames.back() != nullptr, "An animation is missing its name");

constexpr const char* animationName(AnimationId id) { return kAnimationNames[static_cast<int>(id)]; }

/// Look up an animation by its exact name, which need not be null-terminated. Returns Count if there is none.
AnimationId findAnimation(const char* name, size_t length);

/// Automatic cycle for most of the year. Rainbow Wave repeats because each visit shows a different style.
constexpr AnimationId kEverydayPlaylist[] = {
    AnimationId::StarTwinkle, AnimationId::CubeZip,     AnimationId::RandomPulses, AnimationId::RainbowWave,
    AnimationId::CubeStack,   AnimationId::CubePulses,  AnimationId::RainbowWave,  AnimationId::CubeSpin,
    AnimationId::StarburstPulses, AnimationId::RainbowWave, AnimationId::CubeDisco,   AnimationId::CubeSwing,
};
/// Automatic cycle during December.
constexpr AnimationId kChristmasPlaylist[] = {
    AnimationId::ChristmasTree, AnimationId::Snowfall,        AnimationId::FairyLights,  AnimationId::CandyCanePulses,
    AnimationId::ChristmasCubeZip,
    AnimationId::Snowflake,     AnimationId::ChristmasSparkle, AnimationId::CandyStripes, AnimationId::FestiveWave,
};

/// Automatic cycle on New Year's Eve and New Year's Day.
constexpr AnimationId kNewYearPlaylist[] = {
    AnimationId::NewYearFireworks, AnimationId::Champagne, AnimationId::NewYearFireworks, AnimationId::CubeDisco,
};
/// Automatic cycle around the 26th of January.
constexpr AnimationId kAustraliaPlaylist[] = {
    AnimationId::AustralianFlag, AnimationId::GreenAndGold,    AnimationId::Kangaroo, AnimationId::GoldenWattle,
    AnimationId::UnionJack,      AnimationId::AussieFireworks,
};
/// Automatic cycle in the last week of October.
constexpr AnimationId kHalloweenPlaylist[] = {
    AnimationId::PumpkinHead, AnimationId::SpookyPulses, AnimationId::SpiderWeb,
};
/// On trial: not in any cycle yet. The simulator lists them separately, for picking favourites.
constexpr std::array<AnimationId, 10> kCandidates = {
    AnimationId::ZipSteady, AnimationId::ZipBreathe, AnimationId::ZipSnap, AnimationId::ZipBounce, AnimationId::ZipWindUp,
    AnimationId::ZipThread, AnimationId::ZipPour, AnimationId::ZipStretch, AnimationId::ZipSwarm, AnimationId::ZipRipple,
};

/// Holds the animation that is showing. They all share one piece of memory, which is as big as the biggest of them, so
/// adding more costs next to nothing. No heap allocation.
class Catalog {
 public:
  Catalog() = default;
  Catalog(const Catalog&) = delete;  // current_ points into this object
  Catalog& operator=(const Catalog&) = delete;

  /// Replace the current animation with a brand new one. It remembers nothing from last time.
  Animation& load(AnimationId id);

  /// The animation loaded last, or nullptr before the first one.
  Animation* current() { return current_; }

 private:
  template <typename T, typename... Args>
  Animation& make(Args&&... args) {
    return slot_.emplace<T>(std::forward<Args>(args)...);
  }

  std::variant<std::monostate, WanderingPulses, CubePulses, RainbowWave, StarburstPulses, FlatRainbow, Twinkle, ReadingMode,
               FestiveWave, SolidCubes, Shockwave, CubeHop, Rain, Lightning, Snake, Circuit, Clock, Snowfall, ChristmasTree,
               FairyLights, Snowflake, CandyStripes, CubeZip, CubeZipTrial, CubeStack, CubeDisco, CubeSpin, CubeSwing, GoldenWattle,
               UnionJack, AustralianFlag, Fireworks, Champagne, SpiderWeb, PumpkinHead,
               Kangaroo, LiveDraw, LayoutTest>
      slot_;
  Animation* current_ = nullptr;
};

}  // namespace chromance
