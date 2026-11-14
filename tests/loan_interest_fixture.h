// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <algorithm>
#include <stdexcept>

namespace HackerElite::Test {
inline void setInterestDeadline(SessionState &state, std::uint32_t date) {
    if (!state.worldSchedule) throw std::runtime_error("Interest fixture requires a known queue");
    auto &queue = *state.worldSchedule;
    const auto found = std::ranges::find(queue.events, WorldEventKind::LoanInterest, &WorldEvent::kind);
    if (found == queue.events.end()) throw std::runtime_error("Interest fixture has no interest event");
    queue.events.erase(found);
    queue.insert(WorldEventKind::LoanInterest, date);
    state.loanInterestNext = date;
}
} // namespace HackerElite::Test
