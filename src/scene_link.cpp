#include "scene_link.h"

#include <atomic>

namespace scene_link {
namespace {

std::atomic<uint32_t> packedScene{chromance::Scene{}.pack()};
std::atomic<bool> blackout{false};

}  // namespace

void publish(const chromance::Scene& scene) { packedScene.store(scene.pack()); }

chromance::Scene read() {
  chromance::Scene scene = chromance::Scene::unpack(packedScene.load());
  if (blackout.load()) scene.enabled = false;
  return scene;
}

void setBlackout(bool on) { blackout.store(on); }

}  // namespace scene_link
