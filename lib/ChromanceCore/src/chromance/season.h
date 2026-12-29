#pragma once

#include <cstdint>

namespace chromance {

/// Times of year that have an automatic cycle of their own.
enum class Season : uint8_t { Everyday, Christmas, NewYear, AustraliaDay, Halloween };

/// The season on a date. `month` is 1 to 12.
constexpr Season seasonOn(int month, int day) {
  if ((month == 12 && day == 31) || (month == 1 && day == 1)) return Season::NewYear;
  if (month == 12) return Season::Christmas;
  if (month == 1 && day >= 24 && day <= 28) return Season::AustraliaDay;  // the 26th, and two days either side
  if (month == 10 && day >= 25) return Season::Halloween;
  return Season::Everyday;
}

/// The year that begins at the New Year closest to a date, so it is the same just before midnight as just after.
constexpr int nearestNewYear(int year, int month) { return month > 6 ? year + 1 : year; }

}  // namespace chromance
