// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/membership_fee.h"
#include "game/incoming_mail.h"
#include "game/player_balance_change.h"
#include "game/world_name_index.h"
#include "game/world_schedule.h"
#include <algorithm>
#include <array>
#include <bit>

namespace HackerElite {
namespace {
constexpr std::string_view legacySender = "Uplink Corporation";

void require(bool value) {
    if (!value) throw std::runtime_error("Invalid actor account effect or recipient");
}

std::unique_ptr<BehaviorInstance> activateFeeCadence(const ContentSet &content, ScriptCancellation cancellation) {
    const auto selected = content.behavior(membershipFeeTarget);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    require(selected.requirements.contains("membership-fee-v1") && !selected.declaration.stateSchema &&
            exports.size() == 2 && exports.contains("next_deadline") && exports.contains("collect") &&
            exports.at("next_deadline").arguments == std::vector{Integer, Boolean} &&
            exports.at("next_deadline").result == Integer &&
            exports.at("collect").arguments == std::vector{Integer} && exports.at("collect").result == Nil);
    return content.activate(membershipFeeTarget, {}, std::move(cancellation));
}

const SessionPersonFinancial *financialPerson(const SessionState &state, PersonId person) {
    const auto &people = state.financial->people;
    const auto found = std::ranges::find(people, person, &SessionPersonFinancial::person);
    return found == people.end() ? nullptr : &*found;
}

void debitPerson(SessionState &state, PersonId person, std::int32_t debit, std::string receipt) {
    const auto *financial = financialPerson(state, person);
    require(financial && financial->currentAccount);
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
    auto rule = activateFeeCadence(content, cancellation);
    const std::array<ScriptValue, 2> args{std::int64_t(date), initial};
    const auto next = std::get<std::int64_t>(rule->invoke("next_deadline", args, cancellation));
    require(next > date && next <= UINT32_MAX);
    return static_cast<std::uint32_t>(next);
}

ActorAccountEffects::ActorAccountEffects(const ContentSet &content, const SessionState &candidate,
                                         std::string_view target, ScriptCancellation cancellation) {
    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto collect = exports.find("collect");
    require(!selected.declaration.stateSchema && collect != exports.end() &&
            collect->second.arguments == std::vector{Integer} && collect->second.result == Nil);
    candidate.validate(content);
    require(candidate.actorWorld && candidate.financial && candidate.mail);
    const auto actors = candidate.actorWorld->order;
    const auto order = namePreorder(actors.size(), [&](std::size_t index) { return candidate.actorFacts(actors[index])->name; });
    struct Settlement {
        bool debited = false;
        bool notified = false;
    };
    std::vector<Settlement> settled(actors.size());
    bool invoking = false;
    const auto index = [&](const ScriptValue &input) {
        const auto value = std::get<std::int64_t>(input);
        require(invoking && value > 0 && std::uint64_t(value) <= order.size());
        return order[value - 1];
    };
    const auto hasAccount = [&](std::size_t i) {
        if (std::holds_alternative<PlayerActor>(actors[i])) return !candidate.pendingPlayerBank;
        if (const auto *person = std::get_if<PersonActor>(&actors[i])) {
            const auto *financial = financialPerson(candidate, person->person);
            require(financial);
            return financial->currentAccount.has_value();
        }
        return false;
    };
    const auto feeAmount = [&](const ScriptValue &input) {
        const auto amount = std::get<std::int64_t>(input);
        require(amount > 0 && amount <= INT32_MAX);
        return static_cast<std::int32_t>(amount);
    };
    const auto message = [target](const ScriptValue &key) {
        return SessionText{std::string(target), std::get<std::string>(key), {}};
    };
    const auto debit = [&](std::size_t i, std::int32_t fee, const SessionText &receipt, std::string rawReceipt) {
        require(!settled[i].debited && hasAccount(i));
        settled[i].debited = true;
        _effects.push_back({actors[i], Debit{fee, receipt, std::move(rawReceipt)}});
    };
    const auto notify = [&](std::size_t i, MailResponse notice) {
        require(!settled[i].notified);
        settled[i].notified = true;
        _effects.push_back({actors[i], std::move(notice)});
    };

    std::vector<ScriptHostFunction> hosts{
        {"rank", {Integer}, Integer, [&](auto args) -> ScriptValue {
            const auto rank = candidate.actorFacts(actors[index(args[0])])->ratings.uplink;
            require(rank.has_value());
            return std::int64_t(*rank);
        }},
        {"has_account", {Integer}, Boolean, [&](auto args) -> ScriptValue {
            return hasAccount(index(args[0]));
        }},
        {"debit", {Integer, Integer, String}, Nil, [&](auto args) -> ScriptValue {
            const auto i = index(args[0]);
            const auto fee = feeAmount(args[1]);
            const auto receipt = message(args[2]);
            debit(i, fee, receipt, content.lookupOwnerDefaultText(target, receipt.key));
            return {};
        }}
    };
    if (!selected.requirements.contains("membership-fee-v1") ||
        selected.requirements.contains("membership-fee-notice-v1")) {
        hosts.push_back({"send_notice", {Integer, String, String, String, String, String, Integer}, Nil,
            [&](auto args) -> ScriptValue {
                const auto i = index(args[0]);
                const auto &argument = std::get<std::string>(args[5]);
                require(mailReplyArgument(argument));
                auto body = message(args[4]);
                body.arguments.emplace(argument, std::get<std::int64_t>(args[6]));
                notify(i, {std::get<std::string>(args[1]), message(args[2]), message(args[3]), std::move(body)});
                return {};
            }});
    } else {
        const auto legacyNotice = [&](std::int32_t fee, std::span<const ScriptValue> keys) {
            auto body = message(keys[2]);
            body.arguments.emplace("fee", std::int64_t(fee));
            return MailResponse{std::string(legacySender), message(keys[0]), message(keys[1]), std::move(body)};
        };
        hosts.push_back({"notice", {Integer, Integer, String, String, String}, Nil,
            [&, legacyNotice](auto args) -> ScriptValue {
                notify(index(args[0]), legacyNotice(feeAmount(args[1]), args.subspan(2)));
                return {};
            }});
        hosts.push_back({"charge", {Integer, Integer, String, String, String, String}, Nil,
            [&, legacyNotice](auto args) -> ScriptValue {
                const auto i = index(args[0]);
                require(!settled[i].debited && !settled[i].notified);
                const auto fee = feeAmount(args[1]);
                const auto receipt = message(args[2]);
                auto rawReceipt = content.lookupOwnerDefaultText(target, receipt.key);
                if (hasAccount(i)) debit(i, fee, receipt, std::move(rawReceipt));
                notify(i, legacyNotice(fee, args.subspan(3)));
                return {};
            }});
    }
    auto rule = content.activate(target, std::move(hosts), cancellation);
    invoking = true;
    const std::array<ScriptValue, 1> args{std::int64_t(order.size())};
    (void)rule->invoke("collect", args, cancellation);
}

void ActorAccountEffects::applyNext(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) {
    require(!finished());
    const auto &effect = _effects[_next];
    if (const auto *debit = std::get_if<Debit>(&effect.action)) {
        if (std::holds_alternative<PlayerActor>(effect.actor))
            applyPlayerBalanceChange(content, candidate, -debit->fee, debit->receipt, cancellation);
        else
            debitPerson(candidate, std::get<PersonActor>(effect.actor).person, -debit->fee, debit->rawReceipt);
    } else {
        appendActorNotice(candidate, effect.actor, std::get<MailResponse>(effect.action));
    }
    ++_next;
    if (finished()) candidate.validate(content);
}

void bindActorAccountEvent(std::vector<ScriptHostFunction> &actions, std::optional<ActorAccountEffects> &plan,
                           const ContentSet &content, SessionState &candidate, const WorldEvent &event,
                           const ResolvedBehavior &handler, ScriptCancellation cancellation) {
    using enum ScriptKind;
    const auto prepare = [&plan, &content, &candidate, cancellation](std::string_view target) {
        require(!plan);
        plan.emplace(content, candidate, target, cancellation);
    };
    const auto applyNext = [&plan, &content, &candidate, cancellation] {
        require(plan.has_value());
        plan->applyNext(content, candidate, cancellation);
    };
    const auto collect = [&plan, prepare, applyNext](std::string_view target) -> ScriptValue {
        prepare(target);
        while (!plan->finished()) applyNext();
        return {};
    };
    if (handler.requirements.contains("pack-actor-account-effects-v1")) {
        const auto providerOwner = handler.provider.substr(0, handler.provider.find(':'));
        actions.push_back({"collect_actor_account_effects", {String}, Nil,
            [owner = event.pack->owner, providerOwner, collect](auto args) -> ScriptValue {
                const auto &id = std::get<std::string>(args[0]);
                const auto separator = id.find(':');
                if (separator == id.npos) return collect(owner + ":" + id);
                const auto prefix = id.substr(0, separator);
                require(prefix == owner || prefix == providerOwner);
                return collect(id);
            }});
        return;
    }

    const bool legacy = isStatelessPackEvent(event, "hacker-elite", "membership-fee");
    if (!legacy && !handler.requirements.contains("membership-fee-v1")) return;
    const auto charge = [collect](auto) { return collect(membershipFeeTarget); };
    const auto next = [&content, cancellation](std::int64_t date) -> ScriptValue {
        require(date > 0 && date <= UINT32_MAX);
        return std::int64_t(membershipFeeDeadline(content, static_cast<std::uint32_t>(date), false, cancellation));
    };
    actions.push_back({"collect_membership_fee", {}, Nil, charge});
    actions.push_back({"membership_fee_deadline", {Integer}, Integer,
        [next](auto args) { return next(std::get<std::int64_t>(args[0])); }});
    if (legacy) {
        actions.push_back({"apply", {}, Nil, charge});
        actions.push_back({"next_deadline", {}, Integer, [&plan, date = event.date, next](auto) {
            require(plan.has_value());
            return next(date);
        }});
    }
    if (handler.requirements.contains("membership-fee-effects-v1")) {
        actions.push_back({"prepare_membership_fee", {}, Integer, [&plan, prepare](auto) -> ScriptValue {
            prepare(membershipFeeTarget);
            return std::int64_t(plan->size());
        }});
        actions.push_back({"apply_membership_fee_effect", {}, Nil, [applyNext](auto) -> ScriptValue {
            applyNext();
            return {};
        }});
    }
}
}
