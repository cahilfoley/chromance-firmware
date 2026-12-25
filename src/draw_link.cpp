#include "draw_link.h"

#include <Arduino.h>

#include <atomic>

namespace draw_link {
namespace {

using chromance::DrawCommand;

constexpr UBaseType_t kQueueLength = 64;
constexpr int kPerFrame = 3;

QueueHandle_t queue = nullptr;
std::atomic<bool> active{false};
std::atomic<bool> finished{false};

// The drawing loop makes the copy itself, between two frames, so the web server never sees a half-finished one.
chromance::Drawing::Saved copy;
std::atomic<bool> copyWanted{false};
SemaphoreHandle_t copyReady = nullptr;

}  // namespace

void begin() {
  queue = xQueueCreate(kQueueLength, sizeof(DrawCommand));
  copyReady = xSemaphoreCreateBinary();
}

void send(const DrawCommand& command) {
  if (command.type == DrawCommand::Type::Finish) {
    finished.store(true);
    return;
  }
  active.store(true);
  xQueueSend(queue, &command, pdMS_TO_TICKS(50));
}

bool copyDrawing(chromance::Drawing::Saved& bytes) {
  xSemaphoreTake(copyReady, 0);  // left over from a request that gave up
  copyWanted.store(true);
  if (xSemaphoreTake(copyReady, pdMS_TO_TICKS(200)) != pdTRUE) return false;
  bytes = copy;
  return true;
}

void receive(chromance::Renderer& renderer) {
  DrawCommand command;
  for (int i = 0; i < kPerFrame && xQueueReceive(queue, &command, 0) == pdTRUE; i++) renderer.draw(command);
  if (copyWanted.exchange(false)) {
    renderer.drawing().save(copy);
    xSemaphoreGive(copyReady);
  }
}

bool takeActivity() { return active.exchange(false); }
bool takeFinished() { return finished.exchange(false); }

}  // namespace draw_link
