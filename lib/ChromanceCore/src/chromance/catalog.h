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
#include "chromance/animations/cube_thread.h"
#include "chromance/animations/cube_zip.h"
#include "chromance/animations/dot_muncher.h"
#include "chromance/animations/flowing_animations.h"
#include "chromance/animations/front_animations.h"
#include "chromance/animations/halloween_animations.h"
#include "chromance/animations/live_draw.h"
#include "chromance/animations/murmuration.h"
#include "chromance/animations/new_year_countdown.h"
#include "chromance/animations/pulse_animations.h"
#include "chromance/animations/show_pattern.h"
#include "chromance/animations/snake.h"
#include "chromance/animations/sound_ripples.h"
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
  CubeThread,
  ChristmasCubeThread,
  Murmuration,
  NewYearCountdown,
  RainbowSwirl,
  Kaleidoscope,
  DoubleHelix,
  HexagonTunnel,
  RingVolleys,
  CometChase,
  PoppingCubes,
  ColourSweeps,
  Pinwheel,
  TumblingCubes,
  NeonPictures,
  ClimbingArrows,
  Equaliser,
  Searchlights,
  CubesAndRings,
  Campfire,
  Aurora,
  LavaLamp,
  WavePool,
  DotMuncher,
  SoundRipples,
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
    "Cube Thread",   "Christmas Cube Thread", "Murmuration",   "New Year Countdown",
    "Rainbow Swirl", "Kaleidoscope", "Double Helix", "Hexagon Tunnel", "Ring Volleys",
    "Comet Chase", "Popping Cubes", "Colour Sweeps", "Pinwheel", "Tumbling Cubes",
    "Neon Pictures", "Climbing Arrows", "Equaliser", "Searchlights", "Cubes And Rings",
    "Campfire", "Aurora", "Lava Lamp", "Wave Pool", "Dot Muncher", "Sound Ripples",
    "Layout Test",
};
static_assert(kAnimationNames.back() != nullptr, "An animation is missing its name");

constexpr const char* animationName(AnimationId id) { return kAnimationNames[static_cast<int>(id)]; }

/// Look up an animation by its exact name, which need not be null-terminated. Returns Count if there is none.
AnimationId findAnimation(const char* name, size_t length);

/// Automatic cycle for most of the year. Rainbow Wave repeats because each visit shows a different style.
constexpr AnimationId kEverydayPlaylist[] = {
    AnimationId::StarTwinkle, AnimationId::CubeZip,     AnimationId::RandomPulses, AnimationId::RainbowWave,
    AnimationId::CubeStack,   AnimationId::RainbowSwirl, AnimationId::CubePulses, AnimationId::RainbowWave,
    AnimationId::CubeThread,  AnimationId::Kaleidoscope, AnimationId::StarburstPulses, AnimationId::CubeSpin,
    AnimationId::RainbowWave, AnimationId::CubeDisco,   AnimationId::DoubleHelix, AnimationId::Murmuration,
    AnimationId::HexagonTunnel, AnimationId::CubeSwing,
};
/// Party mode: too lively for every evening. Each one shows for half as long as usual, and the pieces that are also in the
/// everyday cycle run at full speed. See Show::setParty().
constexpr AnimationId kPartyPlaylist[] = {
    AnimationId::RainbowSwirl,  AnimationId::RingVolleys,  AnimationId::TumblingCubes, AnimationId::ClimbingArrows,
    AnimationId::PoppingCubes,  AnimationId::HexagonTunnel, AnimationId::NewYearFireworks, AnimationId::CometChase,
    AnimationId::Kaleidoscope,  AnimationId::Shockwave,    AnimationId::Equaliser,     AnimationId::Pinwheel,
    AnimationId::CubeDisco,     AnimationId::ColourSweeps, AnimationId::NeonPictures,  AnimationId::DoubleHelix,
    AnimationId::CubesAndRings, AnimationId::Searchlights,
};
/// Automatic cycle during December.
constexpr AnimationId kChristmasPlaylist[] = {
    AnimationId::ChristmasTree, AnimationId::Snowfall,        AnimationId::FairyLights,  AnimationId::CandyCanePulses,
    AnimationId::ChristmasCubeZip,
    AnimationId::Snowflake,     AnimationId::ChristmasSparkle, AnimationId::ChristmasCubeThread,
    AnimationId::CandyStripes, AnimationId::FestiveWave,
};

/// Automatic cycle on New Year's Eve and New Year's Day. Show interrupts it for NewYearCountdown around midnight.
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
constexpr std::array<AnimationId, 6> kCandidates = {
    AnimationId::Campfire, AnimationId::Aurora,     AnimationId::LavaLamp,
    AnimationId::WavePool, AnimationId::DotMuncher, AnimationId::SoundRipples,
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
               FairyLights, Snowflake, CandyStripes, CubeZip, CubeThread, Murmuration, CubeStack, CubeDisco, CubeSpin, CubeSwing, GoldenWattle,
               UnionJack, AustralianFlag, Fireworks, Champagne, SpiderWeb, PumpkinHead,
               Kangaroo, LiveDraw, NewYearCountdown, ShowPattern, Campfire, Aurora, LavaLamp,
               WavePool, DotMuncher, SoundRipples, LayoutTest>
      slot_;
  Animation* current_ = nullptr;
};

}  // namespace chromance
