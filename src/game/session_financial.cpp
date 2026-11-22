// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_state.h"
#include "game/access_codes.h"
#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value)
        throw std::runtime_error("Invalid financial world fields or references");
}
const SessionPerson *person(const SessionState &state, PersonId id) {
    if (!state.population)
        return nullptr;
    const auto found = std::ranges::find(state.population->people, id, &SessionPerson::id);
    return found == state.population->people.end() ? nullptr : &*found;
}
} // namespace
const FinancialBank *SessionState::findFinancialBank(std::string_view address) const {
    if (!financial)
        return nullptr;
    const auto found = std::ranges::find(financial->banks, address, &SessionFinancialBank::host);
    return found == financial->banks.end() ? nullptr : &found->accounts;
}
bool SessionState::canAddPlayerBankAccount(std::string_view address) const {
    if (!financial || !financial->playerAccounts || financial->playerAccounts->size() >= 256)
        return false;
    const auto *bank = findFinancialBank(address);
    return bank && bank->previousNumber() && bank->entries().size() < FinancialBank::maxAccounts;
}
std::optional<FinancialAccountSummary>
SessionState::financialAccount(const FinancialAccountReference &reference) const {
    const auto *bank = findFinancialBank(reference.bank);
    const auto *entry = bank ? bank->find(reference.number) : nullptr;
    if (!entry)
        return {};
    if (const auto *owned = std::get_if<OwnedFinancialAccount>(&entry->value)) {
        const auto *owner = person(*this, owned->person);
        if (owner)
            return FinancialAccountSummary{owner->name, owned->balance, owned->loan};
    } else {
        const auto &holder = entry->holder ? *entry->holder : profile.registration.name;
        if (const auto *player = std::get_if<PlayerFinancialAccount>(&entry->value))
            return FinancialAccountSummary{holder, player->balance, player->loan};
        if (reference.bank == account.bank && reference.number == account.number)
            return FinancialAccountSummary{holder, account.balance, account.loan};
    }
    return {};
}
void SessionState::rememberBornAgentBankCodes(PersonId id) {
    const auto *owner = findPerson(id);
    require(owner);
    if (!owner->agent || !financial) return;
    const auto facts = std::ranges::find(financial->people, id, &SessionPersonFinancial::person);
    if (facts == financial->people.end() || facts->accounts.empty()) return;
    require(npcWorld.has_value());
    const auto npc = std::ranges::find(npcWorld->people, id, &SessionNpcPerson::person);
    require(npc != npcWorld->people.end());
    for (const auto &account : facts->accounts) {
        const auto *computer = findComputer(account.bank);
        require(computer);
        const auto number = std::to_string(account.number);
        const auto &records = computer->records.entries();
        const auto record = std::ranges::find_if(records, [&](const auto &row) {
            const auto *key = row.field("Account Number");
            return key && *key == number && row.field("Password");
        });
        require(record != records.end());
        rememberAccessCode(npc->codes, {account.bank, userIdAccessCode(number, *record->field("Password"))});
    }
}
void SessionFinancialWorld::validate(const SessionState &state) const {
    require(banks.size() <= 256 && people.size() <= 256 && (!state.pendingPlayerBank || !playerAccounts));
    std::map<std::string_view, const FinancialBank *, std::less<>> byHost;
    for (const auto &bank : banks) {
        const auto *computer = state.findComputer(bank.host);
        require(computer && computer->security.type == 8 && byHost.emplace(bank.host, &bank.accounts).second);
        bank.accounts.validate();
        require((!state.population || state.population->academicHost != bank.host) &&
                (!state.socialSecurity || state.socialSecurity->host != bank.host) &&
                (!state.criminal || state.criminal->host != bank.host));
        const auto role = state.initializedWorld ? state.initializedWorld->role(bank.host) : std::nullopt;
        require(!role || *role == InitializedComputerRole::PlayerBank);
        std::set<std::string> credentials;
        for (const auto &record : computer->records.entries()) {
            if (!record.field("Password"))
                continue;
            const auto *name = record.field("Name"), *number = record.field("Account Number");
            require(name && number && credentials.emplace(*number).second);
        }
        require(credentials.size() == bank.accounts.entries().size());
        for (const auto &entry : bank.accounts.entries()) {
            require(credentials.contains(std::to_string(entry.number)));
            const bool current = !state.pendingPlayerBank && bank.host == state.account.bank && entry.number == state.account.number;
            if (const auto *owned = std::get_if<OwnedFinancialAccount>(&entry.value)) {
                require(!current && person(state, owned->person));
            } else if (std::holds_alternative<PlayerFinancialAccount>(entry.value)) {
                require(!current && playerAccounts.has_value());
            } else {
                require(current && state.initializedWorld &&
                        state.initializedWorld->roles.contains(InitializedComputerRole::PlayerBank));
            }
        }
        if (!state.pendingPlayerBank && bank.host == state.account.bank) {
            const auto *entry = bank.accounts.find(state.account.number);
            require(entry && std::holds_alternative<CurrentFinancialAccount>(entry->value));
        }
    }
    using Key = std::pair<std::string, std::int32_t>;
    std::set<Key> references;
    std::set<PersonId> ids;
    for (const auto &facts : people) {
        require(
            person(state, facts.person) && ids.emplace(facts.person).second && facts.accounts.size() <= 256 &&
            (facts.accounts.empty() ? !facts.currentAccount
                                    : facts.currentAccount && *facts.currentAccount < facts.accounts.size()));
        for (const auto &reference : facts.accounts) {
            const auto bank = byHost.find(reference.bank);
            const auto *entry = bank == byHost.end() ? nullptr : bank->second->find(reference.number);
            const auto *owned = entry ? std::get_if<OwnedFinancialAccount>(&entry->value) : nullptr;
            require(owned && owned->person == facts.person &&
                    references.emplace(reference.bank, reference.number).second);
        }
    }
    if (playerAccounts) {
        require(!playerAccounts->empty() && playerAccounts->size() <= 256);
        unsigned current = 0;
        for (const auto &reference : *playerAccounts) {
            const auto bank = byHost.find(reference.bank);
            const auto *entry = bank == byHost.end() ? nullptr : bank->second->find(reference.number);
            require(entry && (std::holds_alternative<CurrentFinancialAccount>(entry->value) ||
                             std::holds_alternative<PlayerFinancialAccount>(entry->value)) &&
                    references.emplace(reference.bank, reference.number).second);
            current += std::holds_alternative<CurrentFinancialAccount>(entry->value);
        }
        require(current == 1);
    }
    for (const auto &bank : banks)
        for (const auto &entry : bank.accounts.entries())
            if (std::holds_alternative<OwnedFinancialAccount>(entry.value) ||
                std::holds_alternative<PlayerFinancialAccount>(entry.value))
                require(references.contains({bank.host, entry.number}));
}
} // namespace HackerElite
