#pragma once

/// The data format of the APA102 LEDs, for four chains sent side by side.
///
/// Each LED takes 32 bits: a 5-bit level that dims the whole LED, then 8 bits each of blue, green and red. Using the level
/// for dim colours leaves the full 8 bits for the colour itself, which gives about 13 bits in all.
///
/// The ESP32 can clock out four data lines together. Every byte in the buffer then holds two moments in time, with one
/// bit per chain in each half. Shorter chains get zeros at the end, which LEDs ignore.

#include <algorithm>
#include <array>
#include <cstdint>

#include "chromance/color.h"
#include "chromance/layout.h"

namespace chromance::apa102 {

constexpr int kLongestChannel = 168;
static_assert(kLongestChannel == std::max({kChannelLengths[0], kChannelLengths[1], kChannelLengths[2], kChannelLengths[3]}));

/// 32 zero bits announce a frame.
constexpr int kStartWords = 1;
/// Every LED delays the data by half a clock, so the last one needs an extra clock per two LEDs. The word before that
/// makes the SK9822, a common APA102 clone, show the frame straight away.
constexpr int kEndWords = 1 + (kLongestChannel / 2 + 31) / 32;
constexpr int kWordsPerChannel = kStartWords + kLongestChannel + kEndWords;

/// Four chains of 32-bit words, interleaved.
using Buffer = std::array<uint8_t, kWordsPerChannel * 4 * kChannelCount>;

/// The 32 bits for one LED, first bit highest.
uint32_t encode(const Light& light);

/// Fill a buffer that was all zeros to begin with, or that was filled by this function before.
void encodeFrame(const std::array<Light, kLedCount>& pixels, Buffer& buffer);

/// Dim the frame if needed to keep the LEDs below a current. Estimated from 20 mA per fully lit channel.
void limitCurrent(std::array<Light, kLedCount>& pixels, uint32_t maxMilliamps);

}  // namespace chromance::apa102
