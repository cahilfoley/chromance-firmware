#pragma once

#include <chromance/renderer.h>

/// Listens to the room, and tells core 1 about the music. Runs on core 0. See config::kMicrophone.
///
/// Nothing it hears is stored or sent anywhere. All that leaves this file is a Music: how loud it is, and where the beat is.
namespace microphone {

/// Start listening.
void begin();

/// Whether the wall should dance. It starts out on.
void setEnabled(bool on);
bool enabled();

/// For /status: what it hears now, and how many samples really arrive per second. That should be very close to
/// Listener::kSampleRate, or else the tempo is off by as much. Zero without a microphone.
struct Report {
  float beatsPerMinute;
  float loudness;
  float samplesPerSecond;
};
Report report();

/// Pass on the latest to the renderer. Call from the render loop; it never waits.
void receive(chromance::Renderer& renderer);

}  // namespace microphone
