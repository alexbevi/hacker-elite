// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_arguments.h"
#include "audio/resource_key.h"
#include "audio/sound_command.h"

namespace HackerElite::ViewAudio {
inline std::string sample(const ScriptValue &value) {
    const auto &name = ViewArguments::string(value);
    if (!name.ends_with(".wav")) throw std::runtime_error("Expected a WAV sample");
    return Detail::audioResourceKey("sounds/" + name);
}

inline ScriptHostFunction cache(SoundCommandQueue &sounds) {
    using enum ScriptKind;
    return {"cache", {String}, Nil, [&sounds](auto args) -> ScriptValue {
        sounds.stage(CacheSound{sample(args[0])});
        return {};
    }};
}

inline ScriptHostFunction play(SoundCommandQueue &sounds) {
    using enum ScriptKind;
    return {"play", {String, Integer}, Nil, [&sounds](auto args) -> ScriptValue {
        sounds.stage(PlaySound{sample(args[0]), ViewArguments::number(args[1], 0, 100) / 100.f});
        return {};
    }};
}
} // namespace HackerElite::ViewAudio
