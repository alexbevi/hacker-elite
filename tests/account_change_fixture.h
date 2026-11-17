// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "company_world_fixture.h"

namespace HackerElite::Test {
// The caller supplies the financial/NPC domains and shared mission counter.
inline void addAccountChangeObjectives(SessionState &state) {
    if (!state.financial || !state.npcWorld || !state.missionBoard || state.missions.empty() ||
            state.npcWorld->people.empty() || state.npcWorld->people.front().missions.empty())
        throw std::runtime_error("Account-change fixture requires captured world facts");
    const auto convert = [&](SessionMission mission, AccountChangeObjective objective) {
        mission.type = 7;
        mission.target = objective.source.bank;
        mission.data.clear(); mission.displayFile.clear();
        mission.recordChange.reset(); mission.financialQuery.reset(); mission.traceHacker.reset();
        mission.accountChange = std::move(objective);
        mission.links = {mission.target};
        if (auto it = mission.details.arguments.find("target_file"); it != mission.details.arguments.end())
            it->second = std::string{};
        return mission;
    };
    auto &player = state.missions.front();
    player = convert(player, {{companyInternal, 50}, {companyInternal, 3}, INT32_MIN, INT32_MIN, INT32_MAX});
    auto offered = convert(player, {{companyInternal, 0}, {companyInternal, 0}, 0, INT32_MAX, INT32_MAX});
    offered.id = state.missionBoard->nextMissionId++;
    state.missionBoard->offers.push_back({offered, state.date, offered.description, 0, 0});
    auto &npc = state.npcWorld->people.front().missions.front();
    npc = convert(npc, {{companyInternal, INT32_MAX}, {state.account.bank, 0}, INT32_MAX, -1, 0});
}
} // namespace HackerElite::Test
