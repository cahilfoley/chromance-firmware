#pragma once

/// Everything except drawing: the button, WiFi, OTA updates, Home Assistant, the clock and the automatic cycle.
namespace controller {

/// Start the controller as its own task on core 0. Returns immediately.
void start();

}  // namespace controller
