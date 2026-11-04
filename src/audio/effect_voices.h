// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/wave_sample.h"
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace HackerElite {
inline constexpr std::size_t effectVoiceCount = 15;
inline constexpr std::size_t maxEffectSamples = 256;
inline constexpr std::size_t maxEffectCacheBytes = 64 * 1024 * 1024;
inline constexpr std::size_t maxEffectBlockFrames = 16384;
struct EffectVoice {
    std::size_t slot;
    std::uint64_t generation;
    bool operator==(const EffectVoice &) const = default;
};
enum class EffectEnd { release, retainUntilDrained };
struct EffectInfo {
    unsigned rate, channels;
    std::size_t frames;
};
// Confine all cache and voice calls to one thread. No device or mixer is owned.
class EffectVoices {
public:
    EffectVoices() = default;
    EffectVoices(const EffectVoices &) = delete;
    EffectVoices &operator=(const EffectVoices &) = delete;
    // Decode/prepare before publication. Failure preserves cache and voices;
    // success stops only voices using this key's previous sample.
    void load(std::string name, std::span<const std::uint8_t> wav);
    bool hasSample(std::string_view name) const { return _samples.contains(name); }
    // One-shot playback, first free slot. Missing/full returns no handle.
    std::optional<EffectVoice> play(std::string_view name);
    // Handles belong to this owner. A stopped/replaced/reused handle stays stale.
    std::optional<EffectInfo> info(EffectVoice handle) const;
    // Original rate/channel count, unity gain. Clears valid output and returns
    // frames. Default end releases the voice; device playback retains it until
    // its SDL queue drains, then calls stop. Stale reads clear and return zero.
    std::size_t read(EffectVoice handle, std::span<std::int16_t> output, EffectEnd end = EffectEnd::release);
    void stop(EffectVoice handle);
    void stopAll();

private:
    struct Voice {
        std::shared_ptr<const WaveSample> sample;
        std::size_t position = 0;
        std::uint64_t generation = 0;
    };
    Voice *find(EffectVoice handle);
    std::map<std::string, std::shared_ptr<const WaveSample>, std::less<>> _samples;
    std::array<Voice, effectVoiceCount> _voices;
    std::size_t _cacheBytes = 0;
    std::uint64_t _generation = 0;
};
} // namespace HackerElite
