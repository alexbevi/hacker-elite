// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/audio_output.h"
#include "audio/sound_command.h"
#include "resources/resources.h"
#include <map>

namespace HackerElite {
enum class SoundStatus { Ready, Playing, Unavailable, NoVoice };
struct SoundResult {
    SoundStatus status;
    std::optional<EffectVoice> voice;
    bool firstUnavailable = false;
};
// Control-thread executor for accepted commands. Resources/output outlive it.
// Reuses shared samples without replacement; unavailable keys are attempted once.
class EffectPlayback {
public:
    EffectPlayback(const Resources &resources, AudioOutput &output) : _resources(resources), _output(output) {}
    EffectPlayback(const EffectPlayback &) = delete;
    EffectPlayback &operator=(const EffectPlayback &) = delete;
    SoundResult execute(const SoundCommand &command);

private:
    SoundResult prepare(const std::string &resource);
    const Resources &_resources;
    AudioOutput &_output;
    std::map<std::string, bool, std::less<>> _prepared;
};
} // namespace HackerElite
