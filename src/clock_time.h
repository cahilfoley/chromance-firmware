#pragma once

#include <time.h>

namespace clock_time {

/// Local time, or false if it hasn't been fetched from the network yet. Safe to call from either core.
inline bool read(tm& out) {
  constexpr time_t kEarliestPlausible = 1700000000;  // the clock starts at 1970 after power-up
  const time_t now = time(nullptr);
  if (now < kEarliestPlausible) return false;
  localtime_r(&now, &out);
  return true;
}

}  // namespace clock_time
