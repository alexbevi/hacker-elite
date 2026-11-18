// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"

namespace HackerElite::Test {
inline void addLegalNewsState(SessionState &state) {
    const auto reason = state.missions.at(0).description;
    if (!state.worldSchedule) {
        state.loanInterestNext = state.date + 100;
        state.worldSchedule.emplace();
        state.worldSchedule->insert(WorldEventKind::LoanInterest, *state.loanInterestNext);
    }
    PersonLegalEventData arrest{"Captured person é", reason, "unresolved-host", state.date + 9};
    state.worldSchedule->insertLegal(WorldEventKind::ArrestWarning, state.date + 4, arrest);
    arrest.wrappedDate.reset();
    state.worldSchedule->insertLegal(WorldEventKind::Arrest, state.date + 9, arrest);
    PersonLegalEventData shot{"PLAYER", reason, {}, state.date + 5};
    state.worldSchedule->insertLegal(WorldEventKind::ShotByFedsWarning, state.date + 4, shot);
    shot.wrappedDate.reset();
    state.worldSchedule->insertLegal(WorldEventKind::ShotByFeds, state.date + 5, shot);
    state.worldSchedule->insertLegal(WorldEventKind::Arrest, state.date + 10, {"Unknown person", reason});
    state.news = std::vector<SessionNews>{
        {state.date + 1, 2, "Captured person é", " ", std::string("Saved headline é"),
            SessionNewsText{state.missions.at(0).details}},
        {state.date - 1, INT32_MIN, "", "unresolved-host", SessionNewsText{reason}, SessionNewsText{std::string{}}},
        {1, INT32_MAX, std::string(127, 'x'), "", std::string{}, {}}};
}
} // namespace HackerElite::Test
