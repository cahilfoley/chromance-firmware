#include "control_link.h"

#include <Arduino.h>

#include <atomic>

#include "microphone.h"

namespace control_link {
namespace {

constexpr UBaseType_t kQueueLength = 16;

QueueHandle_t queue = nullptr;
std::atomic<uint32_t> status{0};

}  // namespace

void begin() { queue = xQueueCreate(kQueueLength, sizeof(Command)); }

bool send(Command command) { return xQueueSend(queue, &command, 0) == pdTRUE; }

bool receive(Command& command) { return xQueueReceive(queue, &command, 0) == pdTRUE; }

void publish(const chromance::Show& show) {
  status.store(static_cast<uint32_t>(show.scene().animation) | static_cast<uint32_t>(show.brightness()) << 8 |
               static_cast<uint32_t>(show.scene().enabled) << 16 | static_cast<uint32_t>(show.autoCycle()) << 17 |
               static_cast<uint32_t>(show.party()) << 18 | static_cast<uint32_t>(microphone::enabled()) << 19);
}

Status read() {
  const uint32_t bits = status.load();
  return {static_cast<chromance::AnimationId>(bits & 0xFF), static_cast<uint8_t>(bits >> 8), (bits >> 16 & 1) != 0,
          (bits >> 17 & 1) != 0, (bits >> 18 & 1) != 0, (bits >> 19 & 1) != 0};
}

}  // namespace control_link
