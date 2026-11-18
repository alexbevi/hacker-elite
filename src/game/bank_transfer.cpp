// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_transfer.h"
#include "scripts/program.h"
#include <algorithm>
#include <array>
#include <bit>
#include <map>
#include <utility>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid bank transfer contract or candidate");
}
const OwnedFinancialAccount *owned(const SessionState &state, const FinancialAccountReference &reference) {
    const auto *bank = state.findFinancialBank(reference.bank);
    const auto *entry = bank ? bank->find(reference.number) : nullptr;
    return entry ? std::get_if<OwnedFinancialAccount>(&entry->value) : nullptr;
}
std::int32_t wrap(std::uint32_t value) { return std::bit_cast<std::int32_t>(value); }
BankTransferResult prepareBankTransfer(const ContentSet &content, const SessionState &state,
                                      const BankTransferLookupRequest &request, std::optional<PersonId> npc,
                                      ScriptCancellation cancellation) {
    const auto selected = content.behavior(bankTransferTarget);
    try {
        const auto stopped = [&] {
            if (cancellation && cancellation->load()) throw std::runtime_error("Bank transfer cancelled");
        };
        stopped();
        state.validate(content);
        std::string_view actor = state.profile.registration.name;
        if (npc) {
            require(state.population.has_value());
            const auto person = std::ranges::find(state.population->people, *npc, &SessionPerson::id);
            require(*npc != 0 && person != state.population->people.end());
            actor = person->name;
        } else {
            const auto playerAccount = [&](const std::optional<FinancialAccountReference> &reference) {
                if (!reference) return false;
                if (reference->bank == state.account.bank && reference->number >= 0 &&
                    std::uint32_t(reference->number) == state.account.number) return true;
                const auto *bank = state.findFinancialBank(reference->bank);
                const auto *entry = bank ? bank->find(reference->number) : nullptr;
                return entry && std::holds_alternative<PlayerFinancialAccount>(entry->value);
            };
            // Even a refused native theft attempt can schedule a legal event.
            if (playerAccount(request.source) || playerAccount(request.destination))
                return {BankTransferOutcome::Unsupported, {}};
        }
        const auto &exports = selected.declaration.exports;
        const auto operation = exports.find("evaluate");
        const std::vector signature{ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean, ScriptKind::Boolean,
                                    ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean};
        require(selected.requirements.contains("bank-transfer-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && operation != exports.end() && operation->second.arguments == signature &&
                operation->second.result == ScriptKind::String);
        const auto source = request.source ? state.financialAccount(*request.source) : std::nullopt;
        const auto destination = request.destination ? state.financialAccount(*request.destination) : std::nullopt;
        const auto *sourceOwned = request.source ? owned(state, *request.source) : nullptr;
        const auto *destinationOwned = request.destination ? owned(state, *request.destination) : nullptr;
        auto instance = content.activate(bankTransferTarget, {}, cancellation);
        const std::array<ScriptValue, 8> arguments{
            std::int64_t(request.amount), state.financial.has_value(), source.has_value(), destination.has_value(),
            std::int64_t(source ? source->balance : 0), std::int64_t(destination ? destination->balance : 0),
            sourceOwned != nullptr, destinationOwned != nullptr};
        const auto result = std::get<std::string>(instance->invoke("evaluate", arguments, cancellation));
        stopped();
        if (result == "refused") return {BankTransferOutcome::Refused, {}};
        if (result == "unsupported") return {BankTransferOutcome::Unsupported, {}};
        require(result == "transferred" && request.source && request.destination && source && destination && sourceOwned && destinationOwned);
        const auto &sourceReference = *request.source, &destinationReference = *request.destination;

        auto candidate = state;
        // These pointers borrow the candidate's bank vector, which is not resized.
        struct Bank {
            SessionFinancialBank *target;
            std::vector<FinancialAccount> accounts;
        };
        std::map<std::string, Bank, std::less<>> banks;
        for (const auto &reference : {sourceReference, destinationReference}) {
            if (banks.contains(reference.bank)) continue;
            const auto target = std::ranges::find(candidate.financial->banks, reference.bank, &SessionFinancialBank::host);
            require(target != candidate.financial->banks.end());
            banks.emplace(reference.bank, Bank{&*target, target->accounts.entries()});
        }
        const auto account = [&](const FinancialAccountReference &reference) -> OwnedFinancialAccount & {
            auto &entries = banks.at(reference.bank).accounts;
            const auto found = std::ranges::find(entries, reference.number, &FinancialAccount::number);
            require(found != entries.end());
            return std::get<OwnedFinancialAccount>(found->value);
        };
        auto &from = account(sourceReference), &to = account(destinationReference);
        from.balance = wrap(std::uint32_t(from.balance) - std::uint32_t(request.amount));
        to.balance = wrap(std::uint32_t(to.balance) + std::uint32_t(request.amount));
        const auto log = [&](std::int32_t type, const FinancialAccountReference &counterpart, std::string_view owner) {
            return AccessLog{state.date, sourceReference.bank, std::string(actor), type, 0,
                             {counterpart.bank + " " + std::to_string(counterpart.number),
                              std::to_string(request.amount), std::string(owner)}};
        };
        from.logs.append(log(6, destinationReference, destination->owner));
        to.logs.append(log(7, sourceReference, source->owner));
        for (auto &[address, bank] : banks)
            bank.target->accounts = FinancialBank::restore(std::move(bank.accounts), bank.target->accounts.previousNumber());
        candidate.validate(content);
        stopped();
        return {BankTransferOutcome::Transferred, std::move(candidate)};
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Bank transfer failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Bank transfer failed: " + selected.provider);
    }
}
} // namespace
BankTransferResult prepareNpcBankTransfer(const ContentSet &content, const SessionState &state,
                                         const NpcBankTransfer &request, ScriptCancellation cancellation) {
    return prepareBankTransfer(content, state, {request.source, request.destination, request.amount},
                               request.actor, std::move(cancellation));
}
BankTransferResult preparePlayerBankTransfer(const ContentSet &content, const SessionState &state,
                                            const BankTransferRequest &request, ScriptCancellation cancellation) {
    return prepareBankTransfer(content, state, {request.source, request.destination, request.amount}, {}, std::move(cancellation));
}
BankTransferResult preparePlayerBankTransferLookup(const ContentSet &content, const SessionState &state,
                                                  const BankTransferLookupRequest &request, ScriptCancellation cancellation) {
    return prepareBankTransfer(content, state, request, {}, std::move(cancellation));
}
} // namespace HackerElite
