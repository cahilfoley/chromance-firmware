// Exposes the firmware's renderer to JavaScript. This is the same code that runs on the wall.

#include <chromance/renderer.h>

#include <optional>

using namespace chromance;

namespace {

std::optional<Renderer> instance;

Renderer& renderer() {
  if (!instance) instance.emplace(1);
  return *instance;
}

Scene scene;

}  // namespace

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

EXPORT(ledCount) int ledCount() { return kLedCount; }
EXPORT(stripCount) int stripCount() { return kStripCount; }
EXPORT(animationCount) int animationCount() { return kAnimationCount; }
EXPORT(animationNamePointer) const char* animationNamePointer(int index) { return kAnimationNames[index]; }

EXPORT(isFestive) int isFestive(int index) {
  for (const AnimationId id : kFestivePlaylist) {
    if (static_cast<int>(id) == index) return 1;
  }
  return 0;
}

/// LED positions, in strip lengths from the hub. y points down.
EXPORT(ledX) float ledX(int led) { return renderer().layout().leds[led].position.x; }
EXPORT(ledY) float ledY(int led) { return renderer().layout().leds[led].position.y; }

/// x0, y0, x1, y1 of a strip's two nodes.
EXPORT(stripEnd) float stripEnd(int strip, int component) {
  const Layout& layout = renderer().layout();
  const Point top = layout.nodes[layout.strips[strip].topNode].position;
  const Point bottom = layout.nodes[layout.strips[strip].bottomNode].position;
  const float ends[4] = {top.x, top.y, bottom.x, bottom.y};
  return ends[component & 3];
}

/// Start again from power-on, with the given random seed.
EXPORT(reset) void reset(uint32_t seed) {
  instance.emplace(seed);
  scene = Scene{};
}

EXPORT(choose) void choose(int index) {
  scene.animation = static_cast<AnimationId>(index);
  scene.revision++;
}

EXPORT(setTimeOfDay) void setTimeOfDay(float seconds) { renderer().setTimeOfDay(seconds); }

EXPORT(render) void render(float dt) {
  scene.brightness = 255;
  renderer().render(scene, dt);
}

EXPORT(pixelsPointer) const Rgb8* pixelsPointer() { return renderer().pixels().data(); }
