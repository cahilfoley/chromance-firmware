#include "rollback.h"

#include <Arduino.h>
#include <esp_ota_ops.h>
#include <esp_timer.h>

/// Called by the Arduino core at startup. Returning true stops it from approving new firmware before it has proved
/// itself.
extern "C" bool verifyRollbackLater() { return true; }

namespace rollback {
namespace {

constexpr uint64_t kTrialMicros = 3ULL * 60ULL * 1000000ULL;
constexpr unsigned long kHealthyMillis = 30000;

esp_timer_handle_t deadline = nullptr;  ///< Null unless on trial.
unsigned long healthySince = 0;

bool isNewFirmware() {
  esp_ota_img_states_t state;
  return esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
         state == ESP_OTA_IMG_PENDING_VERIFY;
}

}  // namespace

void begin() {
  if (!isNewFirmware()) return;
  Serial.println("[OTA] New firmware, on trial");
  esp_timer_create_args_t args = {};
  // The bootloader goes back to the previous version when firmware restarts without having been approved.
  args.callback = [](void*) { esp_restart(); };
  args.name = "rollback";
  if (esp_timer_create(&args, &deadline) == ESP_OK) esp_timer_start_once(deadline, kTrialMicros);
}

void reportHealthy() {
  if (!deadline) return;
  if (healthySince == 0) healthySince = millis();
  if (millis() - healthySince < kHealthyMillis) return;

  esp_timer_stop(deadline);
  esp_timer_delete(deadline);
  deadline = nullptr;
  esp_ota_mark_app_valid_cancel_rollback();
  Serial.println("[OTA] New firmware is working, keeping it");
}

}  // namespace rollback
