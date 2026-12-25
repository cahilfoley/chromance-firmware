#pragma once

/// Colours used by more than one animation, and the switch for themed events.

#include "chromance/color.h"
#include "chromance/math.h"

namespace chromance {

/// Set to true to limit the everyday animations to magenta and purple.
constexpr bool kFixedColors = false;

namespace palette {

constexpr Color kRed = Color::rgb(255, 0, 0);
constexpr Color kGreen = Color::rgb(0, 255, 0);
constexpr Color kBlue = Color::rgb(0, 0, 255);
constexpr Color kWhite = Color::rgb(255, 255, 255);
constexpr Color kGold = Color::rgb(255, 200, 50);
constexpr Color kWarmWhite = Color::rgb(255, 200, 150);

constexpr int kPulseCount = 6;
/// Only evenly driven primaries and secondaries, so pulse trails keep their hue as they fade.
constexpr Color kBrightPulses[kPulseCount] = {
    kRed, Color::rgb(255, 255, 0), kGreen, Color::rgb(0, 255, 255), kBlue, Color::rgb(255, 0, 255),
};
constexpr Color kFixedPulses[kPulseCount] = {
    Color::rgb(200, 0, 255), Color::rgb(255, 0, 200), Color::rgb(220, 0, 255),
    Color::rgb(255, 0, 220), Color::rgb(220, 0, 220), Color::rgb(255, 0, 255),
};
inline constexpr const Color (&kPulses)[kPulseCount] = kFixedColors ? kFixedPulses : kBrightPulses;

constexpr Color kStars[] = {kFixedColors ? Color::rgb(255, 0, 255) : kWhite};
constexpr Color kChristmas[] = {kRed, kGreen, kWhite, kGold};
/// White drives three channels at once, so it is toned down to match the other two.
constexpr Color kCandyCane[] = {Color(0.88f, 0.84f, 0.77f), kGreen, kRed};
constexpr Color kChristmasCubes[] = {kRed, kGreen, Color(0.88f, 0.84f, 0.77f), Color(1.0f, 0.62f, 0.05f)};
constexpr Color kAustralia[] = {Color(1.0f, 0.74f, 0.0f), Color(0.0f, 0.85f, 0.2f)};
constexpr Color kHalloween[] = {Color(1.0f, 0.34f, 0.0f), Color(0.55f, 0.0f, 1.0f)};
constexpr Color kNewYear[] = {Color(1.0f, 0.7f, 0.1f), Color(1.0f, 0.0f, 0.5f), Color(0.0f, 0.75f, 1.0f),
                              Color(0.8f, 0.8f, 0.85f), Color(0.55f, 0.0f, 1.0f), Color(1.0f, 0.12f, 0.0f)};

}  // namespace palette

/// The colour for a point on a rainbow. With fixed colours, sways between purple and magenta instead.
inline Color themedRainbow(float hueTurns) {
  constexpr float kLow = 210.0f / 255.0f;
  constexpr float kHigh = 240.0f / 255.0f;
  return rainbow(kFixedColors ? lerp(kLow, kHigh, 0.5f + 0.5f * sinTurns(hueTurns)) : hueTurns);
}

}  // namespace chromance
