#pragma once

#include <chromance/show.h>

/// The only thing shared between the two cores.
///
/// Core 0 decides what should be on the wall and publishes it here. Core 1 reads it at the start of every frame. A Scene
/// packs into one 32-bit atomic, so no locks are needed and the render loop never waits for the network.
namespace scene_link {

void publish(const chromance::Scene& scene);

/// The latest scene. Switched off for as long as a blackout is in force.
chromance::Scene read();

/// Temporarily force the wall off without touching the user's settings.
void setBlackout(bool on);

}  // namespace scene_link
