#pragma once

// Settings you might reasonably want to change. WiFi and MQTT credentials live in secrets.h.
// Colours are in lib/ChromanceCore/src/chromance/theme.h, and the animation playlists in catalog.h next to it.

#include <chromance/daylight.h>

#include <cstdint>

namespace config {

constexpr char kHostname[] = "chromance-esp32";

/// When true, brightness follows the daylight schedule only until the first time sync, then Home Assistant owns it.
/// When false, the schedule is followed all day.
constexpr bool kHomeAssistantEnabled = true;

// Time. The offsets are in seconds.
constexpr const char* kNtpServers[3] = {"pool.ntp.org", "time.cloudflare.com", "time.google.com"};  // tried in turn
constexpr uint32_t kClockSyncMillis = 60 * 60 * 1000;
constexpr long kUtcOffset = 8 * 60 * 60;
constexpr int kDaylightSavingOffset = 0;

/// Full brightness from 10:00 to 18:00, dim from 21:00 to 07:00, ramping in between.
/// Without Home Assistant, a night brightness of 0 also puts the board into deep sleep overnight.
constexpr chromance::Daylight kDaylight = {255, 50, 7 * 60, 10 * 60, 18 * 60, 21 * 60};

/// The BOOT button on the dev board. Click to step through the animations.
constexpr uint8_t kButtonPin = 0;

/// The microphone that lets the wall dance to music, if there is one. The sound is analysed on the spot, and never stored or
/// sent anywhere. Power either kind from 3.3 V, never 5 V.
///   Digital:  an INMP441. SCK, WS and SD go to the pins below, and L/R to GND.
///   Analogue: a MAX4466 or similar. OUT goes to the pin below, which has to be one of GPIO 32 to 39, because WiFi needs
///             the other analogue inputs. With music playing, turn its little screw up until /status finds the beat.
enum class Microphone { None, Digital, Analogue };
constexpr Microphone kMicrophone = Microphone::None;
constexpr int kMicrophoneClockPin = 18;     // SCK
constexpr int kMicrophoneWordPin = 19;      // WS
constexpr int kMicrophoneDataPin = 23;      // SD
constexpr int kMicrophoneAnaloguePin = 34;  // OUT

/// Limit on LED current in milliamps at 5 V, or 0 for no limit. All 560 LEDs at full white can draw over 30 A, so set
/// this if your power supply can't deliver that. The wall is dimmed to stay below it.
constexpr uint32_t kMaxMilliamps = 0;

}  // namespace config
