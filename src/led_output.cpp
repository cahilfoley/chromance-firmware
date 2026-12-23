#include "led_output.h"

#include <chromance/apa102.h>
#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <esp_rom_gpio.h>
#include <soc/spi_periph.h>

#include "config.h"

// The ESP32's SPI hardware can send on four data lines at once, meant for flash chips. Here each line feeds one LED chain,
// and the clock is copied to all four clock pins. The hardware reads the frame from memory by itself (DMA), so the next
// frame can be drawn in the meantime.

namespace led_output {
namespace {

constexpr spi_host_device_t kHost = SPI2_HOST;
/// Long APA102 chains get unreliable at higher speeds.
constexpr int kClockHz = 6000000;
constexpr int kDataPins[chromance::kChannelCount] = {13, 14, 26, 33};
constexpr int kClockPins[chromance::kChannelCount] = {12, 27, 25, 32};

/// One buffer is filled while the other is being sent.
DMA_ATTR chromance::apa102::Buffer buffers[2];
spi_transaction_t transactions[2];
int next = 0;
bool sending = false;
spi_device_handle_t device;

void waitUntilSent() {
  if (!sending) return;
  spi_transaction_t* finished;
  ESP_ERROR_CHECK(spi_device_get_trans_result(device, &finished, portMAX_DELAY));
  sending = false;
}

}  // namespace

void begin() {
  spi_bus_config_t bus = {};
  bus.data0_io_num = kDataPins[0];
  bus.data1_io_num = kDataPins[1];
  bus.data2_io_num = kDataPins[2];
  bus.data3_io_num = kDataPins[3];
  bus.sclk_io_num = kClockPins[0];
  bus.max_transfer_sz = sizeof(buffers[0]);
  bus.flags = SPICOMMON_BUSFLAG_MASTER | SPICOMMON_BUSFLAG_QUAD;
  ESP_ERROR_CHECK(spi_bus_initialize(kHost, &bus, SPI_DMA_CH_AUTO));

  spi_device_interface_config_t leds = {};
  leds.mode = 0;
  leds.clock_speed_hz = kClockHz;
  leds.spics_io_num = -1;
  leds.flags = SPI_DEVICE_HALFDUPLEX;
  leds.queue_size = 1;
  ESP_ERROR_CHECK(spi_bus_add_device(kHost, &leds, &device));

  for (int channel = 1; channel < chromance::kChannelCount; channel++) {
    const auto pin = static_cast<gpio_num_t>(kClockPins[channel]);
    ESP_ERROR_CHECK(gpio_reset_pin(pin));
    ESP_ERROR_CHECK(gpio_set_direction(pin, GPIO_MODE_OUTPUT));
    esp_rom_gpio_connect_out_signal(pin, spi_periph_signal[kHost].spiclk_out, false, false);
  }

  for (int i = 0; i < 2; i++) {
    transactions[i].flags = SPI_TRANS_MODE_QIO;
    transactions[i].length = sizeof(buffers[i]) * 8;
    transactions[i].tx_buffer = buffers[i].data();
  }
  show({});
}

void show(const std::array<chromance::Light, chromance::kLedCount>& pixels) {
  if (config::kMaxMilliamps > 0) {
    static std::array<chromance::Light, chromance::kLedCount> limited;
    limited = pixels;
    chromance::apa102::limitCurrent(limited, config::kMaxMilliamps);
    chromance::apa102::encodeFrame(limited, buffers[next]);
  } else {
    chromance::apa102::encodeFrame(pixels, buffers[next]);
  }

  waitUntilSent();
  ESP_ERROR_CHECK(spi_device_queue_trans(device, &transactions[next], portMAX_DELAY));
  sending = true;
  next = 1 - next;
}

}  // namespace led_output
