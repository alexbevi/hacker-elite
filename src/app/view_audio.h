// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_arguments.h"
#include "audio/resource_key.h"
#include "audio/sound_command.h"
#include <optional>

namespace HackerElite::ViewAudio {
inline std::string sample(const ScriptValue &value) {
    const auto &name = ViewArguments::string(value);
    if (!name.ends_with(".wav")) throw std::runtime_error("Expected a WAV sample");
    return Detail::audioResourceKey("sounds/" + name);
}

inline ScriptHostFunction cue(std::string name, std::optional<PlaySound> &slot) {
    using enum ScriptKind;
    return {std::move(name), {String, Integer}, Nil, [&slot](auto args) -> ScriptValue {
        if (slot) throw std::runtime_error("Duplicate view sound");
        slot = PlaySound{sample(args[0]), ViewArguments::number(args[1], 0, 100) / 100.f};
        return {};
    }};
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
