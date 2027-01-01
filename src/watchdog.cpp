#include "watchdog.h"

#include <Arduino.h>
#include <esp_system.h>
#include <esp_timer.h>

#include <atomic>

namespace watchdog {
namespace {

constexpr int kPartCount = static_cast<int>(Part::Count);
constexpr uint64_t kCheckMicros = 1000000;
/// The controller may be held up for a while by an update that stalls, and Home Assistant by a broker that doesn't answer:
/// 3 s to connect, 15 s to be let in, and a slow name lookup before that.
constexpr uint32_t kLimitMillis[kPartCount] = {10000, 60000, 120000};
constexpr const char* kRestartText[kPartCount] = {"drawing hung", "controller hung", "Home Assistant link hung"};

std::atomic<uint32_t> lastFed[kPartCount];
std::atomic<bool> watched[kPartCount];

/// Survives a restart, but not a power cut, after which it holds anything at all. So it has to look right to count.
constexpr uint32_t kMagic = 0xC4A0D000;
RTC_NOINIT_ATTR uint32_t culprit;
const char* restartText = "unknown";

const char* describe(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON:
      return "power on";
    case ESP_RST_SW:
      return "update or planned restart";
    case ESP_RST_PANIC:
      return "crash";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:
      return "system watchdog";
    case ESP_RST_BROWNOUT:
      return "supply voltage dropped";
    case ESP_RST_DEEPSLEEP:
      return "woke from sleep";
    default:
      return "other";
  }
}

void check(void*) {
  for (int i = 0; i < kPartCount; i++) {
    if (!watched[i].load()) continue;
    const uint32_t fed = lastFed[i].load();  // before millis(), so that it can't be later
    if (millis() - fed < kLimitMillis[i]) continue;
    culprit = kMagic | static_cast<uint32_t>(i);
    esp_restart();
  }
}

}  // namespace

void begin() {
  const esp_reset_reason_t reason = esp_reset_reason();
  const uint32_t part = culprit ^ kMagic;
  restartText = reason == ESP_RST_SW && part < static_cast<uint32_t>(kPartCount) ? kRestartText[part] : describe(reason);
  culprit = 0;
  Serial.printf("[Watchdog] Started after: %s\n", restartText);

  feed(Part::Drawing);
  feed(Part::Controller);
  esp_timer_create_args_t args = {};
  args.callback = check;
  args.name = "watchdog";
  esp_timer_handle_t timer = nullptr;
  if (esp_timer_create(&args, &timer) == ESP_OK) esp_timer_start_periodic(timer, kCheckMicros);
}

void feed(Part part) {
  const int i = static_cast<int>(part);
  lastFed[i].store(millis());
  watched[i].store(true);
}

const char* lastRestart() { return restartText; }

}  // namespace watchdog
