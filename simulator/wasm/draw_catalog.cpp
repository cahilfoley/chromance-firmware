// Takes the place of catalog.cpp in the page for drawing on the wall, which only ever shows Live Draw. Leaving out everything
// else makes that page, which is stored on the wall, a good deal smaller.

#include <chromance/catalog.h>

#include <cstring>

namespace chromance {

AnimationId findAnimation(const char* name, size_t length) {
  const char* only = animationName(AnimationId::LiveDraw);
  return std::strlen(only) == length && std::memcmp(only, name, length) == 0 ? AnimationId::LiveDraw : AnimationId::Count;
}

Animation& Catalog::load(AnimationId) {
  current_ = &make<LiveDraw>();
  return *current_;
}

}  // namespace chromance
