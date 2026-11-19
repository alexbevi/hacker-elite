// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "financial_world_fixture.h"
#include "access_log_fixture.h"
#include <algorithm>

namespace HackerElite::Test {
inline void addPlayerFinancialAccounts(SessionState &state) {
    const auto append = [&](std::string_view host, std::int32_t number, PlayerFinancialAccount value) {
        auto &bank = *std::ranges::find(state.financial->banks,host,&SessionFinancialBank::host);
        const auto cursor = bank.accounts.previousNumber();
        auto candidate = FinancialBank::restore(bank.accounts.entries(),0);
        candidate.insert({number,std::move(value)});
        bank.accounts = FinancialBank::restore(candidate.entries(),cursor);
        const auto computer = std::ranges::find(state.companyWorld->computers,host,&SessionComputer::address);
        const auto key = std::to_string(number);
        computer->records.insertSorted({{"Name",key},{"Password","player-account-private-marker"},
            {"Security","3"},{"Account Number",key}},"Name");
    };
    append(state.account.bank,-17,{INT32_MIN,INT32_MAX,SessionAccountLogBank::fromRaw(accessLogBank(state.date))});
    append(companyInternal,INT32_MAX,{INT32_MAX,-7,SessionAccountLogBank::fromRaw(accessLogBank(state.date))});
    append(companyInternal,-17,{0,INT32_MIN,{}});
    state.financial->playerAccounts = std::vector<FinancialAccountReference>{
        {state.account.bank,-17},{companyInternal,INT32_MAX},
        {state.account.bank,std::int32_t(state.account.number)},{companyInternal,-17}};
}
} // namespace HackerElite::Test
