// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "scheduled_event_fixture.h"
#include "game/session_state.h"

namespace HackerElite::Test {
inline void addLegalNewsState(SessionState &state) {
    const auto reason = state.missions.at(0).description;
    if (!state.worldSchedule) {
        state.loanInterestNext = state.date + 100;
        state.worldSchedule.emplace();
        state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
    }
    PersonLegalEventData arrest{"Captured person é", reason, "unresolved-host", state.date + 9};
    state.worldSchedule->insertLegal(arrestWarningEventName, state.date + 4, arrest);
    arrest.wrappedDate.reset();
    state.worldSchedule->insertLegal(arrestEventName, state.date + 9, arrest);
    PersonLegalEventData shot{"PLAYER", reason, {}, state.date + 5};
    state.worldSchedule->insertLegal(shootingWarningEventName, state.date + 4, shot);
    shot.wrappedDate.reset();
    state.worldSchedule->insertLegal(shootingEventName, state.date + 5, shot);
    state.worldSchedule->insertLegal(arrestEventName, state.date + 10, {"Unknown person", reason});
    state.news = std::vector<SessionNews>{
        {state.date + 1, 2, "Captured person é", " ", std::string("Saved headline é"),
            SessionNewsText{state.missions.at(0).details}},
        {state.date - 1, INT32_MIN, "", "unresolved-host", SessionNewsText{reason}, SessionNewsText{std::string{}}},
        {1, INT32_MAX, std::string(127, 'x'), "", std::string{}, {}}};
}
} // namespace HackerElite::Test
