// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/audio_output.h"
#include "audio/un05_decoder.h"
#include "resources/detail.h"
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_timer.h>
#include <atomic>
#include <cmath>
#include <iostream>
#include <limits>
#include <mutex>
#include <stdexcept>

using namespace HackerElite;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected audio operation rejection");
}
struct Tap {
    std::atomic<unsigned> calls = 0;
    std::mutex mutex;
    float left = 0, right = 0;
    bool varying = false, above = false, below = false;
    unsigned matched = 0;
    unsigned silentBuffers = 0, signalBuffers = 0;
    void expect(float l, float r, bool variation = false) {
        std::lock_guard lock(mutex);
        left = l;
        right = r;
        varying = variation;
        above = below = false;
        matched = 0;
        silentBuffers = signalBuffers = 0;
    }
    bool ready() {
        std::lock_guard lock(mutex);
        return varying ? above && below : matched >= 256;
    }
    static void SDLCALL observe(void *userdata, const SDL_AudioSpec *spec, float *samples, int length) {
        auto &tap = *static_cast<Tap *>(userdata);
        std::lock_guard lock(tap.mutex);
        ++tap.calls;
        if (spec->channels != 2)
            return;
        const auto count = length / sizeof(float);
        bool signal = false;
        for (std::size_t i = 0; i + 1 < count; i += 2) {
            signal |= std::abs(samples[i]) > 0.0001f || std::abs(samples[i + 1]) > 0.0001f;
            if (std::abs(samples[i] - tap.left) < 0.0001f && std::abs(samples[i + 1] - tap.right) < 0.0001f)
                ++tap.matched;
            tap.above |= samples[i] > tap.left + 0.0001f;
            tap.below |= samples[i] < tap.left - 0.0001f;
        }
        if (signal) ++tap.signalBuffers;
        else ++tap.silentBuffers;
    }
    void attach(AudioOutput &output) {
        require(SDL_SetAudioPostmixCallback(output.deviceId(), observe, this), "Postmix observation failed");
    }
};
template <class F> void wait(AudioOutput &output, F ready, const char *why) {
    const auto start = SDL_GetTicks();
    do {
        output.update();
        if (ready())
            return;
        SDL_Delay(2);
    } while (SDL_GetTicks() - start < 5000);
    throw std::runtime_error(why);
}
void expectSignal(AudioOutput &output, Tap &tap, float left, float right, bool variation = false) {
    tap.expect(left, right, variation);
    wait(output, [&] { return tap.ready(); }, "Expected SDL postmix signal was absent");
}
EffectVoice play(AudioOutput &output, std::string_view name) {
    const auto voice = output.playEffect(name);
    require(voice.has_value(), "Expected an available device effect voice");
    return *voice;
}
void run(const std::vector<std::uint8_t> &wav, const std::vector<std::uint8_t> &shortWav,
         const std::vector<std::uint8_t> &stereo, const std::vector<std::uint8_t> &uni) {
    require(!SDL_WasInit(SDL_INIT_AUDIO), "Unexpected initial audio owner");
    rejects([] { AudioOutput invalid({.rate = 0}); });
    rejects([] { AudioOutput invalid({.device = 0x7ffffffe}); });
    require(!SDL_WasInit(SDL_INIT_AUDIO), "Failed device open leaked a subsystem reference");
    require(SDL_InitSubSystem(SDL_INIT_AUDIO), "External audio reference failed");
    struct ExternalDevice {
        ExternalDevice() = default;
        ExternalDevice(const ExternalDevice &) = delete;
        ExternalDevice &operator=(const ExternalDevice &) = delete;
        SDL_AudioDeviceID id = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
        ~ExternalDevice() {
            if (id)
                SDL_CloseAudioDevice(id);
        }
    } external;
    require(external.id != 0, "External logical device open failed");
    Tap tap;
    {
        AudioOutput output;
        tap.attach(output);
        require(SDL_AudioDevicePaused(output.deviceId()), "Audio output did not start paused");
        output.loadEffect("short", shortWav);
        std::vector<EffectVoice> full;
        for (unsigned i = 0; i < effectVoiceCount; ++i)
            full.push_back(play(output, "short"));
        for (unsigned i = 0; i < 40; ++i)
            output.update();
        require(!output.playEffect("short"), "Decoded EOF released a still-queued voice");
        output.start();
        wait(output, [&] { return !output.effectActive(full.back()); }, "Queued one-shot effects did not drain");
        SDL_Delay(50);
        const auto restarted = play(output, "short");
        const auto started = SDL_GetTicks();
        while (output.effectActive(restarted) && SDL_GetTicks() - started < 5000)
            SDL_Delay(2);
        require(!output.effectActive(restarted), "Idle worker did not drain a new effect without UI updates");
        auto reused = play(output, "short");
        output.stopEffect(full[0]);
        require(output.effectActive(reused), "Stale stop cancelled queued replacement");
        output.stopEffects();
        output.pause();
        output.loadEffect("tone", wav);
        output.loadEffect("other", wav);
        output.setEffectGain(0.25f);
        for (float invalid :
             {-1.0f, 1.01f, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()}) {
            rejects([&] { output.setEffectGain(invalid); });
            rejects([&] { output.setMusicGain(invalid); });
            output.playMusic(uni, MusicRepeat::forever, 0.5f);
            rejects([&] { output.playMusic(uni, MusicRepeat::forever, invalid); });
            require(output.musicFinished(), "Invalid track gain retained prior replacement music");
        }
        auto first = play(output, "tone"), second = play(output, "tone");
        output.start();
        expectSignal(output, tap, 0.25f, 0.25f);
        rejects([] { AudioOutput duplicate; });
        expectSignal(output, tap, 0.25f, 0.25f);
        output.setEffectGain(0);
        expectSignal(output, tap, 0, 0);
        require(output.effectActive(first) && output.effectActive(second), "Mute stopped active effects");
        output.setEffectGain(0.5f);
        expectSignal(output, tap, 0.5f, 0.5f);
        output.stopEffect(second);
        expectSignal(output, tap, 0.25f, 0.25f);
        output.pause();
        auto other = play(output, "other");
        rejects([&] { output.loadEffect("tone", std::span(wav).first(12)); });
        require(output.effectActive(first) && output.effectActive(other), "Failed replacement stopped playback");
        output.loadEffect("tone", shortWav);
        require(!output.effectActive(first) && output.effectActive(other), "Sample replacement cancelled wrong queue");
        output.setEffectGain(0.25f);
        output.setMusicGain(0);
        output.playMusic(std::vector(uni));
        output.start();
        expectSignal(output, tap, 0.125f, 0.125f);
        output.setMusicGain(0.5f);
        expectSignal(output, tap, 0.125f, 0.125f, true);
        output.stopEffects();
        require(!output.musicFinished(), "Stopping effects stopped music");
        expectSignal(output, tap, 0, 0, true);
        output.stopMusic();
        expectSignal(output, tap, 0, 0);
        auto active = play(output, "other");
        output.playMusic(std::vector(uni));
        rejects([&] { output.playMusic({'U', 'N', '0', '5'}); });
        require(output.musicFinished() && output.effectActive(active),
                "Failed music replacement retained old music or stopped effects");
        expectSignal(output, tap, 0.125f, 0.125f);
        output.stopEffects();
        output.loadEffect("stereo", stereo);
        output.setEffectGain(1);
        play(output, "stereo");
        expectSignal(output, tap, 0.25f, -0.25f);
        output.stopEffects();
        output.setMusicGain(0.5f);
        SDL_Delay(50);
        output.playMusic(uni, MusicRepeat::forever);
        // Let existing device/source buffers drain before measuring a UI stall.
        SDL_Delay(300);
        tap.expect(0, 0, true);
        SDL_Delay(500);
        {
            std::lock_guard lock(tap.mutex);
            require(tap.signalBuffers >= 3 && tap.silentBuffers == 0,
                    "Music underruns while the UI thread is stalled");
        }
        expectSignal(output, tap, 0, 0, true);
        output.stopMusic();
        output.setEffectGain(0);
        output.setMusicGain(0);
        auto final = play(output, "short");
        output.playMusic(std::vector(uni));
        wait(
            output, [&] { return output.musicFinished() && !output.effectActive(final); },
            "Muted effect/music did not finish draining");
        require(tap.calls > 0, "SDL audio thread produced no postmix callbacks");
    }
    auto ended = tap.calls.load();
    SDL_Delay(60);
    require(tap.calls == ended, "Postmix observer survived output destruction");
    require(SDL_WasInit(SDL_INIT_AUDIO), "Output destroyed an external SDL audio reference");
    SDL_AudioSpec retained{};
    require(SDL_GetAudioDeviceFormat(external.id, &retained, nullptr), "Output closed an unowned logical device");
    SDL_CloseAudioDevice(external.id);
    external.id = 0;
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    require(!SDL_WasInit(SDL_INIT_AUDIO), "Audio reference was leaked");
    for (unsigned pass = 0; pass < 3; ++pass) {
        Tap owned;
        {
            AudioOutput output;
            owned.attach(output);
            output.setEffectGain(0);
            output.setMusicGain(0);
            output.loadEffect("tone", wav);
            play(output, "tone");
            output.playMusic(std::vector(uni));
            output.start();
            wait(output, [&] { return owned.calls > 0; }, "Recreated device did not run");
        }
        const auto closed = owned.calls.load();
        SDL_Delay(30);
        require(owned.calls == closed && !SDL_WasInit(SDL_INIT_AUDIO),
                "Repeated shutdown retained a callback or subsystem");
    }
    std::cout << "SDL postmix overlap/resampling/gain, shared output, queued lifetime, replacement/failure and "
                 "teardown passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc != 5)
            return 2;
        run(Detail::readFile(std::filesystem::path(argv[1]), maxWaveBytes),
            Detail::readFile(std::filesystem::path(argv[2]), maxWaveBytes),
            Detail::readFile(std::filesystem::path(argv[3]), maxWaveBytes),
            Detail::readFile(std::filesystem::path(argv[4]), maxUn05Bytes));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
