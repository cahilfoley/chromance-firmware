#pragma once

#include <chromance/drawing.h>
#include <chromance/renderer.h>

/// Carries drawings from the web server on core 0 to the drawing loop on core 1, next to scene_link.h.
namespace draw_link {

/// Call before the other functions.
void begin();

/// Web server: pass on an instruction. Waits a moment if the queue is full, then drops it.
void send(const chromance::DrawCommand& command);

/// Web server: copy what is on the wall now. Returns false if the drawing loop doesn't answer.
bool copyDrawing(chromance::Drawing::Saved& bytes);

/// Drawing loop: carry out what has come in. Does a few instructions at a time, so that a frame is never late.
void receive(chromance::Renderer& renderer);

/// Controller: has anyone drawn, or finished, since the last call?
bool takeActivity();
bool takeFinished();

}  // namespace draw_link
