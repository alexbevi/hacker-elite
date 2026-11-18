// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "company_world_fixture.h"

namespace HackerElite::Test {
inline void addFineObjectives(SessionState &state) {
    if (!state.financial || !state.npcWorld || !state.missionBoard || state.missions.empty() ||
        state.npcWorld->people.empty() || state.npcWorld->people.front().missions.empty())
        throw std::runtime_error("Fine fixture requires captured mission owners");
    const auto convert = [&](SessionMission mission, FineObjective fine) {
        mission.type = 20; mission.target = fine.destination.bank;
        mission.data.clear(); mission.displayFile.clear();
        mission.recordChange.reset(); mission.financialQuery.reset(); mission.traceHacker.reset();
        mission.traceReceiver.reset(); mission.accountChange.reset();
        mission.fine = std::move(fine);
        return mission;
    };
    const auto offence = state.missions.front().description;
    auto &player = state.missions.front();
    player = convert(player, {{companyInternal, INT32_MIN}, "Captured old payer é", INT32_MIN, 1, offence});
    auto offered = convert(player, {{companyInternal, 0}, "Unknown historical payer", 0, UINT32_MAX, offence});
    offered.id = state.missionBoard->nextMissionId++;
    state.missionBoard->offers.push_back({offered, state.date, offered.description, 0, 0});
    auto &npc = state.npcWorld->people.front().missions.front();
    npc = convert(npc, {{state.account.bank, INT32_MAX}, "Saved NPC payer", INT32_MAX, state.date - 1, offence});
}
} // namespace HackerElite::Test
