#pragma once

#include <cstdint>

/// How smoothly the wall is running. The render loop adds to this and the controller reads it, without locks.
namespace frame_stats {

struct Summary {
  float framesPerSecond;
  float slowestMillis;  ///< Longest time spent on any one frame.
};

/// Call from the render loop once per frame.
void add(uint32_t micros);

/// Whether the render loop has finished a frame in the last second.
bool running();

/// Call regularly from the controller. Sums up every half minute.
void update();

/// The most recent summary. All zeros for the first half minute.
Summary latest();

}  // namespace frame_stats
