// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "company_world_fixture.h"

namespace HackerElite::Test {
inline void addCriminalDatabase(SessionState &state, std::string title, std::int32_t proxy, std::int32_t monitor) {
    addCompanyWorld(state);
    auto &computer = state.companyWorld->computers.at(1);
    computer.name = std::move(title);
    computer.security = {0, 10, 9, {{1, proxy, true}, {4, monitor, true}}};
    computer.loginDifficulty = 180;
    computer.cypherDifficulty = 180;
    computer.records = accountRecords({{"admin", "admin-code", 1}, {"readwrite", "rw", 2}, {"readonly", "ro", 4}});
    computer.records.append({{"Name", "Agent"}, {"Convictions", "None"}});
    state.criminal = SessionCriminalDatabase{companyInternal};
    state.links.push_back(companyInternal);
}
} // namespace HackerElite::Test
