// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace HackerElite {
enum class SecurityBypassKind : std::int32_t { Proxy = 1, Firewall = 2, Monitor = 4 };
enum class SecurityBypassPhase { Idle, Active, Paused };
enum class BypassConnectionEvent { Disconnected, Replaced, Caught };
struct SecurityBypassState {
    std::int32_t kind;
    SecurityBypassPhase phase = SecurityBypassPhase::Idle;
    bool effective = false;
};
}
