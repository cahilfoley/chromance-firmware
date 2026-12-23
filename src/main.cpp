// Chromance firmware.
//
//   core 0: controller.cpp decides what to show (Home Assistant, button, clock, automatic cycle)
//   core 1: loop() below draws it, as fast as the LEDs can be updated
//
// The two sides share nothing but scene_link.h. Layout and animations are in lib/ChromanceCore, which has no Arduino
// code in it, so the tests and the browser simulator run exactly the same animations as the wall.

#include <Arduino.h>
#include <chromance/renderer.h>
#include <sys/time.h>

#include "clock_time.h"
#include "controller.h"
#include "led_output.h"
#include "rollback.h"
#include "scene_link.h"

namespace {

/// Resend an unchanged picture this often, in case electrical noise has corrupted an LED.
constexpr uint32_t kRefreshMicros = 1000000;

chromance::Renderer& renderer() {
  // Built on first use, once the hardware random number generator is available.
  static chromance::Renderer instance(esp_random());
  return instance;
}

#ifdef CHROMANCE_PROFILE
/// Print the frame rate and the split between drawing and sending, once a second.
void profile(uint32_t drawMicros, uint32_t sendMicros) {
  static uint32_t frames = 0, draw = 0, send = 0, since = millis();
  frames++;
  draw += drawMicros;
  send += sendMicros;
  if (millis() - since < 1000) return;
  Serial.printf("[Profile] %u fps, draw %u us, send %u us\n", frames, draw / frames, send / frames);
  frames = draw = send = 0;
  since = millis();
}
#endif

}  // namespace

void setup() {
  Serial.begin(115200);
  rollback::begin();
  led_output::begin();
  controller::start();
}

void loop() {
  static uint32_t lastFrame = micros();
  static uint32_t lastSent = 0;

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

  const bool changed = renderer().render(scene_link::read(), dt);
  const uint32_t drawn = micros();

  if (changed || now - lastSent >= kRefreshMicros) {
    lastSent = now;
    led_output::show(renderer().pixels(), renderer().brightness());
  } else {
    delay(5);  // a still picture doesn't need hundreds of checks a second
  }

#ifdef CHROMANCE_PROFILE
  profile(drawn - now, micros() - drawn);
#else
  (void)drawn;
#endif
}
