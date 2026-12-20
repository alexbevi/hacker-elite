// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/game_session.h"
#include <algorithm>

namespace HackerElite {
inline std::optional<std::size_t> mapTraceBoundary(const GameSession &session) {
    const auto *state = session.state();
    if (!state || !state->connected || state->route.size() < 2 ||
        std::ranges::find(state->gateway.upgrades, "HUD_MapShowTrace") == state->gateway.upgrades.end())
        return {};
    const auto cursor = session.displayedTraceCursor();
    if (!cursor || *cursor < 0 || std::size_t(*cursor) >= state->route.size())
        return {};
    return state->route.size() - 1 - std::size_t(*cursor);
}
} // namespace HackerElite
