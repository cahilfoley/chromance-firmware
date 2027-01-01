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

/// Pass on the latest to the renderer. Call from the render loop; it never waits.
void receive(chromance::Renderer& renderer);

}  // namespace microphone
