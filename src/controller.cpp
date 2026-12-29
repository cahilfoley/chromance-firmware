#include "controller.h"

#include <Arduino.h>
#include <OneButton.h>
#include <chromance/show.h>
#include <esp_sntp.h>

#include "clock_time.h"
#include "config.h"
#include "connectivity.h"
#include "draw_link.h"
#include "draw_server.h"
#include "frame_stats.h"
#include "home_assistant.h"
#include "rollback.h"
#include "scene_link.h"
#include "secrets.h"

namespace controller {
namespace {

using chromance::Show;

constexpr unsigned long kClockCheckMillis = 1000;

bool wokenByButton() { return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0; }

void sleepUntilMorning(Show& show, Connectivity& connectivity, int minutes) {
  // Wake at least hourly to correct for clock drift. The button wakes the board early.
  const int seconds = constrain(minutes * 60, 30, 60 * 60);
  Serial.printf("[Power] Sleeping for %d seconds\n", seconds);

  show.setEnabled(false, millis());
  scene_link::publish(show.scene());
  delay(1000);  // let the render loop fade to black

  connectivity.shutDown();
  Serial.flush();
  esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(config::kButtonPin), 0);
  esp_deep_sleep(static_cast<uint64_t>(seconds) * 1000000ULL);
}

/// Apply everything that depends on the time of day or year.
void followClock(Show& show, Connectivity& connectivity, const HomeAssistant& homeAssistant) {
  static bool appliedOnce = false;
  tm now;
  if (!clock_time::read(now)) return;

  const int minute = now.tm_hour * 60 + now.tm_min;
  show.followCalendar(now.tm_mon + 1, now.tm_mday, minute * 60 + now.tm_sec, millis());  // tm_mon counts from 0

  // With Home Assistant in charge, only replace the cautious night-time brightness used at startup.
  if (!config::kHomeAssistantEnabled || (!appliedOnce && !homeAssistant.hasSetBrightness())) {
    show.setBrightness(config::kDaylight.brightnessAt(minute));
  }
  appliedOnce = true;

  if (!config::kHomeAssistantEnabled && config::kDaylight.nightBrightness == 0 && config::kDaylight.isNight(minute)) {
    // Someone who pressed the button at night wants to see something, so stay up for an hour.
    const bool stayAwake = wokenByButton() && millis() < 60UL * 60UL * 1000UL;
    if (!stayAwake) sleepUntilMorning(show, connectivity, config::kDaylight.minutesUntilMorning(minute));
  }
}

void run(void*) {
  // Static so that these don't use up the task's stack.
  static Show show(config::kDaylight.nightBrightness, millis());
  static Connectivity connectivity;
  static HomeAssistant homeAssistant(show);
  static OneButton button(config::kButtonPin, true, true);

  // An OTA upload can keep this core busy for longer than the idle task's watchdog allows.
  disableCore0WDT();

  button.attachClick([]() { show.chooseNext(millis()); });
  connectivity.begin(wifiSSID, wifiPassword);
  sntp_set_sync_interval(config::kClockSyncMillis);
  configTime(config::kUtcOffset, config::kDaylightSavingOffset, config::kNtpServers[0], config::kNtpServers[1],
             config::kNtpServers[2]);
  if (config::kHomeAssistantEnabled) {
    homeAssistant.begin({mqttBroker, static_cast<uint16_t>(mqttPort), mqttUsername, mqttPassword});
  }

  unsigned long lastClockCheck = millis() - kClockCheckMillis;
  while (true) {
    button.tick();
    connectivity.loop();
    if (connectivity.connected()) {
      if (config::kHomeAssistantEnabled) homeAssistant.loop();
      static bool serving = false;
      if (!serving) {
        serving = true;
        draw_server::begin();
      }
      if (frame_stats::running()) rollback::reportHealthy();
    }

    if (millis() - lastClockCheck >= kClockCheckMillis) {
      lastClockCheck = millis();
      followClock(show, connectivity, homeAssistant);
    }

    if (draw_link::takeActivity()) show.draw(millis());
    if (draw_link::takeFinished()) show.finishDrawing(millis());
    show.tick(millis());
    scene_link::publish(show.scene());
    delay(1);
  }
}

}  // namespace

void start() {
  constexpr uint32_t kStackBytes = 10240;
  constexpr UBaseType_t kPriority = 1;
  constexpr BaseType_t kCore = 0;
  xTaskCreatePinnedToCore(run, "controller", kStackBytes, nullptr, kPriority, nullptr, kCore);
}

}  // namespace controller
