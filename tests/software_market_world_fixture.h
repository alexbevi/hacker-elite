// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "financial_world_fixture.h"

namespace HackerElite::Test {
inline void addUplinkInternalServices(SessionState &state) {
    SessionComputer market{"128.185.0.8", "Fixture market", "Fixture Company", {0,5,9,{}}, 300, true, true, {}};
    market.records.append({{"Name", state.profile.registration.name}, {"Password", state.profile.registration.password},
        {"Security", "5"}});
    state.companyWorld->computers.push_back(std::move(market));
    for (auto &host : state.hosts) if (host.address == "128.185.0.8") host.targetable = false;
    state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkInternal, "128.185.0.8");
}
inline void addFinancialMarketWorld(SessionState &state) {
    addFinancialWorld(state);
    addUplinkInternalServices(state);
}
}
