// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "scheduled_event_fixture.h"
#include "game/session_state.h"

namespace HackerElite::Test {
inline void addSeizureState(SessionState &state) {
    const auto reason = state.missions.at(0).description;
    state.gateway.proximity = INT32_MIN;
    if (!state.worldSchedule) {
        state.loanInterestNext = state.date + 100;
        state.worldSchedule = WorldSchedule{};
        state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
    }
    const GatewaySeizureEventData data{"Unresolved target é", INT32_MAX, reason};
    state.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizure, state.date + 20, data);
    auto wrapped = data; wrapped.wrappedDate = state.date + 20;
    state.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizureWarning, state.date + 10, wrapped);
    state.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizureWarning, state.date + 20, wrapped);
    state.obituary = SessionObituary{"Captured handle é", state.date - 1, reason, INT32_MIN, INT32_MAX, -1,
        INT32_MIN, 0, 17, INT32_MAX, -123, true, false};
}
} // namespace HackerElite::Test
