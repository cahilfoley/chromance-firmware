#include "chromance/catalog.h"

#include <cstring>

namespace chromance {

AnimationId findAnimation(const char* name, size_t length) {
  for (int i = 0; i < kAnimationCount; i++) {
    if (std::strlen(kAnimationNames[i]) == length && std::memcmp(kAnimationNames[i], name, length) == 0) {
      return static_cast<AnimationId>(i);
    }
  }
  return AnimationId::Count;
}

Animation& Catalog::get(AnimationId id) {
  switch (id) {
    case AnimationId::RandomPulses:
      return randomPulses_;
    case AnimationId::CubePulses:
      return cubePulses_;
    case AnimationId::RainbowWave:
      return rainbowWave_;
    case AnimationId::StarburstPulses:
      return starburstPulses_;
    case AnimationId::FlatRainbow:
      return flatRainbow_;
    case AnimationId::StarTwinkle:
      return starTwinkle_;
    case AnimationId::ReadingMode:
      return readingMode_;
    case AnimationId::ChristmasSparkle:
      return christmasSparkle_;
    case AnimationId::CandyCanePulses:
      return candyCanePulses_;
    case AnimationId::FestiveWave:
      return festiveWave_;
    case AnimationId::SolidCubes:
      return solidCubes_;
    case AnimationId::Shockwave:
      return shockwave_;
    case AnimationId::CubeHop:
      return cubeHop_;
    case AnimationId::Rain:
      return rain_;
    case AnimationId::Lightning:
      return lightning_;
    case AnimationId::Snake:
      return snake_;
    case AnimationId::Circuit:
      return circuit_;
    case AnimationId::Clock:
      return clock_;
    case AnimationId::Snowfall:
      return snowfall_;
    case AnimationId::ChristmasTree:
      return christmasTree_;
    case AnimationId::FairyLights:
      return fairyLights_;
    case AnimationId::Snowflake:
      return snowflake_;
    case AnimationId::CandyStripes:
      return candyStripes_;
    case AnimationId::LayoutTest:
      return layoutTest_;
    case AnimationId::Count:
      break;
  }
  return starTwinkle_;
}

}  // namespace chromance
