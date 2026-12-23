#include "frame_stats.h"

#include <Arduino.h>

#include <atomic>

namespace frame_stats {
namespace {

std::atomic<uint32_t> frames{0};
std::atomic<uint32_t> slowest{0};
std::atomic<uint32_t> lastFrameMillis{0};

}  // namespace

void add(uint32_t micros) {
  frames++;
  lastFrameMillis.store(millis());
  // If take() resets this between the two steps, one stale maximum carries over. That does no harm.
  if (micros > slowest.load()) slowest.store(micros);
}

bool running() {
  const uint32_t last = lastFrameMillis.load();  // before millis(), so that it can't be later
  return frames.load() > 0 && millis() - last < 1000;
}

Summary take() {
  static uint32_t since = 0;
  const uint32_t now = millis();
  const uint32_t elapsed = max<uint32_t>(now - since, 1);
  since = now;
  return {static_cast<float>(frames.exchange(0)) * 1000.0f / static_cast<float>(elapsed),
          static_cast<float>(slowest.exchange(0)) / 1000.0f};
}

}  // namespace frame_stats
