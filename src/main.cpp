// Chromance firmware.
//
//   core 0: controller.cpp decides what to show (Home Assistant, button, clock, automatic cycle)
//   core 1: loop() below draws it, 500 times a second
//
// The two sides share nothing but scene_link.h, draw_link.h for drawings from phones, and frame_stats.h for
// measurements. Layout and animations are in lib/ChromanceCore, which has no Arduino code in it, so the tests and the
// browser simulator run exactly the same animations as the wall.

#include <Arduino.h>
#include <chromance/renderer.h>
#include <sys/time.h>

#include "clock_time.h"
#include "controller.h"
#include "draw_link.h"
#include "frame_stats.h"
#include "led_output.h"
#include "rollback.h"
#include "scene_link.h"

namespace {

/// A tick is a millisecond. Drawing and sending overlap, and each fits in this.
constexpr TickType_t kFrameTicks = 2;

/// Resend an unchanged picture this often, in case electrical noise has corrupted an LED.
constexpr uint32_t kRefreshMicros = 1000000;

chromance::Renderer& renderer() {
  // Built on first use, once the hardware random number generator is available.
  static chromance::Renderer instance(esp_random());
  return instance;
}

}  // namespace

void setup() {
  Serial.begin(115200);
  rollback::begin();
  led_output::begin();
  draw_link::begin();
  controller::start();
}

void loop() {
  static TickType_t lastWake = xTaskGetTickCount();
  static uint32_t lastFrame = micros();
  static uint32_t lastSent = 0;

  // Evenly spaced frames look smoother than the most frames possible. If one overruns, start counting again from now.
  if (xTaskGetTickCount() - lastWake > kFrameTicks) lastWake = xTaskGetTickCount();
  vTaskDelayUntil(&lastWake, kFrameTicks);

  const uint32_t now = micros();
  const float dt = static_cast<float>(now - lastFrame) * 1e-6f;
  lastFrame = now;

  tm local;
  if (clock_time::read(local)) {
    timeval precise;
    gettimeofday(&precise, nullptr);
    const int whole = (local.tm_hour * 60 + local.tm_min) * 60 + local.tm_sec;
    renderer().setTimeOfDay(static_cast<float>(whole) + static_cast<float>(precise.tv_usec) * 1e-6f);
  }

  draw_link::receive(renderer());
  const bool changed = renderer().render(scene_link::read(), dt);
  if (changed || now - lastSent >= kRefreshMicros) {
    lastSent = now;
    led_output::show(renderer().pixels());
  }
  frame_stats::add(micros() - now);
}
