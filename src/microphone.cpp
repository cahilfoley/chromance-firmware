#include "microphone.h"

#include <Arduino.h>
#include <chromance/listener.h>
#include <driver/i2s.h>

#include <array>
#include <atomic>

#include "config.h"

namespace microphone {
namespace {

using chromance::Listener;
using chromance::Music;

constexpr i2s_port_t kPort = I2S_NUM_0;
constexpr int kChunk = Listener::kSampleRate / 100;  // samples, a hundredth of a second

std::atomic<bool> dancing{true};
QueueHandle_t latest = nullptr;  ///< Holds one Music, the newest.

void run(void*) {
  static Listener listener;
  static std::array<int32_t, kChunk> raw;
  static std::array<float, kChunk> samples;
  float offset = 0.0f;
  while (true) {
    size_t bytes = 0;
    if (i2s_read(kPort, raw.data(), sizeof(raw), &bytes, pdMS_TO_TICKS(100)) != ESP_OK || bytes == 0) {
      delay(10);
      continue;
    }
    const int count = static_cast<int>(bytes / sizeof(raw[0]));
    for (int i = 0; i < count; i++) {
      const float sample = static_cast<float>(raw[i]) * (1.0f / 2147483648.0f);
      offset += (sample - offset) * 0.002f;  // these microphones don't rest at zero
      samples[i] = sample - offset;
    }
    listener.hear(samples.data(), count);
    const Music music = dancing.load() ? listener.music() : Music{};
    xQueueOverwrite(latest, &music);
  }
}

}  // namespace

void begin() {
  i2s_config_t settings = {};
  settings.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX);
  settings.sample_rate = Listener::kSampleRate;
  settings.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  settings.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
  settings.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  settings.dma_buf_count = 4;
  settings.dma_buf_len = kChunk;

  i2s_pin_config_t pins = {};
  pins.mck_io_num = I2S_PIN_NO_CHANGE;
  pins.bck_io_num = config::kMicrophoneClockPin;
  pins.ws_io_num = config::kMicrophoneWordPin;
  pins.data_out_num = I2S_PIN_NO_CHANGE;
  pins.data_in_num = config::kMicrophoneDataPin;

  latest = xQueueCreate(1, sizeof(Music));
  if (latest == nullptr || i2s_driver_install(kPort, &settings, 0, nullptr) != ESP_OK || i2s_set_pin(kPort, &pins) != ESP_OK) {
    Serial.println("[Microphone] Could not start");
    return;
  }

  constexpr uint32_t kStackBytes = 4096;
  constexpr UBaseType_t kPriority = 2;  // it has to keep up, and never needs long
  constexpr BaseType_t kCore = 0;
  xTaskCreatePinnedToCore(run, "microphone", kStackBytes, nullptr, kPriority, nullptr, kCore);
}

void setEnabled(bool on) { dancing.store(on); }
bool enabled() { return dancing.load(); }

void receive(chromance::Renderer& renderer) {
  constexpr uint32_t kTooOldMillis = 500;
  static uint32_t heardAt = 0;
  static bool silent = true;
  Music music;
  if (latest != nullptr && xQueueReceive(latest, &music, 0) == pdTRUE) {
    renderer.setMusic(music);
    heardAt = millis();
    silent = false;
  } else if (!silent && millis() - heardAt > kTooOldMillis) {
    renderer.setMusic(Music{});  // the microphone has stopped working
    silent = true;
  }
}

}  // namespace microphone
