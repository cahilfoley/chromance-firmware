#include "chromance/show.h"

#include <iterator>

namespace chromance {

Show::Show(uint8_t brightness, uint32_t nowMillis) {
  scene_.brightness = brightness;
  showFromPlaylist(nowMillis);
}

void Show::choose(AnimationId id, uint32_t nowMillis) {
  autoCycle_ = false;
  show(id, nowMillis);
}

void Show::chooseNext(uint32_t nowMillis) {
  const int next = (static_cast<int>(scene_.animation) + 1) % kAnimationCount;
  const auto id = static_cast<AnimationId>(next);
  show(id == AnimationId::LayoutTest ? AnimationId::RandomPulses : id, nowMillis);
}

void Show::setFestive(bool festive, uint32_t nowMillis) {
  if (festive == festive_) return;
  festive_ = festive;
  playlistIndex_ = 0;
  if (autoCycle_) showFromPlaylist(nowMillis);
}

void Show::tick(uint32_t nowMillis) {
  // Unsigned subtraction stays correct when millis() wraps after 49 days.
  if (!autoCycle_ || nowMillis - changedAt_ < kCycleMillis) return;
  playlistIndex_++;
  showFromPlaylist(nowMillis);
}

void Show::show(AnimationId id, uint32_t nowMillis) {
  scene_.animation = id;
  scene_.revision++;
  changedAt_ = nowMillis;
}

void Show::showFromPlaylist(uint32_t nowMillis) {
  const int length = static_cast<int>(festive_ ? std::size(kFestivePlaylist) : std::size(kEverydayPlaylist));
  playlistIndex_ %= length;
  show(festive_ ? kFestivePlaylist[playlistIndex_] : kEverydayPlaylist[playlistIndex_], nowMillis);
}

}  // namespace chromance
