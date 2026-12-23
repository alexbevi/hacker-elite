// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "company_world_fixture.h"

namespace HackerElite::Test {
inline void addStockMarket(SessionState &state, const std::string &address) {
    auto host = *state.findHost(companyPublic);
    host.address = address;
    state.hosts.push_back(std::move(host));
    state.companyWorld->computers.push_back({address, "Fixture Stock Market", "Fixture Company",
        {0, 20, 9, {}}, 120, true, true, accountRecords({{"guest", "guest", 10},
                                                        {"operator", "fixture-market-code", 1}})});
    state.initializedWorld->roles.emplace(InitializedComputerRole::StockMarket, address);
    state.links.push_back(address);
}
} // namespace HackerElite::Test
