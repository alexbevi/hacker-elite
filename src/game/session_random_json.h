// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "game/session_random.h"
#include <nlohmann/json.hpp>

namespace HackerElite {

inline nlohmann::json sessionRandomStateJson(const SessionRandomState &state) {
    if (const auto *native = std::get_if<SessionRandomState::Linux>(&state.value()))
        return {{"algorithm", "linux-glibc"}, {"oldest", native->oldest}, {"words", native->words}};
    return std::get<std::uint32_t>(state.value());
}

} // namespace HackerElite
