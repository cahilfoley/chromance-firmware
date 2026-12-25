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

Animation& Catalog::load(AnimationId id) {
  const auto create = [this, id]() -> Animation& {
    switch (id) {
      case AnimationId::RandomPulses:
        return make<WanderingPulses>(kRandomPulses);
      case AnimationId::CubePulses:
        return make<CubePulses>();
      case AnimationId::RainbowWave:
        return make<RainbowWave>();
      case AnimationId::StarburstPulses:
        return make<StarburstPulses>();
      case AnimationId::FlatRainbow:
        return make<FlatRainbow>();
      case AnimationId::StarTwinkle:
        return make<Twinkle>(kStarTwinkle);
      case AnimationId::ReadingMode:
        return make<ReadingMode>();
      case AnimationId::ChristmasSparkle:
        return make<Twinkle>(kChristmasSparkle);
      case AnimationId::CandyCanePulses:
        return make<WanderingPulses>(kCandyCanePulses);
      case AnimationId::FestiveWave:
        return make<FestiveWave>();
      case AnimationId::SolidCubes:
        return make<SolidCubes>();
      case AnimationId::Shockwave:
        return make<Shockwave>();
      case AnimationId::CubeHop:
        return make<CubeHop>();
      case AnimationId::Rain:
        return make<Rain>();
      case AnimationId::Lightning:
        return make<Lightning>();
      case AnimationId::Snake:
        return make<Snake>();
      case AnimationId::Circuit:
        return make<Circuit>();
      case AnimationId::Clock:
        return make<Clock>();
      case AnimationId::Snowfall:
        return make<Snowfall>();
      case AnimationId::ChristmasTree:
        return make<ChristmasTree>();
      case AnimationId::FairyLights:
        return make<FairyLights>();
      case AnimationId::Snowflake:
        return make<Snowflake>();
      case AnimationId::CandyStripes:
        return make<CandyStripes>();
      case AnimationId::CubeZip:
        return make<CubeZip>(kRainbowZip);
      case AnimationId::CubeStack:
        return make<CubeStack>();
      case AnimationId::CubeDisco:
        return make<CubeDisco>();
      case AnimationId::CubeSpin:
        return make<CubeSpin>();
      case AnimationId::GreenAndGold:
        return make<WanderingPulses>(kGreenAndGold);
      case AnimationId::GoldenWattle:
        return make<GoldenWattle>();
      case AnimationId::UnionJack:
        return make<UnionJack>();
      case AnimationId::AustralianFlag:
        return make<AustralianFlag>();
      case AnimationId::AussieFireworks:
        return make<Fireworks>(kAustraliaFireworks);
      case AnimationId::ChristmasCubeZip:
        return make<CubeZip>(kChristmasZip);
      case AnimationId::NewYearFireworks:
        return make<Fireworks>(kNewYearFireworks);
      case AnimationId::Champagne:
        return make<Champagne>();
      case AnimationId::CubeSwing:
        return make<CubeSwing>();
      case AnimationId::SpookyPulses:
        return make<WanderingPulses>(kSpookyPulses);
      case AnimationId::SpiderWeb:
        return make<SpiderWeb>();
      case AnimationId::PumpkinHead:
        return make<PumpkinHead>();
      case AnimationId::Kangaroo:
        return make<Kangaroo>();
      case AnimationId::LiveDraw:
        return make<LiveDraw>();
      case AnimationId::ZipSteady:
        return make<CubeZipTrial>(CubeZipTrial::Style::Steady);
      case AnimationId::ZipBreathe:
        return make<CubeZipTrial>(CubeZipTrial::Style::Breathe);
      case AnimationId::ZipSnap:
        return make<CubeZipTrial>(CubeZipTrial::Style::Snap);
      case AnimationId::ZipBounce:
        return make<CubeZipTrial>(CubeZipTrial::Style::Bounce);
      case AnimationId::ZipWindUp:
        return make<CubeZipTrial>(CubeZipTrial::Style::WindUp);
      case AnimationId::ZipThread:
        return make<CubeZipTrial>(CubeZipTrial::Style::Thread);
      case AnimationId::ZipPour:
        return make<CubeZipTrial>(CubeZipTrial::Style::Pour);
      case AnimationId::ZipStretch:
        return make<CubeZipTrial>(CubeZipTrial::Style::Stretch);
      case AnimationId::ZipSwarm:
        return make<CubeZipTrial>(CubeZipTrial::Style::Swarm);
      case AnimationId::ZipRipple:
        return make<CubeZipTrial>(CubeZipTrial::Style::Ripple);
      case AnimationId::LayoutTest:
        return make<LayoutTest>();
      case AnimationId::Count:
        break;
    }
    return make<Twinkle>(kStarTwinkle);
  };
  current_ = &create();
  return *current_;
}

}  // namespace chromance
