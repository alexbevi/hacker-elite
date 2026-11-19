// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_transfer.h"
#include "game/bank_robbery_admission.h"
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
BankTransferSubmission submission(const BankTransferRequest &request) {
    return {{request.source.bank,std::to_string(request.source.number)},
        {request.destination.bank,std::to_string(request.destination.number)},request.amount};
}
std::optional<FinancialAccountReference> resolve(const SessionState &state, const BankTransferAccountKey &key) {
    const auto *bank = state.findFinancialBank(key.bank);
    const auto *entry = bank ? bank->findExact(key.account) : nullptr;
    return entry ? std::optional(FinancialAccountReference{key.bank,entry->number}) : std::nullopt;
}
std::int32_t wrap(std::uint32_t value) { return std::bit_cast<std::int32_t>(value); }
BankTransferResult prepareSettlement(const ContentSet &content, const SessionState &state,
                                    const BankTransferSubmission &request, std::optional<PersonId> npc,
                                    ScriptCancellation cancellation) {
    const auto selected = content.behavior(bankTransferTarget);
    try {
        const auto stopped = [&] {
            if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled,"Bank transfer cancelled");
        };
        stopped(); state.validate(content); request.validate();
        for (const auto *key : {&request.source,&request.destination})
            require(key->bank.size()+1+key->account.size() <= 127);
        std::string_view actor = state.profile.registration.name;
        if (npc) {
            require(state.population.has_value());
            const auto person = std::ranges::find(state.population->people,*npc,&SessionPerson::id);
            require(*npc != 0 && person != state.population->people.end()); actor = person->name;
        }
        const auto &exports = selected.declaration.exports;
        const auto operation = exports.find("evaluate");
        const std::vector signature{ScriptKind::Integer,ScriptKind::Boolean,ScriptKind::Boolean,ScriptKind::Boolean,
            ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Boolean,ScriptKind::Boolean};
        require(selected.requirements.contains("bank-transfer-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && operation != exports.end() && operation->second.arguments == signature &&
            operation->second.result == ScriptKind::String);
        const auto sourceReference = resolve(state,request.source), destinationReference = resolve(state,request.destination);
        const auto source = sourceReference ? state.financialAccount(*sourceReference) : std::nullopt;
        const auto destination = destinationReference ? state.financialAccount(*destinationReference) : std::nullopt;
        auto instance = content.activate(bankTransferTarget,{},cancellation);
        const std::array<ScriptValue,8> arguments{std::int64_t(request.amount),state.financial.has_value(),
            source.has_value(),destination.has_value(),std::int64_t(source ? source->balance : 0),
            std::int64_t(destination ? destination->balance : 0),source.has_value(),destination.has_value()};
        const auto result = std::get<std::string>(instance->invoke("evaluate",arguments,cancellation));
        stopped();
        if (result == "refused") return {BankTransferOutcome::Refused,{}};
        if (result == "unsupported") return {BankTransferOutcome::Unsupported,{}};
        require(result == "transferred" && sourceReference && destinationReference && source && destination);
        auto candidate = state;
        // Account vectors are copied without resizing the candidate's bank owners.
        struct Bank { SessionFinancialBank *target; std::vector<FinancialAccount> accounts; };
        std::map<std::string,Bank,std::less<>> banks;
        for (const auto &reference : {*sourceReference,*destinationReference}) {
            if (banks.contains(reference.bank)) continue;
            const auto target = std::ranges::find(candidate.financial->banks,reference.bank,&SessionFinancialBank::host);
            require(target != candidate.financial->banks.end());
            banks.emplace(reference.bank,Bank{&*target,target->accounts.entries()});
        }
        const auto account = [&](const FinancialAccountReference &reference) -> FinancialAccount & {
            auto &entries = banks.at(reference.bank).accounts;
            const auto found = std::ranges::find(entries,reference.number,&FinancialAccount::number);
            require(found != entries.end()); return *found;
        };
        const auto balance = [&](const FinancialAccountReference &reference) -> std::int32_t & {
            auto &value = account(reference).value;
            if (auto *owned = std::get_if<OwnedFinancialAccount>(&value)) return owned->balance;
            if (auto *player = std::get_if<PlayerFinancialAccount>(&value)) return player->balance;
            return candidate.account.balance;
        };
        const auto append = [&](const FinancialAccountReference &reference, AccessLog log) {
            auto &value = account(reference).value;
            if (auto *owned = std::get_if<OwnedFinancialAccount>(&value)) owned->logs.append(std::move(log));
            else if (auto *player = std::get_if<PlayerFinancialAccount>(&value)) player->logs.appendRaw(std::move(log));
            else candidate.account.logs.appendRaw(std::move(log));
        };
        balance(*sourceReference) = wrap(std::uint32_t(balance(*sourceReference))-std::uint32_t(request.amount));
        balance(*destinationReference) = wrap(std::uint32_t(balance(*destinationReference))+std::uint32_t(request.amount));
        const auto log = [&](std::int32_t type, const BankTransferAccountKey &counterpart, std::string_view owner) {
            return AccessLog{state.date,request.source.bank,std::string(actor),type,0,
                {counterpart.bank+" "+counterpart.account,std::to_string(request.amount),std::string(owner)}};
        };
        append(*sourceReference,log(6,request.destination,destination->owner));
        append(*destinationReference,log(7,request.source,source->owner));
        for (auto &[address,bank] : banks)
            bank.target->accounts = FinancialBank::restore(std::move(bank.accounts),bank.target->accounts.previousNumber());
        candidate.validate(content); stopped();
        return {BankTransferOutcome::Transferred,std::move(candidate)};
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason,"Bank transfer failed: "+selected.provider);
    } catch (...) { throw std::runtime_error("Bank transfer failed: "+selected.provider); }
}
} // namespace
BankTransferResult prepareNpcBankTransfer(const ContentSet &content, const SessionState &state,
                                         const NpcBankTransfer &request, ScriptCancellation cancellation) {
    return prepareSettlement(content,state,submission({request.source,request.destination,request.amount}),request.actor,std::move(cancellation));
}
BankTransferResult preparePlayerBankTransfer(const ContentSet &content, const SessionState &state,
                                            const BankTransferRequest &request, ScriptCancellation cancellation) {
    return preparePlayerBankTransfer(content,state,submission(request),std::move(cancellation));
}
BankTransferResult preparePlayerBankTransfer(const ContentSet &content, const SessionState &state,
                                            const BankTransferSubmission &request, ScriptCancellation cancellation) {
    auto admission = prepareBankRobberyAdmission(content,state,PlayerActor{},request,cancellation);
    auto result = prepareSettlement(content,state,request,{},cancellation);
    if (admission && result.outcome != BankTransferOutcome::Unsupported) {
        if (!result.state) result.state = state;
        result.state->worldSchedule = std::move(*admission);
        result.state->validate(content);
    }
    if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled,"Bank transfer cancelled");
    return result;
}
} // namespace HackerElite
