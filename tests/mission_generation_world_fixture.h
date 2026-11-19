// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "company_world_fixture.h"
#include "game/session_creation.h"
#include <algorithm>

namespace HackerElite::Test {
inline SessionState missionGenerationWorld(const ContentSet &content, const OnboardingProfile &profile) {
    const Image mask{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)};
    auto state = createSession(content, profile, mask, SessionRandom(12345));
    addCompanyWorld(state);
    auto company = state.companyWorld->companies[0];
    company.name = "Another Company"; company.mailbox = "jobs@Another"; company.publicHost = "10.20.30.42";
    state.companyWorld->companies.push_back(company);
    for (unsigned i = 0; i < 2; ++i) {
        auto computer = state.companyWorld->computers[i];
        computer.address = i ? "10.20.30.43" : "10.20.30.42";
        computer.name = i ? "Another Internal" : "Another Public";
        computer.company = company.name;
        auto host = *state.findHost(i ? companyInternal : companyPublic);
        host.address = computer.address;
        host.name.arguments["company"] = company.name;
        host.owner.arguments["company"] = company.name;
        state.hosts.push_back(std::move(host));
        state.companyWorld->computers.push_back(std::move(computer));
    }
    for (auto &host : state.hosts) if (host.files && state.findComputer(host.address)) host.files = FileBank(0);
    state.generation = 1;
    state.validate(content);
    return state;
}
}
