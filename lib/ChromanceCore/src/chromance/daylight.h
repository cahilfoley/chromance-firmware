#pragma once

#include <cstdint>

namespace chromance {

/// Brightness over the day: full during the day, dim at night, with a linear ramp between the two.
struct Daylight {
  uint8_t dayBrightness;
  uint8_t nightBrightness;
  int morningRampStart;  ///< Minutes after midnight when it starts getting brighter.
  int dayStart;
  int eveningRampStart;
  int nightStart;

  constexpr uint8_t brightnessAt(int minute) const {
    if (isNight(minute)) return nightBrightness;
    if (minute < dayStart) return ramp(minute, morningRampStart, dayStart, nightBrightness, dayBrightness);
    if (minute < eveningRampStart) return dayBrightness;
    return ramp(minute, eveningRampStart, nightStart, dayBrightness, nightBrightness);
  }

  constexpr bool isNight(int minute) const { return minute >= nightStart || minute < morningRampStart; }

  /// Minutes from `minute` until the morning ramp begins.
  constexpr int minutesUntilMorning(int minute) const { return (morningRampStart - minute + 24 * 60) % (24 * 60); }

 private:
  static constexpr uint8_t ramp(int minute, int start, int end, int from, int to) {
    return static_cast<uint8_t>(from + (to - from) * (minute - start) / (end - start));
  }
};

}  // namespace chromance
