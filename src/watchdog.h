#pragma once

#include <cstdint>

/// Restarts the board if part of it hangs, so that nobody has to pull the plug.
///
/// Every part reports in regularly. A timer, which runs even if everything else has stopped, checks that none has gone
/// quiet for too long.
namespace watchdog {

enum class Part : uint8_t { Drawing, Controller, HomeAssistant, Count };

/// Call first thing at startup. Drawing and Controller have to report in from then on, and HomeAssistant once it has
/// done so for the first time.
void begin();

void feed(Part part);

/// Why the board last started, in a few words. It says so if the watchdog did it, and which part had hung.
const char* lastRestart();

}  // namespace watchdog
