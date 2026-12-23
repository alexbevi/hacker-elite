// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "record_bank_fixture.h"
#include <stdexcept>
#include <utility>

namespace HackerElite::Test {
inline constexpr auto companyPublic = "10.20.30.40", companyInternal = "10.20.30.41";
inline SessionCompanyWorld companyFacts() {
    return {{{"Fixture Company", "internal@Fixture Company.net", companyPublic, 2, 3, -2, 4, false}}, {
        {companyPublic, "Fixture Public", "Fixture Company", {1, -1, 0, {}}, 0, true, true, {}},
        {companyInternal, "Fixture Internal", "Fixture Company", {2, 15, 3, {{4, 1, true, false}}},
            45, true, true, accountRecords({{"admin", "ordinary-private-key", 1}, {"reader", "read-code", 10},
                            {"limited", "limited-code", 11}, {"semi.name", "semi.code", 7}})}}};
}
inline void addCompanyWorld(SessionState &state) {
    state.companyWorld = companyFacts();
    for (const auto &computer : state.companyWorld->computers) {
        const std::string prefix = "hacker-elite:world.";
        const auto recipe = [&](std::string key) {
            return SessionText{std::string("hacker-elite:world.companies"), prefix + key,
                               {{"company", computer.company}}};
        };
        SessionHost host{computer.address, recipe(computer.address == companyPublic ? "computer.public" : "computer.internal"),
            recipe("company.name"), {12, 13}, 1, true, {}, {}, true};
        if (computer.address == companyInternal) {
            host.files.emplace(20);
            if (!host.files->insert({"Fixture data", 1, 2, 0, 0, 1.0f, 0}))
                throw std::runtime_error("Cannot populate company fixture");
        }
        state.hosts.push_back(std::move(host));
    }
}
inline void addMainframe(SessionState &state) {
    auto mainframe = state.companyWorld->computers[1];
    auto mainframeHost = *state.findHost(mainframe.address);
    mainframe.address = mainframeHost.address = "10.20.30.42";
    mainframe.name = "Fixture Mainframe";
    mainframe.security.type = 4;
    mainframe.highSecurity = std::vector<SessionSecurityChallenge>{
        {SecurityChallengeKind::Password, 10}, {SecurityChallengeKind::Voice, 10}};
    mainframe.externallyOpen = false;
    mainframe.logs.emplace();
    state.companyWorld->computers.push_back(std::move(mainframe));
    state.hosts.push_back(std::move(mainframeHost));
}

inline void prepareHighRankRecordOfferTargets(SessionState &state) {
    if (state.uplinkRating != 10) return;
    addMainframe(state);
    // The fixture tests record-offer exclusion at this rank. Leave framing and removal without a person target.
    state.population->people.clear();
}
inline void useCompanyMission(SessionState &state) {
    const auto &company = state.companyWorld->companies.at(0);
    auto &mission = state.missions.at(0);
    mission.payment = 101;
    mission.contact = company.mailbox;
    mission.employer = {"hacker-elite:world.companies", "hacker-elite:world.company.name",
                         {{"company", company.name}}};
    mission.target = companyInternal;
    mission.data = mission.displayFile = "Fixture data";
    mission.details.arguments["target_file"] = mission.displayFile;
    mission.details.arguments["contact"] = mission.contact;
    mission.links = {companyInternal};
    state.links.push_back(companyInternal);
}
} // namespace HackerElite::Test
