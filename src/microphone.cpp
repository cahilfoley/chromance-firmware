#include "microphone.h"

#include <Arduino.h>
#include <chromance/listener.h>
#include <driver/adc.h>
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
constexpr bool kAnalogue = config::kMicrophone == config::Microphone::Analogue;
/// The analogue input has noise of its own, so it is read at twice the rate and averaged.
constexpr int kOversampling = kAnalogue ? 2 : 1;
/// Below this an analogue microphone only hears the electronics around it.
constexpr float kAnalogueSilence = -48.0f;

std::atomic<bool> dancing{true};
std::atomic<float> beatsPerMinute{0.0f};
std::atomic<float> loudness{0.0f};
std::atomic<float> samplesPerSecond{0.0f};
QueueHandle_t latest = nullptr;  ///< Holds one Music, the newest.

/// Wait for the next samples, from -1 to 1. Returns how many there are.
int read(std::array<float, kChunk>& samples) {
  size_t bytes = 0;
  if constexpr (kAnalogue) {
    static std::array<uint16_t, kChunk * kOversampling> raw;
    if (i2s_read(kPort, raw.data(), sizeof(raw), &bytes, pdMS_TO_TICKS(100)) != ESP_OK) return 0;
    const int count = static_cast<int>(bytes / sizeof(raw[0])) / kOversampling;
    // The upper four bits say which input it was. Neighbours arrive swapped, which the average doesn't mind.
    for (int i = 0; i < count; i++) {
      const int sum = (raw[2 * i] & 0xFFF) + (raw[2 * i + 1] & 0xFFF);
      samples[i] = static_cast<float>(sum - 4096) * (1.0f / 4096.0f);
    }
    return count;
  } else {
    static std::array<int32_t, kChunk> raw;
    if (i2s_read(kPort, raw.data(), sizeof(raw), &bytes, pdMS_TO_TICKS(100)) != ESP_OK) return 0;
    const int count = static_cast<int>(bytes / sizeof(raw[0]));
    for (int i = 0; i < count; i++) samples[i] = static_cast<float>(raw[i]) * (1.0f / 2147483648.0f);
    return count;
  }
}

void run(void*) {
  static Listener listener = kAnalogue ? Listener(kAnalogueSilence) : Listener();
  static std::array<float, kChunk> samples;
  float offset = 0.0f;
  bool first = true;
  uint32_t counted = 0;
  uint32_t countedSince = micros();
  while (true) {
    const int count = read(samples);
    if (count == 0) {
      delay(10);
      continue;
    }
    if (first) offset = samples[0];
    first = false;
    for (int i = 0; i < count; i++) {
      offset += (samples[i] - offset) * 0.002f;  // microphones don't rest at exactly zero
      samples[i] -= offset;
    }
    listener.hear(samples.data(), count);
    const Music heard = listener.music();
    const Music music = dancing.load() ? heard : Music{};
    xQueueOverwrite(latest, &music);

    beatsPerMinute.store(60.0f * heard.beatsPerSecond);
    loudness.store(heard.loudness);
    counted += static_cast<uint32_t>(count);
    const uint32_t elapsed = micros() - countedSince;
    if (elapsed >= 10000000) {
      samplesPerSecond.store(static_cast<float>(counted) * 1e6f / static_cast<float>(elapsed));
      counted = 0;
      countedSince += elapsed;
    }
  }
}

esp_err_t startDriver() {
  i2s_config_t settings = {};
  settings.sample_rate = Listener::kSampleRate * kOversampling;
  settings.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
  settings.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  settings.dma_buf_count = 4;
  settings.dma_buf_len = kChunk * kOversampling;

  if constexpr (kAnalogue) {
    settings.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX | I2S_MODE_ADC_BUILT_IN);
    settings.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    const int8_t channel = digitalPinToAnalogChannel(config::kMicrophoneAnaloguePin);
    if (channel < 0 || channel >= ADC1_CHANNEL_MAX) return ESP_ERR_INVALID_ARG;
    const auto input = static_cast<adc1_channel_t>(channel);
    esp_err_t result = i2s_driver_install(kPort, &settings, 0, nullptr);
    if (result == ESP_OK) result = adc1_config_width(ADC_WIDTH_BIT_12);
    if (result == ESP_OK) result = adc1_config_channel_atten(input, ADC_ATTEN_DB_12);  // the whole 0 to 3.3 V
    if (result == ESP_OK) result = i2s_set_adc_mode(ADC_UNIT_1, input);
    if (result == ESP_OK) result = i2s_adc_enable(kPort);
    return result;
  } else {
    settings.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX);
    settings.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
    i2s_pin_config_t pins = {};
    pins.mck_io_num = I2S_PIN_NO_CHANGE;
    pins.bck_io_num = config::kMicrophoneClockPin;
    pins.ws_io_num = config::kMicrophoneWordPin;
    pins.data_out_num = I2S_PIN_NO_CHANGE;
    pins.data_in_num = config::kMicrophoneDataPin;
    const esp_err_t result = i2s_driver_install(kPort, &settings, 0, nullptr);
    return result == ESP_OK ? i2s_set_pin(kPort, &pins) : result;
  }
}

}  // namespace

void begin() {
  latest = xQueueCreate(1, sizeof(Music));
  if (latest == nullptr || startDriver() != ESP_OK) {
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
Report report() { return {beatsPerMinute.load(), loudness.load(), samplesPerSecond.load()}; }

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
