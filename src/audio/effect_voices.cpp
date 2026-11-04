// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/effect_voices.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace HackerElite {
void EffectVoices::load(std::string name, std::span<const std::uint8_t> wav) {
    if (name.empty() || name.size() > 1024 || name.find('\0') != std::string::npos)
        throw std::invalid_argument("Invalid effect cache key");
    const auto entry = _samples.find(name);
    if (entry == _samples.end() && _samples.size() == maxEffectSamples)
        throw std::runtime_error("Effect cache entry limit reached");
    auto sample = std::make_shared<const WaveSample>(decodeWave(wav));
    const auto previousBytes = entry == _samples.end() ? 0 : entry->second->samples.size() * sizeof(std::int16_t);
    const auto size = sample->samples.size() * sizeof(std::int16_t);
    if (size > maxEffectCacheBytes - (_cacheBytes - previousBytes))
        throw std::runtime_error("Effect cache PCM budget exceeded");
    if (entry == _samples.end()) {
        _samples.emplace(std::move(name), std::move(sample));
    } else {
        for (auto &voice : _voices)
            if (voice.sample == entry->second)
                voice = {};
        entry->second = std::move(sample);
    }
    _cacheBytes = _cacheBytes - previousBytes + size;
}
std::optional<EffectVoice> EffectVoices::play(std::string_view name) {
    const auto sample = _samples.find(name);
    if (sample == _samples.end())
        return std::nullopt;
    for (std::size_t i = 0; i < _voices.size(); ++i) {
        auto &voice = _voices[i];
        if (voice.sample)
            continue;
        if (_generation == std::numeric_limits<std::uint64_t>::max())
            throw std::overflow_error("Effect voice generation exhausted");
        voice = {sample->second, 0, ++_generation};
        return EffectVoice{i, voice.generation};
    }
    return std::nullopt;
}
std::optional<EffectInfo> EffectVoices::info(EffectVoice handle) const {
    if (handle.slot >= _voices.size())
        return std::nullopt;
    const auto &voice = _voices[handle.slot];
    if (!voice.sample || voice.generation != handle.generation)
        return std::nullopt;
    const auto &sample = *voice.sample;
    return EffectInfo{sample.rate, sample.channels, sample.samples.size() / sample.channels};
}
EffectVoices::Voice *EffectVoices::find(EffectVoice handle) { return info(handle) ? &_voices[handle.slot] : nullptr; }
std::size_t EffectVoices::read(EffectVoice handle, std::span<std::int16_t> output, EffectEnd end) {
    auto *voice = find(handle);
    if (output.size() > maxEffectBlockFrames * 2 ||
        (voice &&
         (output.size() % voice->sample->channels || output.size() / voice->sample->channels > maxEffectBlockFrames)))
        throw std::invalid_argument("Effect block must contain bounded whole frames");
    std::fill(output.begin(), output.end(), 0);
    if (!voice || output.empty())
        return 0;
    const auto &sample = *voice->sample;
    const auto count = std::min(output.size(), sample.samples.size() - voice->position);
    std::copy_n(sample.samples.begin() + voice->position, count, output.begin());
    voice->position += count;
    const auto frames = count / sample.channels;
    if (voice->position == sample.samples.size() && end == EffectEnd::release)
        *voice = {};
    return frames;
}
void EffectVoices::stop(EffectVoice handle) {
    if (auto *voice = find(handle))
        *voice = {};
}
void EffectVoices::stopAll() {
    for (auto &voice : _voices)
        voice = {};
}
} // namespace HackerElite
