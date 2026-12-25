#pragma once

/// The web page for drawing on the wall from a phone, at http://chromance-esp32.local (see config::kHostname).
///
/// The page is built from simulator/draw.html. It sends strokes over a WebSocket, in the format of drawing.h. There is no
/// password: anyone on the same network can draw, but nothing else can be changed from here.
namespace draw_server {

/// Call once there is a network.
void begin();

}  // namespace draw_server
