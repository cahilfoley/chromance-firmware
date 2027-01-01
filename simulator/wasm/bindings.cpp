// Exposes the firmware's renderer to JavaScript. This is the same code that runs on the wall.

#include <chromance/renderer.h>

#ifndef DRAWING_ONLY  // see draw_catalog.cpp
#include <chromance/listener.h>
#endif

#include <algorithm>
#include <array>
#include <iterator>
#include <optional>

using namespace chromance;

namespace {

std::optional<Renderer> instance;

Renderer& renderer() {
  if (!instance) instance.emplace(1);
  return *instance;
}

Scene scene;

/// Stands in for the wall's controller while New Year's Eve is being played.
struct Eve {
  Show show{255};
  double time = 0.0;  ///< Seconds after midnight, negative before it.
  double nextCheck = 0.0;
  double started = 0.0;

  const Scene& advance(double dt) {
    time += dt;
    const uint32_t millis = static_cast<uint32_t>((time - started) * 1000.0);
    const bool before = time < 0.0;
    const double secondsOfDay = before ? time + 86400.0 : time;
    if (time >= nextCheck) {
      nextCheck = time + 1.0;  // the wall looks at its clock once a second too
      show.followCalendar(before ? 12 : 1, before ? 31 : 1, static_cast<int>(secondsOfDay), millis);
    }
    show.tick(millis);
    renderer().setTimeOfDay(static_cast<float>(secondsOfDay));
    return show.scene();
  }
};
std::optional<Eve> eve;

/// Stands in for the wall's controller while party mode is on.
struct Party {
  Show show{255};
  double time = 0.0;

  Party() { show.setParty(true, 0); }
  const Scene& advance(double dt) {
    time += dt;
    show.tick(static_cast<uint32_t>(time * 1000.0));
    return show.scene();
  }
};
std::optional<Party> party;

const Scene& shownScene() { return eve ? eve->show.scene() : (party ? party->show.scene() : scene); }

std::array<Light, kLedCount> average;

}  // namespace

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

EXPORT(ledCount) int ledCount() { return kLedCount; }
EXPORT(stripCount) int stripCount() { return kStripCount; }
EXPORT(animationCount) int animationCount() { return kAnimationCount; }
EXPORT(animationNamePointer) const char* animationNamePointer(int index) { return kAnimationNames[index]; }

/// Which list an animation belongs in: 0 everyday, 1 Christmas, 2 Australia Day, 3 on trial, 4 New Year,
/// 5 Halloween, 6 party mode.
EXPORT(animationGroup) int animationGroup(int index) {
  const auto isIn = [index](const auto& list) {
    return std::any_of(std::begin(list), std::end(list), [index](AnimationId id) { return static_cast<int>(id) == index; });
  };
  if (isIn(kEverydayPlaylist)) return 0;  // some of these also turn up in a season
  if (isIn(kChristmasPlaylist)) return 1;
  if (isIn(kAustraliaPlaylist)) return 2;
  if (isIn(kCandidates)) return 3;
  if (isIn(kNewYearPlaylist) || index == static_cast<int>(AnimationId::NewYearCountdown)) return 4;
  if (isIn(kHalloweenPlaylist)) return 5;
  return isIn(kPartyPlaylist) ? 6 : 0;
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
  eve.reset();
  party.reset();
}

EXPORT(choose) void choose(int index) {
  scene = shownScene();  // so that the revision goes on from there
  scene.party = false;
  eve.reset();
  party.reset();
  scene.animation = static_cast<AnimationId>(index);
  scene.revision++;
}

/// Switch party mode on, and let the wall work through its playlist.
EXPORT(playParty) void playParty() {
  reset(1);
  party.emplace();
}

/// Play the night of New Year's Eve from a number of seconds after midnight, negative before it, with the wall deciding for
/// itself what to show.
EXPORT(playEve) void playEve(double seconds) {
  reset(1);
  eve.emplace();
  eve->time = eve->started = eve->nextCheck = seconds;
}
/// Where it has got to.
EXPORT(eveTime) double eveTime() { return eve ? eve->time : 0.0; }
EXPORT(shownAnimation) int shownAnimation() { return static_cast<int>(shownScene().animation); }

#ifndef DRAWING_ONLY
/// The parts of the midnight show, in order.
EXPORT(showPartCount) int showPartCount() { return MidnightShow::partCount(); }
EXPORT(showPartName) const char* showPartName(int index) { return MidnightShow::part(index).name; }
EXPORT(showPartStart) float showPartStart(int index) { return MidnightShow::part(index).start; }
#else
EXPORT(showPartCount) int showPartCount() { return 0; }
#endif

EXPORT(setNewYear) void setNewYear(int year) { renderer().setNewYear(year); }
EXPORT(setTimeOfDay) void setTimeOfDay(float seconds) { renderer().setTimeOfDay(seconds); }

/// Advance by `dt` seconds in the same small steps as the wall, and average the light over them. That is what an eye sees:
/// at 60 frames a second a fast pulse would otherwise jump from place to place.
EXPORT(render) void render(float dt) {
  constexpr float kWallStep = 0.002f;
  constexpr float kLongest = 0.1f;  // after a pause, carry on instead of catching up
  dt = std::min(dt, kLongest);
  const int steps = std::max(1, static_cast<int>(dt / kWallStep + 0.5f));

  static std::array<uint32_t, kLedCount * 3> sum;
  sum.fill(0);
  scene.brightness = 255;
  for (int step = 0; step < steps; step++) {
    const float stepSeconds = dt / static_cast<float>(steps);
    const Scene& now = eve ? eve->advance(stepSeconds) : (party ? party->advance(stepSeconds) : scene);
    renderer().render(now, stepSeconds);
    for (int i = 0; i < kLedCount; i++) {
      const Light& light = renderer().pixels()[i];
      sum[i * 3] += light.r;
      sum[i * 3 + 1] += light.g;
      sum[i * 3 + 2] += light.b;
    }
  }
  const auto mean = [steps](uint32_t total) { return static_cast<uint16_t>(total / static_cast<uint32_t>(steps)); };
  for (int i = 0; i < kLedCount; i++) average[i] = {mean(sum[i * 3]), mean(sum[i * 3 + 1]), mean(sum[i * 3 + 2])};
}

EXPORT(pixelsPointer) const Light* pixelsPointer() { return average.data(); }

#ifndef DRAWING_ONLY

// Music. JavaScript puts sound in the buffer, at soundRate() samples a second, and says how many samples there are.

namespace {

std::optional<Listener> listener;
std::array<float, 4096> soundBuffer;

}  // namespace

EXPORT(soundRate) int soundRate() { return Listener::kSampleRate; }
EXPORT(soundBufferPointer) float* soundBufferPointer() { return soundBuffer.data(); }
EXPORT(soundBufferSize) int soundBufferSize() { return static_cast<int>(soundBuffer.size()); }
EXPORT(hearSound) void hearSound(int count) {
  if (!listener) listener.emplace();
  listener->hear(soundBuffer.data(), count);
  renderer().setMusic(listener->music());
}
EXPORT(stopListening) void stopListening() {
  listener.reset();
  renderer().setMusic(Music{});
}
/// Beats per minute, or 0 if it hears no beat.
EXPORT(heardTempo) float heardTempo() { return listener ? 60.0f * listener->music().beatsPerSecond : 0.0f; }

#endif

// Drawing. JavaScript puts a message or a saved drawing in the buffer, then says what to do with it.

namespace {

Drawing::Saved drawBuffer;

}  // namespace

EXPORT(drawBufferPointer) uint8_t* drawBufferPointer() { return drawBuffer.data(); }
EXPORT(drawBufferSize) int drawBufferSize() { return static_cast<int>(drawBuffer.size()); }

/// Carry out the message in the buffer, which has the same format as one sent to the wall.
EXPORT(runDrawMessage) void runDrawMessage(int size) {
  DrawCommand command;
  size_t position = 0;
  while (readCommand(drawBuffer.data(), static_cast<size_t>(size), position, command)) renderer().draw(command);
}

EXPORT(loadDrawing) void loadDrawing() { renderer().drawing().load(drawBuffer); }
