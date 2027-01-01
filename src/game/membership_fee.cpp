// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/membership_fee.h"
#include "engine/event_cadence.h"
#include "game/incoming_mail.h"
#include "engine/legacy_recurring_event.h"
#include "engine/pack_rule.h"
#include "game/player_balance_change.h"
#include "game/world_schedule.h"
#include <algorithm>
#include <array>
#include <map>
#include <memory>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid actor account effect or recipient");
}

std::uint32_t legacyFeeDeadline(const ContentSet &content, std::string_view rule, std::uint32_t date,
                                const ScriptCancellation &cancellation) {
    const auto selected = content.behavior(rule);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    require(selected.requirements.contains("membership-fee-v1") && !selected.declaration.stateSchema &&
            exports.size() == 2 && exports.contains("next_deadline") && exports.contains("collect") &&
            exports.at("next_deadline").arguments == std::vector{Integer, Boolean} &&
            exports.at("next_deadline").result == Integer &&
            exports.at("collect").arguments == std::vector{Integer} && exports.at("collect").result == Nil);
    return packEventCadence(content, rule, {date, false}, nullptr, cancellation);
}

const SessionPersonFinancial *financialPerson(const SessionState &state, PersonId person) {
    const auto &people = state.financial->people;
    const auto found = std::ranges::find(people, person, &SessionPersonFinancial::person);
    return found == people.end() ? nullptr : &*found;
}

const FinancialAccountReference &selectedPersonAccount(const SessionState &state, PersonId person) {
    const auto *financial = financialPerson(state, person);
    require(financial && financial->currentAccount);
    return financial->accounts.at(*financial->currentAccount);
}

std::int32_t ownedBalance(const SessionState &state, PersonId person, const FinancialAccountReference &reference) {
    const auto *bank = state.findFinancialBank(reference.bank);
    const auto *entry = bank ? bank->find(reference.number) : nullptr;
    const auto *owned = entry ? std::get_if<OwnedFinancialAccount>(&entry->value) : nullptr;
    require(owned && owned->person == person);
    return owned->balance;
}

std::unique_ptr<BehaviorInstance> activateNpcDebit(const ContentSet &content, std::string_view target,
                                                  ScriptCancellation cancellation) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto subtract = exports.find("subtract");
    using enum ScriptKind;
    require(selected.requirements.contains("actor-account-debit-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && subtract != exports.end() &&
            subtract->second.arguments == std::vector{Integer, Integer} && subtract->second.result == Integer);
    return content.activate(target, {}, std::move(cancellation));
}
}

void MembershipFeeOpeningFacts::requireComplete() const {
    if (!complete())
        throw std::runtime_error("Membership fee requires known ratings, accounts and inboxes");
}

MembershipFeeOpeningFacts membershipFeeOpeningFacts(const SessionState &state) {
    if (!state.actorWorld) return {};
    MembershipFeeOpeningFacts facts{true, state.financial.has_value(), state.mail.has_value()};
    for (const auto &actor : state.actorWorld->order) {
        if (std::holds_alternative<PlayerActor>(actor)) continue;
        if (facts.ratings) {
            const auto entry = state.actorFacts(actor);
            facts.ratings = entry && entry->ratings.uplink.has_value();
        }
        if (facts.accounts) {
            const auto *person = std::get_if<PersonActor>(&actor);
            facts.accounts = !person || financialPerson(state, person->person);
        }
        if (facts.inboxes) {
            const auto *inbox = state.findIncomingMail(actor);
            facts.inboxes = inbox && inbox->has_value();
        }
    }
    return facts;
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
    std::vector<std::string_view> names;
    names.reserve(actors.size());
    for (const auto &actor : actors) names.push_back(candidate.actorFacts(actor)->name);
    const auto namesPreorder = [&] {
        const PackNameOrder traversal{
            "hacker-elite:world.actor-account-traversal", "actor-account-traversal-v1", "actor_compare",
        };
        return selectPackNameOrder(content, traversal, names, cancellation);
    };
    const bool usesCapturedIndices = selected.requirements.contains("actor-account-indices-v1");
    const bool selectsOrder = !usesCapturedIndices && selected.requirements.contains("actor-account-order-v1");
    auto order = usesCapturedIndices || selectsOrder ? std::vector<std::size_t>{} : namesPreorder();
    bool orderSelected = !selectsOrder;
    struct Settlement {
        bool debited = false;
        bool notified = false;
    };
    std::vector<Settlement> settled(actors.size());
    bool invoking = false;
    const auto index = [&](const ScriptValue &input) {
        const auto value = std::get<std::int64_t>(input);
        require(invoking && orderSelected && value > 0 && std::uint64_t(value) <= actors.size());
        return order.empty() ? std::size_t(value - 1) : order[value - 1];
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
    const auto claimDebit = [&](std::size_t i) {
        require(!settled[i].debited && hasAccount(i));
        settled[i].debited = true;
    };
    const auto person = [&](std::size_t i) {
        const auto *actor = std::get_if<PersonActor>(&actors[i]);
        require(actor);
        return actor->person;
    };
    const auto writeBalance = [&](std::size_t i, std::string receipt, const auto &calculate) {
        claimDebit(i);
        const auto id = person(i);
        const auto &account = selectedPersonAccount(candidate, id);
        const auto before = ownedBalance(candidate, id, account);
        const auto balance = calculate(before);
        require(balance >= INT32_MIN && balance <= INT32_MAX);
        _effects.push_back({actors[i], BalanceWrite{account, before, static_cast<std::int32_t>(balance),
                                                    std::move(receipt)}});
    };
    const auto debitPlayer = [&](std::size_t i, std::int32_t fee, const SessionText &receipt) {
        require(std::holds_alternative<PlayerActor>(actors[i]));
        claimDebit(i);
        _effects.push_back({actors[i], PlayerDebit{fee, receipt}});
    };
    std::map<std::string, std::unique_ptr<BehaviorInstance>, std::less<>> npcDebitRules;
    const auto debitPerson = [&](std::string_view rule, std::size_t i, std::int32_t fee, std::string receipt) {
        writeBalance(i, std::move(receipt), [&](std::int32_t before) {
            auto provider = npcDebitRules.find(rule);
            if (provider == npcDebitRules.end())
                provider = npcDebitRules.emplace(std::string(rule), activateNpcDebit(content, rule, cancellation)).first;
            const std::array<ScriptValue, 2> args{std::int64_t(before), std::int64_t(fee)};
            return std::get<std::int64_t>(provider->second->invoke("subtract", args, cancellation));
        });
    };
    const auto legacyDebit = [&](std::size_t i, std::int32_t fee, const SessionText &receipt, std::string rawReceipt) {
        if (std::holds_alternative<PlayerActor>(actors[i]))
            debitPlayer(i, fee, receipt);
        else
            debitPerson("hacker-elite:world.actor-account-debit", i, fee, std::move(rawReceipt));
    };
    const auto notify = [&](std::size_t i, MailResponse notice) {
        require(!settled[i].notified);
        settled[i].notified = true;
        _effects.push_back({actors[i], std::move(notice)});
    };
    const auto sendNotice = [&](std::size_t i, std::string identity, std::span<const ScriptValue> keys,
                                const std::string &argument, std::int64_t value) {
        require(mailReplyArgument(argument));
        auto body = message(keys[2]);
        body.arguments.emplace(argument, value);
        notify(i, {std::move(identity), message(keys[0]), message(keys[1]), std::move(body)});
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
    };
    if (selected.requirements.contains("actor-account-split-debit-v1")) {
        hosts.push_back({"debit_player", {Integer, Integer, String}, Nil, [&](auto args) -> ScriptValue {
            const auto i = index(args[0]);
            const auto fee = feeAmount(args[1]);
            const auto receipt = message(args[2]);
            (void)content.lookupOwnerDefaultText(target, receipt.key);
            debitPlayer(i, fee, receipt);
            return {};
        }});
        hosts.push_back({"debit_person", {String, Integer, Integer, String}, Nil, [&](auto args) -> ScriptValue {
            const auto i = index(args[1]);
            const auto fee = feeAmount(args[2]);
            const auto owner = target.substr(0, target.find(':'));
            const auto rule = requirePackBehavior(std::get<std::string>(args[0]), owner, selected.provider,
                                                  "Unavailable actor account debit rule");
            auto receipt = content.lookupOwnerDefaultText(target, std::get<std::string>(args[3]));
            debitPerson(rule, i, fee, std::move(receipt));
            return {};
        }});
    } else {
        hosts.push_back({"debit", {Integer, Integer, String}, Nil, [&](auto args) -> ScriptValue {
            const auto i = index(args[0]);
            const auto fee = feeAmount(args[1]);
            const auto receipt = message(args[2]);
            legacyDebit(i, fee, receipt, content.lookupOwnerDefaultText(target, receipt.key));
            return {};
        }});
    }
    if (selected.requirements.contains("actor-account-balance-v1")) {
        hosts.push_back({"is_player", {Integer}, Boolean, [&](auto args) -> ScriptValue {
            return std::holds_alternative<PlayerActor>(actors[index(args[0])]);
        }});
        hosts.push_back({"person_balance", {Integer}, Integer, [&](auto args) -> ScriptValue {
            const auto id = person(index(args[0]));
            return std::int64_t(ownedBalance(candidate, id, selectedPersonAccount(candidate, id)));
        }});
        hosts.push_back({"set_person_balance", {Integer, Integer, String}, Nil, [&](auto args) -> ScriptValue {
            const auto i = index(args[0]);
            const auto balance = std::get<std::int64_t>(args[1]);
            auto receipt = content.lookupOwnerDefaultText(target, std::get<std::string>(args[2]));
            writeBalance(i, std::move(receipt), [balance](auto) { return balance; });
            return {};
        }});
    }
    if (usesCapturedIndices) {
        hosts.push_back({"actor_compare", {Integer, Integer}, Integer, [&](auto args) -> ScriptValue {
            const auto first = names[index(args[0])];
            const auto second = names[index(args[1])];
            return std::int64_t(first.compare(second));
        }});
    } else if (selectsOrder) {
        hosts.push_back({"actor_order", {String}, Nil, [&](auto args) -> ScriptValue {
            require(invoking && !orderSelected);
            const auto &traversal = std::get<std::string>(args[0]);
            if (traversal == "name-preorder") order = namesPreorder();
            else require(traversal == "storage");
            orderSelected = true;
            return {};
        }});
    }
    struct LegacyRequest {
        std::size_t actor;
        std::int32_t fee;
        std::span<const ScriptValue> keys;
        std::optional<SessionText> receipt;
        std::string rawReceipt;
    };
    const LegacyRequest *legacyRequest = nullptr;
    std::unique_ptr<BehaviorInstance> legacyCharge;
    const auto runLegacyCharge = [&](const LegacyRequest &request) {
        if (!legacyCharge) {
            constexpr auto policy = "hacker-elite:world.actor-account-legacy-charge";
            require(!content.behavior(policy).declaration.stateSchema);
            legacyCharge = content.activate(policy, {
                {"debit", {}, Nil, [&](auto) -> ScriptValue {
                    require(legacyRequest && legacyRequest->receipt);
                    legacyDebit(legacyRequest->actor, legacyRequest->fee, *legacyRequest->receipt, legacyRequest->rawReceipt);
                    return {};
                }},
                {"notice", {String, String}, Nil, [&](auto args) -> ScriptValue {
                    require(legacyRequest);
                    sendNotice(legacyRequest->actor, std::get<std::string>(args[0]), legacyRequest->keys,
                               std::get<std::string>(args[1]), legacyRequest->fee);
                    return {};
                }},
            }, cancellation);
        }
        const bool charging = request.receipt.has_value();
        const std::array<ScriptValue, 2> facts{charging, charging && hasAccount(request.actor)};
        legacyRequest = &request;
        (void)legacyCharge->invoke("run", facts, cancellation);
        legacyRequest = nullptr;
    };
    if (!selected.requirements.contains("membership-fee-v1") ||
        selected.requirements.contains("membership-fee-notice-v1")) {
        hosts.push_back({"send_notice", {Integer, String, String, String, String, String, Integer}, Nil,
            [&](auto args) -> ScriptValue {
                sendNotice(index(args[0]), std::get<std::string>(args[1]), args.subspan(2, 3),
                           std::get<std::string>(args[5]), std::get<std::int64_t>(args[6]));
                return {};
            }});
    } else {
        hosts.push_back({"notice", {Integer, Integer, String, String, String}, Nil,
            [&](auto args) -> ScriptValue {
                runLegacyCharge({index(args[0]), feeAmount(args[1]), args.subspan(2), {}, {}});
                return {};
            }});
        hosts.push_back({"charge", {Integer, Integer, String, String, String, String}, Nil,
            [&](auto args) -> ScriptValue {
                const auto i = index(args[0]);
                require(!settled[i].debited && !settled[i].notified);
                const auto fee = feeAmount(args[1]);
                auto receipt = message(args[2]);
                auto rawReceipt = content.lookupOwnerDefaultText(target, receipt.key);
                runLegacyCharge({i, fee, args.subspan(3), std::move(receipt), std::move(rawReceipt)});
                return {};
            }});
    }
    auto rule = content.activate(target, std::move(hosts), cancellation);
    invoking = true;
    const std::array<ScriptValue, 1> args{std::int64_t(actors.size())};
    (void)rule->invoke("collect", args, cancellation);
    require(orderSelected);
}

void ActorAccountEffects::applyNext(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) {
    require(!finished());
    const auto &effect = _effects[_next];
    if (const auto *debit = std::get_if<PlayerDebit>(&effect.action)) {
        applyPlayerBalanceChange(content, candidate, -debit->fee, debit->receipt, cancellation);
    } else if (const auto *write = std::get_if<BalanceWrite>(&effect.action)) {
        const auto person = std::get<PersonActor>(effect.actor).person;
        require(selectedPersonAccount(candidate, person) == write->account);
        auto &banks = candidate.financial->banks;
        auto bank = std::ranges::find(banks, write->account.bank, &SessionFinancialBank::host);
        require(bank != banks.end());
        auto entries = bank->accounts.entries();
        const auto entry = std::ranges::find(entries, write->account.number, &FinancialAccount::number);
        auto *account = entry == entries.end() ? nullptr : std::get_if<OwnedFinancialAccount>(&entry->value);
        require(account && account->person == person && account->balance == write->before);
        account->balance = write->after;
        account->logs.append({candidate.date, "unknown", candidate.findPerson(person)->name, 1, 0,
                             {write->receipt, {}, {}}});
        bank->accounts = FinancialBank::restore(std::move(entries), bank->accounts.previousNumber());
    } else {
        appendActorNotice(candidate, effect.actor, std::get<MailResponse>(effect.action));
    }
    ++_next;
    if (finished()) candidate.validate(content);
}

void bindActorAccountEvent(std::vector<ScriptHostFunction> &actions, std::optional<ActorAccountEffects> &plan,
                           const ContentSet &content, SessionState &candidate, const WorldEvent &event,
                           const ResolvedBehavior &handler, bool effectRegistered, ScriptCancellation cancellation) {
    using enum ScriptKind;
    constexpr auto failure = "Invalid actor account effect or recipient";
    if (handler.requirements.contains("pack-actor-account-effects-v3")) {
        if (effectRegistered) {
            actions.push_back(packRuleOperation("settle_actor_accounts", Nil, event.pack.owner, handler, failure,
                [&content, &candidate, cancellation, started = false](std::string_view target) mutable -> ScriptValue {
                    require(!started);
                    started = true;
                    ActorAccountEffects settlement(content, candidate, target, cancellation);
                    while (!settlement.finished())
                        settlement.applyNext(content, candidate, cancellation);
                    return {};
                }));
        }
        return;
    }
    const auto prepare = [&plan, &content, &candidate, cancellation](std::string_view target) -> ScriptValue {
        require(!plan);
        plan.emplace(content, candidate, target, cancellation);
        return std::int64_t(plan->size());
    };
    const auto applyNext = [&plan, &content, &candidate, cancellation](auto) -> ScriptValue {
        require(plan.has_value());
        plan->applyNext(content, candidate, cancellation);
        return {};
    };
    const auto collect = [&plan, &content, prepare, applyNext, cancellation](std::string_view target) -> ScriptValue {
        require(!plan);
        invokeCheckedPackEffect(content, "hacker-elite:world.actor-account-legacy-flow",
                                "legacy-actor-account-flow-v1", {
            {"prepare_actor_account_effects", {}, Integer, [prepare, target](auto) { return prepare(target); }},
            {"apply_actor_account_effect", {}, Nil, applyNext},
        }, cancellation);
        require(plan && plan->finished());
        return {};
    };
    const bool selectsRule = handler.requirements.contains("pack-actor-account-effects-v2") ? effectRegistered
        : handler.requirements.contains("pack-actor-account-effects-v1");
    if (selectsRule) {
        actions.push_back(packRuleOperation("prepare_actor_account_effects", Integer, event.pack.owner, handler,
                                           failure, prepare));
        actions.push_back({"apply_actor_account_effect", {}, Nil, applyNext});
        actions.push_back(packRuleOperation("collect_actor_account_effects", Nil, event.pack.owner, handler,
                                           failure, collect));
        return;
    }

    const bool legacy = isStatelessPackEvent(event, "hacker-elite", "membership-fee");
    if (!legacy && !handler.requirements.contains("membership-fee-v1")) return;
    const auto selection = std::make_shared<std::array<std::string, 1>>();
    const auto legacyRule = [&content, cancellation, selection]() -> const std::string & {
        if (selection->front().empty())
            selectPackPolicyTargets(content, "hacker-elite:world.membership-fee-compatibility",
                                    "membership-fee-rule-selector-v1", *selection, cancellation);
        return selection->front();
    };
    bindLegacyRecurringEvent(actions,
        {"collect_membership_fee", "membership_fee_deadline",
         [collect, legacyRule] { collect(legacyRule()); },
         [&plan] { return plan.has_value(); },
         [&content, legacyRule, cancellation](auto date) {
             return legacyFeeDeadline(content, legacyRule(), date, cancellation);
         }},
        legacy ? std::optional{event.date} : std::nullopt);
    if (handler.requirements.contains("membership-fee-effects-v1")) {
        actions.push_back({"prepare_membership_fee", {}, Integer, [prepare, legacyRule](auto) {
            return prepare(legacyRule());
        }});
        actions.push_back({"apply_membership_fee_effect", {}, Nil, applyNext});
    }
}
}
