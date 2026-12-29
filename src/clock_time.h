#pragma once

#include <sys/time.h>
#include <time.h>

namespace clock_time {

/// Local time, or false if it hasn't been fetched from the network yet. Safe to call from either core.
/// `secondsOfDay` counts from midnight and includes the fraction.
inline bool read(tm& out, float* secondsOfDay = nullptr) {
  constexpr time_t kEarliestPlausible = 1700000000;  // the clock starts at 1970 after power-up
  timeval now;  // read once: whole seconds and the rest have to belong together
  gettimeofday(&now, nullptr);
  if (now.tv_sec < kEarliestPlausible) return false;
  localtime_r(&now.tv_sec, &out);
  if (secondsOfDay) {
    const int whole = (out.tm_hour * 60 + out.tm_min) * 60 + out.tm_sec;
    *secondsOfDay = static_cast<float>(whole) + static_cast<float>(now.tv_usec) * 1e-6f;
  }
  return true;
}

}  // namespace clock_time
