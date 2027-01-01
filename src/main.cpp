// Chromance firmware.
//
//   core 0: controller.cpp decides what to show (button, clock, automatic cycle), and takes orders from home_assistant.cpp
//   core 1: loop() below draws it, 500 times a second
//
// The two sides share nothing but scene_link.h, draw_link.h for drawings from phones, microphone.h for music, and frame_stats.h and watchdog.h
// to tell how they are doing. Layout and animations are in lib/ChromanceCore, which has no Arduino code in it, so the tests and the
// browser simulator run exactly the same animations as the wall.

#include <Arduino.h>
#include <chromance/renderer.h>

#include "clock_time.h"
#include "config.h"
#include "control_link.h"
#include "controller.h"
#include "draw_link.h"
#include "frame_stats.h"
#include "led_output.h"
#include "microphone.h"
#include "rollback.h"
#include "scene_link.h"
#include "watchdog.h"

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
  watchdog::begin();
  rollback::begin();
  led_output::begin();
  draw_link::begin();
  control_link::begin();
  if (config::kMicrophone != config::Microphone::None) microphone::begin();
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
  float secondsOfDay;
  if (clock_time::read(local, &secondsOfDay)) {
    renderer().setTimeOfDay(secondsOfDay);
    renderer().setNewYear(chromance::nearestNewYear(local.tm_year + 1900, local.tm_mon + 1));  // tm counts from 1900 and 0
  }

  draw_link::receive(renderer());
  if (config::kMicrophone != config::Microphone::None) microphone::receive(renderer());
  const bool changed = renderer().render(scene_link::read(), dt);
  if (changed || now - lastSent >= kRefreshMicros) {
    lastSent = now;
    led_output::show(renderer().pixels());
  }
  frame_stats::add(micros() - now);
  watchdog::feed(watchdog::Part::Drawing);
}
