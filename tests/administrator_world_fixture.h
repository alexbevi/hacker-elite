// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "financial_world_fixture.h"
#include "actor_world_fixture.h"
#include "game/game_date.h"

namespace HackerElite::Test {
inline std::string administratorNamePool(const char *prefix, int count) {
    std::string result;
    for (int i = 0; i < count; ++i) result += std::string(prefix) + std::to_string(i) + "\n";
    return result;
}
inline void addAdministratorWorld(SessionState &state) {
    addFinancialWorld(state); addActorWorld(state);
    state.actorWorld->mailboxes[0].status.reset();
    state.npcWorld = SessionNpcWorld{17, {{7, 0, {}, {}, {}}, {9, 0, {}, {}, {}}}};
    for (const auto &name : {"Zed", "Ada"}) {
        auto p = state.population->people.front(); p.id = state.population->nextPersonId++; p.name = name;
        state.population->people.push_back(p); state.npcWorld->people.push_back({p.id, 0, {}, {}, {}});
        state.actorWorld->order.push_back(PersonActor{p.id});
    }
    for (const auto &name : {"KCompany", "ACompany", "ZCompany", "Government", "Uplink", "Player", "ExistingCorp"})
        state.companyWorld->companies.push_back({name, "", "", 0, 0, 0, 0, false});
    state.companyWorld->companies[1].administrator = "";
    state.companyWorld->companies.back().administrator = "Unresolved captured name";
    for (const auto &address : {"academic", "social", "criminal"}) {
        auto c = state.companyWorld->computers.front(); c.address = address; c.name = address; c.records = {};
        state.companyWorld->computers.push_back(std::move(c));
        auto h = *state.findHost(companyPublic); h.address = address; state.hosts.push_back(std::move(h));
    }
    state.population->academicHost = "academic"; state.socialSecurity = SessionSocialSecurity{"social"};
    state.criminal = SessionCriminalDatabase{"criminal"};
    state.personNames = SessionPersonNames{"Ada\nRobin", administratorNamePool("Surname", 160), administratorNamePool("Alias", 80)};
    state.date = GameDate::fromFields({2010, 4, 1, 0, 0, 0})->seconds(); state.generation = 1; state.randomSeed = 12345;
    for (auto &h : state.hosts) h.location = {12, 13};
}
}
