#include "frame_stats.h"

#include <Arduino.h>

#include <atomic>

namespace frame_stats {
namespace {

std::atomic<uint32_t> frames{0};
std::atomic<uint32_t> slowest{0};
std::atomic<uint32_t> lastFrameMillis{0};

constexpr uint32_t kSummaryMillis = 30000;
std::atomic<float> latestRate{0.0f};
std::atomic<float> latestSlowest{0.0f};

}  // namespace

void add(uint32_t micros) {
  frames++;
  lastFrameMillis.store(millis());
  // If update() resets this between the two steps, one stale maximum carries over. That does no harm.
  if (micros > slowest.load()) slowest.store(micros);
}

bool running() {
  const uint32_t last = lastFrameMillis.load();  // before millis(), so that it can't be later
  return last > 0 && millis() - last < 1000;
}

void update() {
  static uint32_t since = 0;
  const uint32_t now = millis();
  const uint32_t elapsed = now - since;
  if (elapsed < kSummaryMillis) return;
  since = now;
  latestRate.store(static_cast<float>(frames.exchange(0)) * 1000.0f / static_cast<float>(elapsed));
  latestSlowest.store(static_cast<float>(slowest.exchange(0)) / 1000.0f);
}

Summary latest() { return {latestRate.load(), latestSlowest.load()}; }

}  // namespace frame_stats
