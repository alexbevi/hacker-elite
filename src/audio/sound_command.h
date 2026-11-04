// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <string>
#include <variant>

namespace HackerElite {
inline constexpr std::size_t maxSoundCommandsPerInvocation = 16;
inline constexpr std::size_t maxPendingSoundCommands = 64;
struct CacheSound {
    std::string resource;
};
struct PlaySound {
    std::string resource;
    float gain;
};
using SoundCommand = std::variant<CacheSound, PlaySound>;
} // namespace HackerElite
