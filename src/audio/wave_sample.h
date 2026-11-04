// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <span>
#include <vector>

namespace HackerElite {
inline constexpr std::size_t maxWaveBytes = 8 * 1024 * 1024;
struct WaveSample {
    unsigned rate, channels;
    std::vector<std::int16_t> samples;
};
// Owns native-endian s16 PCM at the original rate/channel count. Supports
// bounded RIFF PCM 8/16-bit mono/stereo; SDL performs decoding/conversion.
WaveSample decodeWave(std::span<const std::uint8_t> bytes);
} // namespace HackerElite
