// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "scheduled_event_fixture.h"
#include "game/session_state.h"
#include <algorithm>

namespace HackerElite::Test {
// Requires nonempty population and a player mission. No selected rule runs here.
inline void addNpcWorld(SessionState &state) {
    state.npcWorld = SessionNpcWorld{INT32_MIN, {}};
    for (const auto &person : state.population->people)
        state.npcWorld->people.push_back({person.id, INT32_MAX, {}, {}, {}});
    auto &agent = state.npcWorld->people.front();
    agent.status = 0;
    agent.links = {state.hosts[1].address, state.hosts[0].address};
    agent.codes = {{state.hosts[1].address, "NAME:'npc', CODE:'saved-private-code'"}};
    if (!state.missionBoard) state.missionBoard.emplace();
    auto &next = state.missionBoard->nextMissionId;
    for (const auto &mission : state.missions) next = std::max(next, std::uint64_t(mission.id) + 1);
    for (const auto &offer : state.missionBoard->offers) next = std::max(next, std::uint64_t(offer.mission.id) + 1);
    auto first = state.missions.front(), second = first;
    first.id = next++;
    second.id = next++;
    second.type = 6;
    second.target = state.companyWorld->computers.front().address;
    second.data.clear(); second.displayFile.clear();
    second.links = {second.target};
    second.traceHacker = "PLAYER";
    second.codes = agent.codes;
    second.npcPriority = true;
    agent.missions = {std::move(first), std::move(second)};
    if (!state.worldSchedule) {
        state.worldSchedule.emplace();
        state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
    }
    state.worldSchedule->insertPack(state.date + 10, Test::basePackEvent("npc-dispatch"));
    const auto &name = state.population->people.front().name;
    state.worldSchedule->insertPack(state.date + 20, Test::basePackEvent("npc-attempt", name));
    state.worldSchedule->insertPack(state.date + 20, Test::basePackEvent("npc-attempt", name));
}
} // namespace HackerElite::Test
