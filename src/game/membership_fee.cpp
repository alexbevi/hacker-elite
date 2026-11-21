// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/membership_fee.h"
#include "game/incoming_mail.h"
#include "game/player_balance_change.h"
#include "game/world_name_index.h"
#include <algorithm>
#include <array>
#include <bit>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:world.membership-fee";
constexpr std::string_view sender = "Uplink Corporation";

void require(bool value) {
    if (!value) throw std::runtime_error("Invalid membership fee contract or recipient");
}

std::unique_ptr<BehaviorInstance> activate(const ContentSet &content, std::vector<ScriptHostFunction> hosts,
                                           ScriptCancellation cancellation) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    require(selected.requirements.contains("membership-fee-v1") && !selected.declaration.stateSchema &&
            exports.size() == 2 && exports.contains("next_deadline") && exports.contains("collect") &&
            exports.at("next_deadline").arguments == std::vector{Integer, Boolean} &&
            exports.at("next_deadline").result == Integer &&
            exports.at("collect").arguments == std::vector{Integer} && exports.at("collect").result == Nil);
    return content.activate(target, std::move(hosts), std::move(cancellation));
}

const SessionPersonFinancial *financialPerson(const SessionState &state, PersonId person) {
    const auto &people = state.financial->people;
    const auto found = std::ranges::find(people, person, &SessionPersonFinancial::person);
    return found == people.end() ? nullptr : &*found;
}

void debitPerson(SessionState &state, PersonId person, std::int32_t debit, std::string receipt) {
    const auto *financial = financialPerson(state, person);
    require(financial);
    if (!financial->currentAccount) return;
    const auto &reference = financial->accounts.at(*financial->currentAccount);
    auto &banks = state.financial->banks;
    auto bank = std::ranges::find(banks, reference.bank, &SessionFinancialBank::host);
    require(bank != banks.end());
    auto entries = bank->accounts.entries();
    const auto entry = std::ranges::find(entries, reference.number, &FinancialAccount::number);
    auto *account = entry == entries.end() ? nullptr : std::get_if<OwnedFinancialAccount>(&entry->value);
    require(account && account->person == person);
    account->balance = std::bit_cast<std::int32_t>(std::uint32_t(account->balance) + std::uint32_t(debit));
    account->logs.append({state.date, "unknown", state.findPerson(person)->name, 1, 0,
                         {std::move(receipt), {}, {}}});
    bank->accounts = FinancialBank::restore(std::move(entries), bank->accounts.previousNumber());
}
}

bool membershipFeeFactsKnown(const SessionState &state) {
    if (!state.actorWorld || !state.financial || !state.mail) return false;
    return std::ranges::all_of(state.actorWorld->order, [&](const auto &actor) {
        if (std::holds_alternative<PlayerActor>(actor)) return true;
        const auto facts = state.actorFacts(actor);
        const auto *inbox = state.findIncomingMail(actor);
        if (!facts || !facts->ratings.uplink || !inbox || !*inbox) return false;
        const auto *person = std::get_if<PersonActor>(&actor);
        return !person || financialPerson(state, person->person);
    });
}

std::uint32_t membershipFeeDeadline(const ContentSet &content, std::uint32_t date, bool initial,
                                   ScriptCancellation cancellation) {
    auto rule = activate(content, {}, cancellation);
    const std::array<ScriptValue, 2> args{std::int64_t(date), initial};
    const auto next = std::get<std::int64_t>(rule->invoke("next_deadline", args, cancellation));
    require(next > date && next <= UINT32_MAX);
    return static_cast<std::uint32_t>(next);
}

SessionState prepareMembershipFee(const ContentSet &content, const SessionState &state,
                                  ScriptCancellation cancellation) {
    state.validate(content);
    require(state.actorWorld && state.financial && state.mail);
    const auto &actors = state.actorWorld->order;
    const auto order = namePreorder(actors.size(), [&](std::size_t index) { return state.actorFacts(actors[index])->name; });
    std::vector<bool> charged(actors.size());
    auto after = state;
    bool invoking = false;
    const auto index = [&](const ScriptValue &input) {
        const auto value = std::get<std::int64_t>(input);
        require(invoking && value > 0 && std::uint64_t(value) <= order.size());
        return order[value - 1];
    };
    using enum ScriptKind;
    auto rule = activate(content, {
        {"rank", {Integer}, Integer, [&](auto args) -> ScriptValue {
            const auto rank = state.actorFacts(actors[index(args[0])])->ratings.uplink;
            require(rank.has_value());
            return std::int64_t(*rank);
        }},
        {"charge", {Integer, Integer, String, String, String, String}, Nil, [&](auto args) -> ScriptValue {
            const auto i = index(args[0]);
            const auto fee = std::get<std::int64_t>(args[1]);
            require(!charged[i] && fee > 0 && fee <= INT32_MAX);
            charged[i] = true;
            const auto &actor = actors[i];
            const auto debit = -static_cast<std::int32_t>(fee);
            const auto text = [&](std::size_t key) -> SessionText {
                return {std::string(target), std::get<std::string>(args[key]), {}};
            };
            const auto receipt = text(2);
            auto originalReceipt = content.lookupOwnerDefaultText(target, receipt.key);
            if (std::holds_alternative<PlayerActor>(actor)) {
                if (!after.pendingPlayerBank)
                    after = preparePlayerBalanceChange(content, after, debit, receipt, cancellation);
            } else if (const auto *person = std::get_if<PersonActor>(&actor))
                debitPerson(after, person->person, debit, std::move(originalReceipt));
            auto body = text(5);
            body.arguments.emplace("fee", fee);
            appendActorNotice(after, actor, {std::string(sender), text(3), text(4), std::move(body)});
            return {};
        }}
    }, cancellation);
    invoking = true;
    const std::array<ScriptValue, 1> args{std::int64_t(order.size())};
    (void)rule->invoke("collect", args, cancellation);
    after.validate(content);
    return after;
}
}
