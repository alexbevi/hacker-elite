// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/effect_voices.h"
#include <memory>

namespace HackerElite {
enum class MusicRepeat { once, forever };
struct AudioOutputOptions {
    unsigned rate = 22050;
    // Zero selects SDL's default playback device; nonzero is an SDL device ID.
    std::uint32_t device = 0;
};
// One control-thread owner with a serialized PCM refill worker. SDL mixes and
// resamples; neither the worker nor SDL accesses game/VM state. Starts paused.
// update() surfaces worker failures and services completion synchronously too.
// Source queues target 100 ms and each fill is bounded.
class AudioOutput {
public:
    explicit AudioOutput(AudioOutputOptions options = {});
    ~AudioOutput();
    AudioOutput(const AudioOutput &) = delete;
    AudioOutput &operator=(const AudioOutput &) = delete;
    void start();
    void pause();
    void update();
    bool needsService() const;
    void loadEffect(std::string name, std::span<const std::uint8_t> wav);
    bool hasEffect(std::string_view name) const;
    // Finite 0..1 sample gain multiplies the independent effects master gain.
    std::optional<EffectVoice> playEffect(std::string_view name, float sampleGain = 1);
    bool effectActive(EffectVoice handle) const;
    void stopEffect(EffectVoice handle);
    void stopEffects();
    // Stops previous music first, including on replacement failure. Repeat is an
    // explicit caller request; it never advances/selects a playlist.
    // Finite 0..1 track gain multiplies the independent music master gain.
    void playMusic(std::vector<std::uint8_t> uni, MusicRepeat repeat = MusicRepeat::once, float trackGain = 1);
    bool musicFinished() const;
    void stopMusic();
    // Validated 0..1 mechanism inputs. Gain zero mutes without pausing cursors.
    void setEffectGain(float gain);
    void setMusicGain(float gain);
    // Borrowed SDL logical ID for platform notifications/postmix observation.
    // Never close it externally. Observer state must outlive this owner and
    // must not access game/VM/control-thread state from its audio callback.
    std::uint32_t deviceId() const;

private:
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
