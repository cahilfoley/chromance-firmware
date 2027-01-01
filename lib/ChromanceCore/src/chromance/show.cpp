#include "chromance/show.h"

#include <iterator>

namespace chromance {

Show::Show(uint8_t brightness, uint32_t nowMillis) : brightness_(brightness) {
  showFromPlaylist(nowMillis);
}

void Show::setEnabled(bool enabled, uint32_t nowMillis) {
  if (enabled == scene_.enabled) return;  // Home Assistant also says "on" when only the brightness changes
  scene_.enabled = enabled;
  wasOff_ = false;
  if (performing_) {
    performing_ = false;
    resume(nowMillis);
  }
  if (!enabled) setParty(false, nowMillis);
}

void Show::setBrightness(uint8_t brightness) {
  brightness_ = brightness;
  updateBrightness();
}

void Show::updateBrightness() {
  scene_.brightness = newYearsNight_ || countingDown_ || performing_ ? 255 : brightness_;
}

void Show::choose(AnimationId id, uint32_t nowMillis) {
  autoCycle_ = party_ = false;
  drawing_ = countingDown_ = performing_ = wasOff_ = false;
  show(id, nowMillis);
}

void Show::setParty(bool on, uint32_t nowMillis) {
  if (on && !scene_.enabled) scene_.enabled = true;
  if (on == party_) return;
  party_ = on;
  if (on) {
    wasOff_ = false;  // a performance must not switch the party off
    beforeParty_ = {autoCycle_, playlistIndex_, interrupted() ? interrupted_ : scene_.animation};
    drawing_ = false;  // only now, or the drawing would count as what was on before
    autoCycle_ = true;
    playlistIndex_ = 0;
  } else {
    autoCycle_ = beforeParty_.autoCycle;
    playlistIndex_ = beforeParty_.playlistIndex;
    interrupted_ = beforeParty_.animation;
  }
  // The countdown and a performance play on, and lead to the new playlist afterwards.
  if (!interrupted()) resume(nowMillis);
}

void Show::chooseNext(uint32_t nowMillis) {
  int next = static_cast<int>(interrupted() ? interrupted_ : scene_.animation);
  drawing_ = countingDown_ = performing_ = wasOff_ = false;
  if (party_) {
    playlistIndex_++;
    return showFromPlaylist(nowMillis);
  }
  // An empty drawing and the test pattern would only look broken.
  do {
    next = (next + 1) % kAnimationCount;
  } while (next == static_cast<int>(AnimationId::LiveDraw) || next == static_cast<int>(AnimationId::LayoutTest));
  show(static_cast<AnimationId>(next), nowMillis);
}

void Show::draw(uint32_t nowMillis) {
  if (countingDown_ || performing_) return;
  drawnAt_ = nowMillis;
  if (scene_.animation == AnimationId::LiveDraw) return;
  interrupted_ = scene_.animation;
  drawing_ = true;
  show(AnimationId::LiveDraw, nowMillis);
}

void Show::finishDrawing(uint32_t nowMillis) {
  if (!drawing_) return;
  drawing_ = false;
  resume(nowMillis);
}

void Show::perform(uint32_t nowMillis) {
  if (!scene_.enabled) {
    scene_.enabled = true;
    wasOff_ = true;
  }
  if (countingDown_) return;  // this is the real thing
  if (!interrupted()) interrupted_ = scene_.animation;
  drawing_ = false;
  performing_ = true;
  performedAt_ = nowMillis;
  show(AnimationId::NewYearCountdown, nowMillis);
  scene_.onDemand = true;
}

void Show::setSeason(Season season, uint32_t nowMillis) {
  if (season == season_) return;
  season_ = season;
  if (party_) {
    beforeParty_.playlistIndex = 0;
    return;
  }
  playlistIndex_ = 0;
  if (autoCycle_ && !interrupted()) showFromPlaylist(nowMillis);
}

void Show::followCalendar(int month, int day, int secondsOfDay, uint32_t nowMillis) {
  setSeason(seasonOn(month, day), nowMillis);
  newYearsNight_ = isNewYearsNight(month, day, secondsOfDay);
  updateBrightness();

  const bool due = NewYearCountdown::isDue(month, day, secondsOfDay);
  if (due == countdownDue_) return;
  countdownDue_ = due;
  if (due) {
    if (!interrupted()) interrupted_ = scene_.animation;
    drawing_ = performing_ = false;
    countingDown_ = true;
    show(AnimationId::NewYearCountdown, nowMillis);
  } else if (countingDown_) {
    countingDown_ = false;
    playlistIndex_ = 0;
    resume(nowMillis);
  }
}

void Show::tick(uint32_t nowMillis) {
  if (countingDown_) return;
  if (performing_) {
    if (nowMillis - performedAt_ < NewYearCountdown::kOnDemandMillis) return;
    performing_ = false;
    resume(nowMillis);
    return;
  }
  if (drawing_) {
    if (nowMillis - drawnAt_ >= kDrawingMillis) finishDrawing(nowMillis);
    return;
  }
  // Unsigned subtraction stays correct when millis() wraps after 49 days.
  if (!autoCycle_ || nowMillis - changedAt_ < (party_ ? kPartyCycleMillis : kCycleMillis)) return;
  playlistIndex_++;
  showFromPlaylist(nowMillis);
}

void Show::show(AnimationId id, uint32_t nowMillis) {
  scene_.animation = id;
  scene_.onDemand = false;
  scene_.party = party_;
  scene_.revision++;
  updateBrightness();
  changedAt_ = nowMillis;
}

/// Go back to what was on before an interruption.
void Show::resume(uint32_t nowMillis) {
  if (wasOff_) scene_.enabled = false;
  wasOff_ = false;
  if (autoCycle_) {
    showFromPlaylist(nowMillis);
  } else {
    show(interrupted_, nowMillis);
  }
}

void Show::showFromPlaylist(uint32_t nowMillis) {
  const auto showNext = [&](const auto& playlist) {
    playlistIndex_ %= static_cast<int>(std::size(playlist));
    show(playlist[playlistIndex_], nowMillis);
  };
  if (party_) return showNext(kPartyPlaylist);
  switch (season_) {
    case Season::Everyday:
      return showNext(kEverydayPlaylist);
    case Season::Christmas:
      return showNext(kChristmasPlaylist);
    case Season::NewYear:
      return showNext(kNewYearPlaylist);
    case Season::AustraliaDay:
      return showNext(kAustraliaPlaylist);
    case Season::Halloween:
      return showNext(kHalloweenPlaylist);
  }
}

}  // namespace chromance
