// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/player_financial.h"
#include <algorithm>
#include <array>
#include <set>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:world.player-financial";
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid Player financial query or candidate");
}
struct Query {
    const ContentSet &content;
    const SessionState &state;
    ScriptCancellation cancellation;
    bool prepare, running = false;
    std::vector<FinancialAccountReference> accounts, links;
    std::set<std::size_t> written;
    std::string provider;
    Query(const ContentSet &c, const SessionState &s, ScriptCancellation stop, bool preparing)
        : content(c), state(s), cancellation(std::move(stop)), prepare(preparing) {
        active(false);
        state.validate(content);
        const auto selected = content.behavior(target);
        provider = selected.provider;
        const auto &exports = selected.declaration.exports;
        require(selected.requirements.contains("player-financial-v1") && !selected.declaration.stateSchema &&
            exports.size() == 2 && exports.contains("prepare") && exports.contains("balance") &&
            exports.at("prepare").arguments == std::vector{ScriptKind::Boolean} &&
            exports.at("prepare").result == ScriptKind::Nil && exports.at("balance").arguments.empty() &&
            exports.at("balance").result == ScriptKind::Integer);
        if (state.financial) for (const auto &bank : state.financial->banks)
            for (const auto &account : bank.accounts.entries())
                if (std::holds_alternative<CurrentFinancialAccount>(account.value) ||
                    std::holds_alternative<PlayerFinancialAccount>(account.value))
                    accounts.push_back({bank.host,account.number});
        require(accounts.size() <= 256);
    }
    void active(bool invoking = true) const {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled,"Player financial query cancelled");
        require(!invoking || running);
    }
    std::size_t index(const ScriptValue &value, std::size_t size) const {
        active();
        const auto i = std::get<std::int64_t>(value);
        require(i >= 0 && std::uint64_t(i) < size);
        return std::size_t(i);
    }
    const std::vector<FinancialAccountReference> &capturedLinks() const {
        active(); require(state.financial && state.financial->playerAccounts);
        return *state.financial->playerAccounts;
    }
    const FinancialAccountReference &account(std::span<const ScriptValue> a) const {
        return accounts[index(a[0],accounts.size())];
    }
    std::int64_t balance(const FinancialAccountReference &reference) const {
        active(); const auto value = state.financialAccount(reference);
        require(value.has_value()); return value->balance;
    }
    ScriptValue invoke(std::string_view entry, std::span<const ScriptValue> args) {
        std::vector<ScriptHostFunction> hosts{
            {"financial_known",{},ScriptKind::Boolean,[&](std::span<const ScriptValue>) -> ScriptValue {
                active(); return state.financial.has_value();
            }},
            {"links_known",{},ScriptKind::Boolean,[&](std::span<const ScriptValue>) -> ScriptValue {
                active(); return state.financial && state.financial->playerAccounts.has_value();
            }},
            {"account_count",{},ScriptKind::Integer,[&](std::span<const ScriptValue>) -> ScriptValue {
                active(); return std::int64_t(accounts.size());
            }},
            {"account_bank",{ScriptKind::Integer},ScriptKind::String,[&](std::span<const ScriptValue> a) -> ScriptValue {
                return account(a).bank;
            }},
            {"account_number",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a) -> ScriptValue {
                return std::int64_t(account(a).number);
            }},
            {"account_balance",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a) -> ScriptValue {
                return balance(account(a));
            }},
            {"linked_count",{},ScriptKind::Integer,[&](std::span<const ScriptValue>) -> ScriptValue {
                return std::int64_t(capturedLinks().size());
            }},
            {"linked_balance",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &links = capturedLinks(); return balance(links[index(a[0],links.size())]);
            }},
            {"linked_account",{ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &links = capturedLinks(); const auto &reference = links[index(a[0],links.size())];
                const auto found = std::ranges::find(accounts,reference);
                require(found != accounts.end()); return std::int64_t(found-accounts.begin());
            }},
            {"link",{ScriptKind::Integer},ScriptKind::Nil,[&](std::span<const ScriptValue> a) -> ScriptValue {
                active(); require(prepare && state.financial.has_value());
                const auto i = index(a[0],accounts.size());
                require(written.emplace(i).second && links.size() < 256);
                links.push_back(accounts[i]); return {};
            }}
        };
        try {
            auto instance = content.activate(target,std::move(hosts),cancellation);
            running = true;
            auto result = instance->invoke(entry,args,cancellation);
            active(); running = false;
            return result;
        } catch (const ScriptError &error) {
            throw ScriptError(error.reason,"Player financial policy failed: "+provider);
        } catch (...) { throw std::runtime_error("Player financial policy failed: "+provider); }
    }
};
}
SessionState preparePlayerFinancial(const ContentSet &content, const SessionState &state,
                                   bool newSession, ScriptCancellation cancellation) {
    Query query(content,state,std::move(cancellation),true);
    const std::array<ScriptValue,1> args{newSession};
    (void)query.invoke("prepare",args);
    auto after = state;
    if (!query.links.empty()) after.financial->playerAccounts = std::move(query.links);
    after.validate(content);
    query.active(false);
    return after;
}
std::int32_t playerBalance(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation) {
    Query query(content,state,std::move(cancellation),false);
    require(state.financial && state.financial->playerAccounts);
    const auto value = std::get<std::int64_t>(query.invoke("balance",{}));
    require(value >= INT32_MIN && value <= INT32_MAX);
    query.active(false);
    return std::int32_t(value);
}
SessionState preparePlayerAccountSelection(const ContentSet &content, const SessionState &state,
                                          const FinancialAccountReference &account) {
    state.validate(content);
    require(state.financial && state.financial->playerAccounts &&
            std::ranges::find(*state.financial->playerAccounts,account) != state.financial->playerAccounts->end());
    auto after = state;
    const FinancialAccountReference previous{state.account.bank,state.account.number};
    if (previous == account) return after;
    const auto *bank = state.findFinancialBank(account.bank);
    const auto *entry = bank ? bank->find(account.number) : nullptr;
    const auto *selected = entry ? std::get_if<PlayerFinancialAccount>(&entry->value) : nullptr;
    require(selected);
    for (auto &owner : after.financial->banks) {
        if (owner.host != previous.bank && owner.host != account.bank) continue;
        auto entries = owner.accounts.entries();
        for (auto &value : entries) {
            if (owner.host == previous.bank && value.number == previous.number)
                value.value = PlayerFinancialAccount{state.account.balance,state.account.loan,state.account.logs};
            else if (owner.host == account.bank && value.number == account.number)
                value.value = CurrentFinancialAccount{};
        }
        owner.accounts = FinancialBank::restore(std::move(entries),owner.accounts.previousNumber());
    }
    after.account = {account.bank,account.number,selected->balance,selected->loan,selected->logs};
    after.validate(content);
    return after;
}
} // namespace HackerElite
