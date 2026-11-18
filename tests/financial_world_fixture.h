// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "company_world_fixture.h"

namespace HackerElite::Test {
inline void addFinancialWorld(SessionState &state) {
    addCompanyWorld(state);
    state.population = SessionPopulation{
        10,
        {{7, "Saved owner é", companyPublic, companyInternal, companyPublic, 33, 1, 2, true, {}},
         {9, "Other owner", companyInternal, companyPublic, companyPublic, 44, 3, 4, true, {}}},
        {}};
    state.population->people[0].ratings.credit = -4;
    state.population->people[1].ratings.credit = 20;
    auto &ordinary = state.companyWorld->computers[1];
    ordinary.security.type = 8;
    ordinary.loginDifficulty = 100;
    ordinary.records = {};
    for (auto number : {50, 3, 6}) {
        const auto key = std::to_string(number);
        ordinary.records.insertSorted({{"Name", key},
                                       {"Password", "private-bank-password-" + key},
                                       {"Security", "3"},
                                       {"Account Number", key}},
                                      "Name");
    }
    AccessLog log{state.date - 3600,
                     companyInternal,
                     "Raw actor é",
                     6,
                     0,
                     {std::string("77.8.9.12 700"), std::string("500"), std::nullopt}};
    AccessLogBank logs;
    logs.append(log);
    auto pairs = logs.entries();
    pairs[0].visible->data[1] = "";
    pairs.push_back({{}, log});
    pairs.push_back({{}, {}});
    FinancialBank accounts(999);
    accounts.insert({50, OwnedFinancialAccount{7, -200, 3000, AccessLogBank::restore(pairs)}});
    accounts.insert({3, OwnedFinancialAccount{9, INT32_MAX, -7, {}}});
    accounts.insert({6, OwnedFinancialAccount{7, INT32_MIN, 0, {}}});
    const auto key = std::to_string(state.account.number);
    SessionComputer current{
        state.account.bank, "Current customer bank", "Fixture Company", {8, 5, 9, {}}, 100, true, true, {}};
    current.records.append({{"Name", key},
                            {"Password", state.profile.registration.password},
                            {"Security", "3"},
                            {"Account Number", key}});
    state.companyWorld->computers.push_back(std::move(current));
    for (auto &host : state.hosts)
        if (host.address == state.account.bank)
            host.targetable = false;
    state.initializedWorld =
        SessionInitializedWorld{{{InitializedComputerRole::PlayerBank, state.account.bank}}};
    state.financial = SessionFinancialWorld{
        {{companyInternal, std::move(accounts)},
         {state.account.bank,
          FinancialBank::restore({{std::int32_t(state.account.number), CurrentFinancialAccount{}}}, {})}},
        {{7, 1, {{companyInternal, 6}, {companyInternal, 50}}}, {9, 0, {{companyInternal, 3}}}}};
}
} // namespace HackerElite::Test
