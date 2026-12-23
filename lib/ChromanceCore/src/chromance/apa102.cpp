#include "chromance/apa102.h"

namespace chromance::apa102 {
namespace {

constexpr uint32_t kFullLight = 65535;

/// Spread the bits of a byte out to every fourth bit of a word, leaving room for the other three chains.
constexpr uint32_t spread(uint32_t byte) {
  byte = (byte | byte << 12) & 0x000F000Fu;
  byte = (byte | byte << 6) & 0x03030303u;
  return (byte | byte << 3) & 0x11111111u;
}

constexpr std::array<uint32_t, 256> makeSpreadTable() {
  std::array<uint32_t, 256> table{};
  for (uint32_t i = 0; i < 256; i++) table[i] = spread(i);
  return table;
}
constexpr std::array<uint32_t, 256> kSpread = makeSpreadTable();
static_assert(kSpread[0xFF] == 0x11111111u && kSpread[0x81] == 0x10000001u);

struct Level {
  uint32_t level;    ///< The LED's 5-bit setting.
  uint32_t ceiling;  ///< Most light a channel can give at this setting.
  uint32_t scale;    ///< Light to colour byte, times 2^24.
};

constexpr Level makeLevel(uint32_t level) {
  return {level, kFullLight * level / 31, static_cast<uint32_t>((uint64_t{255} << 24) * 31 / (kFullLight * uint64_t{level}))};
}

// Roughly halving steps. A finer choice would gain nothing visible and switch settings more often during a fade.
constexpr Level kLevels[] = {makeLevel(1), makeLevel(3), makeLevel(7), makeLevel(15), makeLevel(31)};

}  // namespace

uint32_t encode(const Light& light) {
  const uint32_t brightest = std::max({light.r, light.g, light.b});
  const Level* level = kLevels;
  while (brightest > level->ceiling) level++;

  const auto toByte = [level](uint32_t channel) { return (channel * level->scale + (1u << 23)) >> 24; };
  return (0xE0u | level->level) << 24 | toByte(light.b) << 16 | toByte(light.g) << 8 | toByte(light.r);
}

void encodeFrame(const std::array<Light, kLedCount>& pixels, Buffer& buffer) {
  uint8_t* out = buffer.data() + kStartWords * 4 * kChannelCount;
  for (int i = 0; i < kLongestChannel; i++) {
    std::array<uint32_t, kChannelCount> words{};
    for (int channel = 0; channel < kChannelCount; channel++) {
      if (i < kChannelLengths[channel]) words[channel] = encode(pixels[channelOffset(channel) + i]);
    }
    for (int shift = 24; shift >= 0; shift -= 8) {
      uint32_t bits = 0;
      for (int channel = 0; channel < kChannelCount; channel++) bits |= kSpread[words[channel] >> shift & 0xFF] << channel;
      *out++ = static_cast<uint8_t>(bits >> 24);
      *out++ = static_cast<uint8_t>(bits >> 16);
      *out++ = static_cast<uint8_t>(bits >> 8);
      *out++ = static_cast<uint8_t>(bits);
    }
  }
}

void limitCurrent(std::array<Light, kLedCount>& pixels, uint32_t maxMilliamps) {
  constexpr uint32_t kMilliampsPerChannel = 20;
  uint32_t total = 0;  // at most 560 * 3 * 65535, which fits
  for (const Light& p : pixels) total += static_cast<uint32_t>(p.r) + p.g + p.b;
  const uint32_t milliamps = total / kFullLight * kMilliampsPerChannel;
  if (milliamps <= maxMilliamps) return;

  const uint32_t scale = (maxMilliamps << 16) / milliamps;
  const auto dim = [scale](uint16_t channel) { return static_cast<uint16_t>(channel * scale >> 16); };
  for (Light& p : pixels) p = {dim(p.r), dim(p.g), dim(p.b)};
}

}  // namespace chromance::apa102
