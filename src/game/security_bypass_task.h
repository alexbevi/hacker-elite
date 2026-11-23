// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace HackerElite {
enum class SecurityBypassPhase { Idle, Active, Paused };
struct SecurityBypassState {
    std::int32_t kind;
    SecurityBypassPhase phase = SecurityBypassPhase::Idle;
    bool effective = false;
};
}
