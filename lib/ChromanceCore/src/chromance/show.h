#pragma once

#include <cstdint>

#include "chromance/catalog.h"
#include "chromance/season.h"

namespace chromance {

/// Everything the renderer needs to be told. Packs into 32 bits so one thread can hand it to another through a single
/// atomic, with no lock and no chance of seeing half an update.
struct Scene {
  AnimationId animation = AnimationId::StarTwinkle;
  uint8_t brightness = 0;
  bool enabled = true;
  /// Changes on every selection, so that choosing the current animation again restarts it.
  uint8_t revision = 0;
  /// Play the New Year's Eve show now, once, instead of following the clock.
  bool onDemand = false;
  /// Party mode is on, so animations that have a livelier version show that.
  bool party = false;

  constexpr uint32_t pack() const {
    return static_cast<uint32_t>(animation) | static_cast<uint32_t>(brightness) << 8 |
           static_cast<uint32_t>(revision) << 16 | static_cast<uint32_t>(enabled) << 24 |
           static_cast<uint32_t>(onDemand) << 25 | static_cast<uint32_t>(party) << 26;
  }
  static constexpr Scene unpack(uint32_t bits) {
    Scene scene;
    scene.animation = static_cast<AnimationId>(bits & 0xFF);
    scene.brightness = static_cast<uint8_t>(bits >> 8);
    scene.revision = static_cast<uint8_t>(bits >> 16);
    scene.enabled = ((bits >> 24) & 1) != 0;
    scene.onDemand = ((bits >> 25) & 1) != 0;
    scene.party = ((bits >> 26) & 1) != 0;
    return scene;
  }
};

/// Decides what should be on the wall: power, brightness, the chosen animation and the automatic cycle.
/// Not thread-safe by design. One thread owns it and publishes scene() to the renderer.
class Show {
 public:
  static constexpr uint32_t kCycleMillis = 30000;
  static constexpr uint32_t kPartyCycleMillis = 16000;
  /// How long a drawing stays after the last stroke.
  static constexpr uint32_t kDrawingMillis = 120000;

  explicit Show(uint8_t brightness, uint32_t nowMillis = 0);

  const Scene& scene() const { return scene_; }
  bool autoCycle() const { return autoCycle_; }
  Season season() const { return season_; }

  /// Switch the wall on or off. Off also ends a performance and party mode.
  void setEnabled(bool enabled, uint32_t nowMillis);
  /// The wall ignores this, and shines at full brightness, on the night of New Year's Eve and during the countdown and
  /// performances. Lighting automations dim it in the evening. The latest value counts again afterwards.
  void setBrightness(uint8_t brightness);
  /// What was asked for. What the wall does is in scene().
  uint8_t brightness() const { return brightness_; }
  void setAutoCycle(bool on) { autoCycle_ = on; }

  /// Show one animation and stay on it.
  void choose(AnimationId id, uint32_t nowMillis);

  /// Cycle through the party playlist instead of the one for the time of year. Switches the wall on if need be. Ends when
  /// switched off here, when the wall is switched off, or when someone chooses an animation. Except in that last case, the
  /// wall goes back to what it was doing before.
  void setParty(bool on, uint32_t nowMillis);
  bool party() const { return party_; }

  /// Step through every animation, including the ones that never appear in the automatic cycle. In party mode, step through
  /// the party playlist.
  void chooseNext(uint32_t nowMillis);

  /// Someone is drawing. Show it until they finish or stop for a while, then go back to what was on.
  /// Has no effect during the countdown or a performance.
  void draw(uint32_t nowMillis);
  void finishDrawing(uint32_t nowMillis);

  /// Play the last seconds of the New Year's Eve countdown and the whole show, once, at any time of year. Switches the wall
  /// on if need be. Afterwards everything goes back to how it was. Calling this again starts it over; choosing something
  /// else or switching off ends it. The real countdown always comes first: it cuts a performance short, and can't be
  /// interrupted.
  void perform(uint32_t nowMillis);
  bool performing() const { return performing_; }

  /// Swap to the playlist for the time of year.
  void setSeason(Season season, uint32_t nowMillis);

  /// Call about once a second, once the time is known. Follows the seasons, and puts the countdown on around midnight on New
  /// Year's Eve, in Sydney and then here, whatever else is showing. Afterwards the wall goes back to what was on. Choosing something else calls the
  /// countdown off. It doesn't switch the wall on.
  void followCalendar(int month, int day, int secondsOfDay, uint32_t nowMillis);

  /// Call regularly. Moves the automatic cycle on when it is due.
  void tick(uint32_t nowMillis);

 private:
  void show(AnimationId id, uint32_t nowMillis);
  void showFromPlaylist(uint32_t nowMillis);
  void resume(uint32_t nowMillis);
  void updateBrightness();
  bool interrupted() const { return drawing_ || countingDown_ || performing_; }

  Scene scene_;
  uint8_t brightness_;
  bool newYearsNight_ = false;
  bool autoCycle_ = true;
  Season season_ = Season::Everyday;
  int playlistIndex_ = 0;
  uint32_t changedAt_ = 0;

  bool drawing_ = false;  ///< Interrupted by draw(). False if LiveDraw was chosen by hand.
  bool countdownDue_ = false;
  bool countingDown_ = false;  ///< Interrupted by followCalendar(). False if it was called off or chosen by hand.
  bool performing_ = false;    ///< Interrupted by perform().
  bool wasOff_ = false;        ///< perform() switched the wall on, so it goes off again afterwards.
  bool party_ = false;
  struct {
    bool autoCycle;
    int playlistIndex;
    AnimationId animation;
  } beforeParty_{};
  AnimationId interrupted_ = AnimationId::StarTwinkle;  ///< By any of them.
  uint32_t performedAt_ = 0;
  uint32_t drawnAt_ = 0;
};

}  // namespace chromance
