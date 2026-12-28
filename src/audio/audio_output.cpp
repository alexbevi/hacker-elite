// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/audio_output.h"
#include "audio/un05_decoder.h"
#include "debug/log.h"
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_init.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <condition_variable>
#include <exception>
#include <mutex>
#include <stdexcept>
#include <thread>

namespace HackerElite {
namespace {
void check(bool ok, const char *message) {
    if (!ok) {
        HE_DEBUG(1, Debug::Component::Sound, "Audio operation failed stage=%s", message);
        throw std::runtime_error(message);
    }
}
void validateGain(float gain) {
    if (!std::isfinite(gain) || gain < 0 || gain > 1)
        throw std::invalid_argument("Audio gain must be finite and within 0..1");
}
struct AudioSubsystem {
    AudioSubsystem() { check(SDL_InitSubSystem(SDL_INIT_AUDIO), "Audio subsystem initialization failed"); }
    ~AudioSubsystem() { SDL_QuitSubSystem(SDL_INIT_AUDIO); }
    AudioSubsystem(const AudioSubsystem &) = delete;
    AudioSubsystem &operator=(const AudioSubsystem &) = delete;
};
struct Device {
    SDL_AudioDeviceID id;
    explicit Device(AudioOutputOptions options) {
        const SDL_AudioSpec requested{SDL_AUDIO_S16, 2, static_cast<int>(options.rate)};
        id = SDL_OpenAudioDevice(options.device ? options.device : SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &requested);
        check(id != 0, "Audio playback device open failed");
        if (!SDL_PauseAudioDevice(id)) {
            SDL_CloseAudioDevice(id);
            throw std::runtime_error("Audio device pause failed");
        }
    }
    ~Device() { SDL_CloseAudioDevice(id); }
    Device(const Device &) = delete;
    Device &operator=(const Device &) = delete;
};
struct Stream {
    SDL_AudioStream *stream;
    unsigned rate, channels;
    bool end = false;
    std::size_t remaining = 0;
    Stream(unsigned rate, unsigned channels, unsigned outputRate, float gain) : rate(rate), channels(channels) {
        const SDL_AudioSpec input{SDL_AUDIO_S16, static_cast<int>(channels), static_cast<int>(rate)};
        const SDL_AudioSpec output{SDL_AUDIO_S16, 2, static_cast<int>(outputRate)};
        stream = SDL_CreateAudioStream(&input, &output);
        check(stream != nullptr, "Audio stream creation failed");
        if (!SDL_SetAudioStreamGain(stream, gain)) {
            SDL_DestroyAudioStream(stream);
            throw std::runtime_error("Audio stream gain failed");
        }
    }
    ~Stream() { SDL_DestroyAudioStream(stream); }
    Stream(const Stream &) = delete;
    Stream &operator=(const Stream &) = delete;
    std::size_t room() const {
        const int bytes = SDL_GetAudioStreamQueued(stream);
        check(bytes >= 0, "Audio stream queue query failed");
        const auto target = rate / 10;
        const auto frames = static_cast<unsigned>(bytes) / (channels * sizeof(std::int16_t));
        return frames >= target ? 0 : target - frames;
    }
    void put(std::span<const std::int16_t> samples) {
        check(SDL_PutAudioStreamData(stream, samples.data(), static_cast<int>(samples.size_bytes())),
              "Audio stream queue failed");
    }
    void finish() {
        check(SDL_FlushAudioStream(stream), "Audio stream flush failed");
        end = true;
    }
    bool drained() const {
        if (!end)
            return false;
        const int queued = SDL_GetAudioStreamQueued(stream), available = SDL_GetAudioStreamAvailable(stream);
        check(queued >= 0 && available >= 0, "Audio stream drain query failed");
        return queued == 0 && available == 0;
    }
};
} // namespace
struct AudioOutput::State {
    AudioSubsystem subsystem;
    Device device;
    EffectVoices effects;
    Un05Decoder music;
    unsigned rate;
    float effectGain = 1, musicGain = 1, trackGain = 1;
    struct EffectStream {
        EffectVoice handle;
        std::unique_ptr<Stream> output;
        float sampleGain;
    };
    std::array<std::optional<EffectStream>, effectVoiceCount> voices;
    std::unique_ptr<Stream> musicStream;
    MusicRepeat repeat = MusicRepeat::once;
    std::mutex mutex;
    std::condition_variable wake;
    bool running = false, closing = false;
    std::exception_ptr failure;
    std::thread feeder;
    explicit State(AudioOutputOptions options) : device(options), music(options.rate), rate(options.rate) {
        feeder = std::thread([this] { feed(); });
    }
    ~State() {
        {
            std::lock_guard lock(mutex);
            closing = true;
        }
        wake.notify_one();
        feeder.join();
        SDL_PauseAudioDevice(device.id);
        SDL_SetAudioPostmixCallback(device.id, nullptr, nullptr);
        musicStream.reset();
        music.stop();
        for (auto &voice : voices)
            voice.reset();
        effects.stopAll();
    }
    void stopMusic() {
        musicStream.reset();
        music.stop();
    }
    void rethrowFailure() const {
        if (failure) std::rethrow_exception(failure);
    }
    bool hasStreams() const {
        return musicStream || std::ranges::any_of(voices, [](const auto &voice) { return voice.has_value(); });
    }
    void feed() {
        std::unique_lock lock(mutex);
        while (!closing) {
            wake.wait(lock, [this] { return closing || (running && hasStreams()); });
            if (closing) break;
            try {
                pump();
            } catch (...) {
                failure = std::current_exception();
                running = false;
            }
            wake.wait_for(lock, std::chrono::milliseconds(10), [this] { return closing || !running; });
        }
    }
    void bind(Stream &stream) { check(SDL_BindAudioStream(device.id, stream.stream), "Audio stream binding failed"); }
    void fillEffect(EffectVoice handle, Stream &stream) {
        std::array<std::int16_t, 512 * 2> block;
        for (unsigned fill = 0; fill < 32 && !stream.end; ++fill) {
            const auto frames = std::min({std::size_t{512}, stream.room(), stream.remaining});
            if (!frames)
                break;
            const auto count =
                effects.read(handle, std::span(block).first(frames * stream.channels), EffectEnd::retainUntilDrained);
            check(count == frames, "Effect cursor returned an incomplete block");
            stream.put(std::span(block).first(count * stream.channels));
            stream.remaining -= count;
        }
        if (!stream.remaining && !stream.end)
            stream.finish();
    }
    void fillMusic(Stream &stream) {
        std::array<std::int16_t, 512 * 2> block;
        for (unsigned fill = 0; fill < 32 && !stream.end; ++fill) {
            const auto frames = std::min(std::size_t{512}, stream.room());
            if (!frames)
                break;
            if (music.finished()) {
                if (repeat == MusicRepeat::once)
                    break;
                music.rewind();
                check(!music.finished(), "Looping music could not restart");
            }
            const auto count = music.read(std::span(block).first(frames * 2));
            check(count == frames, "Music decoder returned an incomplete block");
            stream.put(std::span(block).first(count * 2));
        }
        if (music.finished() && repeat == MusicRepeat::once && !stream.end)
            stream.finish();
    }
    void pruneEffects() {
        for (auto &voice : voices) {
            if (!voice)
                continue;
            if (!effects.info(voice->handle) || voice->output->drained()) {
                effects.stop(voice->handle);
                voice.reset();
            }
        }
    }
    void pump() {
        if (musicStream) {
            try {
                fillMusic(*musicStream);
                if (musicStream->drained()) stopMusic();
            } catch (...) {
                stopMusic();
                throw;
            }
        }
        pruneEffects();
        for (auto &voice : voices) {
            if (!voice) continue;
            try {
                fillEffect(voice->handle, *voice->output);
            } catch (...) {
                effects.stop(voice->handle);
                voice.reset();
                throw;
            }
        }
    }
};
AudioOutput::AudioOutput(AudioOutputOptions options) {
    if (options.rate < 8000 || options.rate > 65535)
        throw std::invalid_argument("Audio output rate must be 8000..65535 Hz");
    _state = std::make_unique<State>(options);
    HE_DEBUG(1, Debug::Component::Sound, "Playback output ready rate=%u channels=2", options.rate);
}
AudioOutput::~AudioOutput() = default;
void AudioOutput::start() {
    std::unique_lock lock(_state->mutex);
    _state->rethrowFailure();
    check(SDL_ResumeAudioDevice(_state->device.id), "Audio device resume failed");
    const bool changed = !_state->running;
    _state->running = true;
    _state->wake.notify_one();
    lock.unlock();
    if (changed) HE_DEBUG(2, Debug::Component::Sound, "Playback output resumed");
}
void AudioOutput::pause() {
    std::unique_lock lock(_state->mutex);
    check(SDL_PauseAudioDevice(_state->device.id), "Audio device pause failed");
    const bool changed = _state->running;
    _state->running = false;
    _state->wake.notify_one();
    lock.unlock();
    if (changed) HE_DEBUG(2, Debug::Component::Sound, "Playback output paused");
}
void AudioOutput::loadEffect(std::string name, std::span<const std::uint8_t> wav) {
    std::unique_lock lock(_state->mutex);
    _state->effects.load(name, wav);
    _state->pruneEffects();
    lock.unlock();
    HE_DEBUG(2, Debug::Component::Sound, "Effect cached id=%s bytes=%zu", name.c_str(), wav.size());
}
bool AudioOutput::hasEffect(std::string_view name) const {
    std::lock_guard lock(_state->mutex);
    return _state->effects.hasSample(name);
}
std::optional<EffectVoice> AudioOutput::playEffect(std::string_view name, float sampleGain) {
    std::unique_lock lock(_state->mutex);
    validateGain(sampleGain);
    _state->pruneEffects();
    const auto handle = _state->effects.play(name);
    if (!handle) {
        lock.unlock();
        HE_DEBUG(2, Debug::Component::Sound, "Effect not admitted id=%.*s", static_cast<int>(name.size()), name.data());
        return std::nullopt;
    }
    try {
        const auto info = *_state->effects.info(*handle);
        auto stream = std::make_unique<Stream>(info.rate, info.channels, _state->rate, _state->effectGain * sampleGain);
        stream->remaining = info.frames;
        _state->fillEffect(*handle, *stream);
        _state->bind(*stream);
        _state->voices[handle->slot].emplace(State::EffectStream{*handle, std::move(stream), sampleGain});
        _state->wake.notify_one();
    } catch (...) {
        _state->effects.stop(*handle);
        throw;
    }
    lock.unlock();
    HE_DEBUG(3, Debug::Component::Sound, "Effect started id=%.*s slot=%u gain=%.3f",
             static_cast<int>(name.size()), name.data(), static_cast<unsigned>(handle->slot), sampleGain);
    return handle;
}
bool AudioOutput::effectActive(EffectVoice handle) const {
    std::lock_guard lock(_state->mutex);
    return _state->effects.info(handle).has_value();
}
void AudioOutput::stopEffect(EffectVoice handle) {
    std::lock_guard lock(_state->mutex);
    if (_state->effects.info(handle)) {
        _state->voices[handle.slot].reset();
        _state->effects.stop(handle);
    }
}
void AudioOutput::stopEffects() {
    std::lock_guard lock(_state->mutex);
    for (auto &voice : _state->voices)
        voice.reset();
    _state->effects.stopAll();
}
void AudioOutput::playMusic(std::vector<std::uint8_t> uni, MusicRepeat repeat, float trackGain) {
    std::unique_lock lock(_state->mutex);
    _state->stopMusic();
    try {
        validateGain(trackGain);
        _state->music.replace(std::move(uni));
        _state->repeat = repeat;
        auto stream = std::make_unique<Stream>(_state->rate, 2, _state->rate, _state->musicGain * trackGain);
        _state->trackGain = trackGain;
        _state->fillMusic(*stream);
        _state->bind(*stream);
        _state->musicStream = std::move(stream);
        _state->wake.notify_one();
    } catch (...) {
        _state->stopMusic();
        lock.unlock();
        HE_DEBUG(1, Debug::Component::Sound, "Music preparation failed");
        throw;
    }
    lock.unlock();
    HE_DEBUG(2, Debug::Component::Sound, "Music started repeat=%u gain=%.3f", static_cast<unsigned>(repeat), trackGain);
}
bool AudioOutput::musicFinished() const {
    std::lock_guard lock(_state->mutex);
    return !_state->musicStream;
}
void AudioOutput::stopMusic() {
    std::unique_lock lock(_state->mutex);
    const bool changed = static_cast<bool>(_state->musicStream);
    _state->stopMusic();
    lock.unlock();
    if (changed) HE_DEBUG(2, Debug::Component::Sound, "Music stopped");
}
void AudioOutput::update() {
    std::lock_guard lock(_state->mutex);
    _state->rethrowFailure();
    _state->pump();
}
bool AudioOutput::needsService() const {
    std::lock_guard lock(_state->mutex);
    return _state->failure || _state->hasStreams();
}
void AudioOutput::setEffectGain(float gain) {
    std::lock_guard lock(_state->mutex);
    validateGain(gain);
    for (const auto &voice : _state->voices)
        if (voice)
            check(SDL_SetAudioStreamGain(voice->output->stream, gain * voice->sampleGain), "Effect gain update failed");
    _state->effectGain = gain;
}
void AudioOutput::setMusicGain(float gain) {
    std::lock_guard lock(_state->mutex);
    validateGain(gain);
    if (_state->musicStream)
        check(SDL_SetAudioStreamGain(_state->musicStream->stream, gain * _state->trackGain),
              "Music gain update failed");
    _state->musicGain = gain;
}
std::uint32_t AudioOutput::deviceId() const { return _state->device.id; }
} // namespace HackerElite
