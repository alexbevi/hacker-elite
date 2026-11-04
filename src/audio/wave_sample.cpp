// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/wave_sample.h"
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_iostream.h>
#include <cstring>
#include <memory>
#include <stdexcept>

namespace HackerElite {
namespace {
struct FreeAudio {
    void operator()(Uint8 *data) const { SDL_free(data); }
};
using AudioBytes = std::unique_ptr<Uint8, FreeAudio>;
struct Layout {
    unsigned rate = 0, channels = 0, bits = 0;
    std::size_t dataBytes = 0;
};
// SDL deliberately tolerates some truncated WAVs. Check container bounds and
// the supported PCM geometry before its loader allocates a decoded buffer.
Layout preflight(std::span<const std::uint8_t> bytes) {
    const auto fail = [] { throw std::invalid_argument("Expected bounded, complete RIFF PCM WAV"); };
    if (bytes.size() < 12 || bytes.size() > maxWaveBytes || std::memcmp(bytes.data(), "RIFF", 4) ||
        std::memcmp(bytes.data() + 8, "WAVE", 4))
        fail();
    const auto u16 = [&](std::size_t p) { return unsigned(bytes[p]) | (unsigned(bytes[p + 1]) << 8); };
    const auto u32 = [&](std::size_t p) { return u16(p) | (std::uint32_t(u16(p + 2)) << 16); };
    if (u32(4) != bytes.size() - 8)
        fail();
    Layout result;
    bool format = false, data = false;
    unsigned chunks = 0;
    std::size_t offset = 12;
    while (offset < bytes.size()) {
        if (++chunks > 1024 || bytes.size() - offset < 8)
            fail();
        const auto size = u32(offset + 4);
        const auto id = bytes.subspan(offset, 4);
        offset += 8;
        if (size > bytes.size() - offset)
            fail();
        if (!std::memcmp(id.data(), "fmt ", 4)) {
            if (format || size < 16 || u16(offset) != 1)
                fail();
            format = true;
            result.channels = u16(offset + 2);
            result.rate = u32(offset + 4);
            result.bits = u16(offset + 14);
            if ((result.channels != 1 && result.channels != 2) || result.rate < 8000 || result.rate > 96000 ||
                (result.bits != 8 && result.bits != 16))
                fail();
            const auto block = result.channels * (result.bits / 8);
            if (u16(offset + 12) != block || u32(offset + 8) != result.rate * block)
                fail();
        } else if (!std::memcmp(id.data(), "data", 4)) {
            if (data || !size)
                fail();
            data = true;
            result.dataBytes = size;
        }
        offset += size;
        if (size & 1) {
            if (offset == bytes.size())
                fail();
            ++offset;
        }
    }
    if (!format || !data || result.dataBytes % (result.channels * (result.bits / 8)))
        fail();
    return result;
}
} // namespace
WaveSample decodeWave(std::span<const std::uint8_t> bytes) {
    const auto layout = preflight(bytes);
    auto *input = SDL_IOFromConstMem(bytes.data(), bytes.size());
    if (!input)
        throw std::runtime_error("Cannot create WAV input stream");
    SDL_AudioSpec source{};
    Uint8 *decoded = nullptr;
    Uint32 length = 0;
    const bool loaded = SDL_LoadWAV_IO(input, true, &source, &decoded, &length);
    AudioBytes owned(decoded);
    if (!loaded || length != layout.dataBytes || source.freq != static_cast<int>(layout.rate) ||
        source.channels != static_cast<int>(layout.channels) ||
        source.format != (layout.bits == 8 ? SDL_AUDIO_U8 : SDL_AUDIO_S16LE))
        throw std::runtime_error("WAV decode failed or changed PCM geometry");
    const SDL_AudioSpec destination{SDL_AUDIO_S16, source.channels, source.freq};
    Uint8 *converted = nullptr;
    int convertedLength = 0;
    const bool ok = SDL_ConvertAudioSamples(&source, owned.get(), static_cast<int>(length), &destination, &converted,
                                            &convertedLength);
    AudioBytes pcm(converted);
    const auto count = layout.dataBytes / (layout.bits / 8);
    if (!ok || convertedLength < 0 || static_cast<std::size_t>(convertedLength) != count * sizeof(std::int16_t))
        throw std::runtime_error("WAV conversion failed or changed frame count");
    WaveSample result{layout.rate, layout.channels, std::vector<std::int16_t>(count)};
    std::memcpy(result.samples.data(), pcm.get(), static_cast<std::size_t>(convertedLength));
    return result;
}
} // namespace HackerElite
