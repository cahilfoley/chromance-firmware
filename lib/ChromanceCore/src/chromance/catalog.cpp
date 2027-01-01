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
        return make<CubeZip>(kRainbowTour);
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
        return make<CubeZip>(kChristmasTour);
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
      case AnimationId::CubeThread:
        return make<CubeThread>(kRainbowTour);
      case AnimationId::ChristmasCubeThread:
        return make<CubeThread>(kChristmasTour);
      case AnimationId::Murmuration:
        return make<Murmuration>();
      case AnimationId::NewYearCountdown:
        return make<NewYearCountdown>();
      case AnimationId::RainbowSwirl:
        return make<ShowPattern>(Pattern::RainbowSwirl, 0.5f);
      case AnimationId::Kaleidoscope:
        return make<ShowPattern>(Pattern::Kaleidoscope, 0.5f);
      case AnimationId::DoubleHelix:
        return make<ShowPattern>(Pattern::DoubleHelix, 0.5f);
      case AnimationId::HexagonTunnel:
        return make<ShowPattern>(Pattern::HexagonTunnel, 0.4f);
      case AnimationId::RingVolleys:
        return make<ShowPattern>(Pattern::RingVolleys);
      case AnimationId::CometChase:
        return make<ShowPattern>(Pattern::CometChase);
      case AnimationId::PoppingCubes:
        return make<ShowPattern>(Pattern::PoppingCubes);
      case AnimationId::ColourSweeps:
        return make<ShowPattern>(Pattern::ColourSweeps);
      case AnimationId::Pinwheel:
        return make<ShowPattern>(Pattern::Pinwheel);
      case AnimationId::TumblingCubes:
        return make<ShowPattern>(Pattern::TumblingCubes);
      case AnimationId::NeonPictures:
        return make<ShowPattern>(Pattern::NeonPictures);
      case AnimationId::ClimbingArrows:
        return make<ShowPattern>(Pattern::ClimbingArrows);
      case AnimationId::Equaliser:
        return make<ShowPattern>(Pattern::Equaliser);
      case AnimationId::Searchlights:
        return make<ShowPattern>(Pattern::Searchlights);
      case AnimationId::CubesAndRings:
        return make<ShowPattern>(Pattern::CubesAndRings);
      case AnimationId::Campfire:
        return make<Campfire>();
      case AnimationId::Aurora:
        return make<Aurora>();
      case AnimationId::LavaLamp:
        return make<LavaLamp>();
      case AnimationId::WavePool:
        return make<WavePool>();
      case AnimationId::DotMuncher:
        return make<DotMuncher>();
      case AnimationId::SoundRipples:
        return make<SoundRipples>();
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
