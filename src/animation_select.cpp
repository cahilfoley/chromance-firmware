#include "animation_select.h"

#include <utils/HADictionary.h>
#include <utils/HASerializer.h>

AnimationSelect::AnimationSelect(const char* uniqueId)
    : HABaseDeviceType(AHATOFSTR(HAComponentSelect), uniqueId), options_(chromance::kAnimationCount, false) {
  for (const char* name : chromance::kAnimationNames) options_.add(name);
}

void AnimationSelect::setState(chromance::AnimationId id) {
  const int index = static_cast<int>(id);
  if (index == reported_) return;
  if (publishOnDataTopic(AHATOFSTR(HAStateTopic), chromance::animationName(id), true)) reported_ = index;
}

void AnimationSelect::buildSerializer() {
  if (_serializer) return;
  constexpr uint8_t kMaxEntries = 8;
  _serializer = new HASerializer(this, kMaxEntries);
  _serializer->set(AHATOFSTR(HANameProperty), _name);
  _serializer->set(AHATOFSTR(HAObjectIdProperty), _objectId);
  _serializer->set(HASerializer::WithUniqueId);
  _serializer->set(AHATOFSTR(HAOptionsProperty), &options_, HASerializer::ArrayPropertyType);
  _serializer->set(HASerializer::WithDevice);
  _serializer->set(HASerializer::WithAvailability);
  _serializer->topic(AHATOFSTR(HAStateTopic));
  _serializer->topic(AHATOFSTR(HACommandTopic));
}

void AnimationSelect::onMqttConnected() {
  publishConfig();
  publishAvailability();
  subscribeTopic(uniqueId(), AHATOFSTR(HACommandTopic));
  reported_ = -1;  // the next setState() reports afresh
}

void AnimationSelect::onMqttMessage(const char* topic, const uint8_t* payload, const uint16_t length) {
  if (!callback_ || !HASerializer::compareDataTopics(topic, uniqueId(), AHATOFSTR(HACommandTopic))) return;
  const chromance::AnimationId id = chromance::findAnimation(reinterpret_cast<const char*>(payload), length);
  if (id != chromance::AnimationId::Count) callback_(id);
}
