#pragma once

/// The list of animations. To add one:
///   1. write the class under animations/,
///   2. add an id to AnimationId and a name to kAnimationNames in the same position,
///   3. add an instance to Catalog and return it from Catalog::get(),
///   4. optionally add the id to a playlist so it shows up in the automatic cycle.
/// Home Assistant and the simulator pick it up from here.

#include <array>
#include <cstddef>
#include <cstdint>

#include "chromance/animations/christmas_animations.h"
#include "chromance/animations/clock.h"
#include "chromance/animations/cube_animations.h"
#include "chromance/animations/front_animations.h"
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
  LayoutTest,
  Count,
};
constexpr int kAnimationCount = static_cast<int>(AnimationId::Count);

/// Home Assistant automations refer to these names. Renaming one breaks them.
constexpr std::array<const char*, kAnimationCount> kAnimationNames = {
    "Random Pulses", "Cube Pulses",       "Rainbow Wave",      "Starburst Pulses", "Flat Rainbow", "Star Twinkle",
    "Reading Mode",  "Christmas Sparkle", "Candy Cane Pulses", "Festive Wave",     "Solid Cubes",  "Shockwave",
    "Cube Hop",      "Rain",              "Lightning",         "Snake",            "Circuit",      "Clock",
    "Snowfall",      "Christmas Tree",    "Fairy Lights",      "Snowflake",        "Candy Stripes", "Layout Test",
};
static_assert(kAnimationNames.back() != nullptr, "An animation is missing its name");

constexpr const char* animationName(AnimationId id) { return kAnimationNames[static_cast<int>(id)]; }

/// Look up an animation by its exact name, which need not be null-terminated. Returns Count if there is none.
AnimationId findAnimation(const char* name, size_t length);

/// Automatic cycle for most of the year. Rainbow Wave repeats because each visit shows a different style.
constexpr AnimationId kEverydayPlaylist[] = {
    AnimationId::StarTwinkle, AnimationId::RandomPulses,    AnimationId::RainbowWave, AnimationId::CubePulses,
    AnimationId::RainbowWave, AnimationId::StarburstPulses, AnimationId::RainbowWave,
};
/// Automatic cycle during December.
constexpr AnimationId kFestivePlaylist[] = {
    AnimationId::ChristmasTree, AnimationId::Snowfall,        AnimationId::FairyLights,  AnimationId::CandyCanePulses,
    AnimationId::Snowflake,     AnimationId::ChristmasSparkle, AnimationId::CandyStripes, AnimationId::FestiveWave,
};

/// Owns one instance of every animation. No heap allocation.
class Catalog {
 public:
  Animation& get(AnimationId id);

 private:
  WanderingPulses randomPulses_{kRandomPulses};
  CubePulses cubePulses_;
  RainbowWave rainbowWave_;
  StarburstPulses starburstPulses_;
  FlatRainbow flatRainbow_;
  Twinkle starTwinkle_{kStarTwinkle};
  ReadingMode readingMode_;
  Twinkle christmasSparkle_{kChristmasSparkle};
  WanderingPulses candyCanePulses_{kCandyCanePulses};
  FestiveWave festiveWave_;
  SolidCubes solidCubes_;
  Shockwave shockwave_;
  CubeHop cubeHop_;
  Rain rain_;
  Lightning lightning_;
  Snake snake_;
  Circuit circuit_;
  Clock clock_;
  Snowfall snowfall_;
  ChristmasTree christmasTree_;
  FairyLights fairyLights_;
  Snowflake snowflake_;
  CandyStripes candyStripes_;
  LayoutTest layoutTest_;
};

}  // namespace chromance
