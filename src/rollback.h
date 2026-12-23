#pragma once

/// Safety net for updates over WiFi.
///
/// The board keeps the previous firmware when it is updated. New firmware is on trial until it has been online and
/// running normally for a while. If it crashes, hangs or can't connect before then, the board returns to the old
/// version. Firmware flashed over USB, or that has already passed, is never rolled back.
namespace rollback {

/// Start the trial if this firmware is new. The deadline has its own timer, so it holds even if everything else hangs.
void begin();

/// Call on every pass of the control loop while online. After enough healthy time, the firmware is kept.
void reportHealthy();

}  // namespace rollback
