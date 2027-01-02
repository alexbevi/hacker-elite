// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_robbery_outcome.h"
#include "engine/pack_rule.h"
#include "game/behavior_date_text.h"
#include "game/obituary.h"
#include "game/rating_change.h"
#include <algorithm>
#include <array>
#include <exception>
#include <memory>

namespace HackerElite {
namespace {
struct RatingEffect {
    RatingScore score;
    std::int32_t delta;
};

BankRobberyEvidence evidence(const SessionState &state, const BankTransferAccountKey &key) {
    if (!state.financial) return {};
    const auto *bank = state.findFinancialBank(key.bank);
    if (!bank) return {BankRobberyEvidence::State::Missing, {}};
    const auto *entry = bank->findExact(key.account);
    if (!entry) return {BankRobberyEvidence::State::Missing,{}};
    if (const auto *owned = std::get_if<OwnedFinancialAccount>(&entry->value))
        return {BankRobberyEvidence::State::Known, owned->logs};
    if (const auto *player = std::get_if<PlayerFinancialAccount>(&entry->value))
        return {BankRobberyEvidence::State::Known, player->logs.originalEvidence()};
    return {BankRobberyEvidence::State::Known, state.account.logs.originalEvidence()};
}
}
BankRobberyResolution prepareBankRobberyOutcome(const ContentSet &content, const SessionState &state,
        const BankRobberyEventData &event, std::string_view target, ScriptCancellation cancellation) {
    const auto selected = content.behavior(target);
    bool running = false, failed = false;
    const auto check = [&](bool value) {
        if (!value) { failed = true; throw std::runtime_error("Invalid bank robbery outcome"); }
    };
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Bank robbery outcome cancelled");
    };
    const auto active = [&] { stopped(); check(running && !failed); };
    try {
        stopped(); state.validate(content); event.transfer.validate(); check(event.attemptDate != 0);
        const auto &exports = selected.declaration.exports;
        const auto entry = exports.find("resolve");
        check(selected.requirements.contains("bank-robbery-outcome-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && entry != exports.end() && entry->second.arguments.empty() && entry->second.result == ScriptKind::Nil);
        std::optional<BankRobberyOutcome> choice, observed;
        std::string receiptRule;
        std::vector<RatingEffect> ratings;
        std::optional<SessionObituary> obituary;
        bool paused = false;
        std::exception_ptr childError;
        const auto choose = [&](BankRobberyOutcome value) {
            active();
            check(!choice && (value == BankRobberyOutcome::Clear || ratings.empty()) &&
                  (value == BankRobberyOutcome::Caught || !obituary));
            choice = value;
        };
        const auto integer = [&](const ScriptValue &value) {
            const auto n = std::get<std::int64_t>(value); check(n >= INT32_MIN && n <= INT32_MAX); return std::int32_t(n);
        };
        const auto key = [&](const ScriptValue &value) -> const BankTransferAccountKey & {
            active(); const auto side = std::get<std::int64_t>(value); check(side == 0 || side == 1);
            return side == 0 ? event.transfer.source : event.transfer.destination;
        };
        using enum ScriptKind;
        constexpr std::string_view legacyEnding = "hacker-elite:bank.robbery-legacy-ending";
        const auto capture = [&](const std::string &reason, std::string_view dateAuthority,
                                 const std::optional<BehaviorDateRecipe> &recipe) {
            active();
            check(!choice && ratings.empty() && !obituary);
            const auto *source = state.findComputer(event.transfer.source.bank);
            check(source != nullptr);
            try {
                auto date = formatBehaviorDate(content, dateAuthority, GameDate(state.date), recipe);
                SessionText text{std::string(target), reason, {{"date", std::move(date)}, {"computer", source->name}}};
                obituary = captureObituary(content, state, std::move(text), cancellation);
            } catch (...) {
                failed = true;
                childError = std::current_exception();
                throw;
            }
        };
        const auto endingEffects = [&](std::string_view dateAuthority) {
            return std::vector<ScriptHostFunction>{
                {"capture_obituary", {String}, Nil, [&](std::span<const ScriptValue> args) -> ScriptValue {
                    capture(std::get<std::string>(args[0]), target, std::nullopt);
                    return {};
                }},
                {"capture_obituary_with_date", {String, String, Boolean}, Nil,
                    [&, dateAuthority](std::span<const ScriptValue> args) -> ScriptValue {
                        capture(std::get<std::string>(args[0]), dateAuthority,
                                BehaviorDateRecipe{std::get<std::string>(args[1]), std::get<bool>(args[2])});
                        return {};
                    }},
                {"pause_session", {}, Nil, [&](auto) -> ScriptValue {
                    active();
                    check(!choice && obituary && !paused);
                    paused = true;
                    return {};
                }},
                {"complete_caught", {}, Nil, [&](auto) -> ScriptValue {
                    active();
                    check(paused);
                    choose(BankRobberyOutcome::Caught);
                    return {};
                }},
            };
        };
        const auto query = [&](std::string_view rule) -> ScriptValue {
            active();
            check(!observed || receiptRule == rule);
            if (!observed) {
                try {
                    observed = evaluateBankRobbery(content, event.transfer,
                        [&](const auto &reference) { return evidence(state, reference); }, cancellation, rule);
                    receiptRule = rule;
                } catch (...) {
                    failed = true;
                    childError = std::current_exception();
                    throw;
                }
            }
            switch (*observed) {
            case BankRobberyOutcome::Caught: return std::string("caught");
            case BankRobberyOutcome::Clear: return std::string("clear");
            default: return std::string("unsupported");
            }
        };
        std::vector<ScriptHostFunction> hosts{
            {"query", {}, String, [&](auto) { return query(bankRobberyTarget); }},
            packRuleOperation("query_robbery_receipts", String, target.substr(0, target.find(':')), selected,
                              "Unavailable bank robbery receipt rule", query),
            {"bank", {ScriptKind::Integer}, ScriptKind::String,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return key(a[0]).bank; }},
            {"account", {ScriptKind::Integer}, ScriptKind::String,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return key(a[0]).account; }},
            {"amount", {}, ScriptKind::Integer,
                [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(event.transfer.amount); }},
            {"now", {}, ScriptKind::Integer,
                [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(state.date); }},
            {"attempt_date", {}, ScriptKind::Integer,
                [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(event.attemptDate); }},
            {"clear", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    active();
                    check(ratings.empty());
                    choose(BankRobberyOutcome::Clear);
                    ratings = {{RatingScore::Uplink, integer(a[0])}, {RatingScore::Neuromancer, integer(a[1])}};
                    return {};
                }},
            {"caught", {ScriptKind::String}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    active();
                    check(!choice && !obituary && ratings.empty());
                    try {
                        const auto legacyEffects = endingEffects(legacyEnding);
                        invokeCheckedPackEffect(content, legacyEnding, "robbery-ending-effects-v1",
                                                legacyEffects, cancellation, a);
                    } catch (...) {
                        failed = true;
                        if (!childError) childError = std::current_exception();
                        throw;
                    }
                    check(choice == BankRobberyOutcome::Caught);
                    return {};
                }},
            {"unsupported", {}, ScriptKind::Nil,
                [&](std::span<const ScriptValue>) -> ScriptValue { choose(BankRobberyOutcome::Unsupported); return {}; }}
        };
        if (selected.requirements.contains("robbery-ending-effects-v1")) {
            auto effects = endingEffects(target);
            for (auto &effect : effects) hosts.push_back(std::move(effect));
        }
        if (selected.requirements.contains("robbery-rating-effects-v1")) {
            hosts.push_back({"rating_delta", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> args) -> ScriptValue {
                    active();
                    const auto &field = std::get<std::string>(args[0]);
                    check(!choice && !obituary && (field == "uplink" || field == "neuromancer"));
                    const auto score = field == "uplink" ? RatingScore::Uplink : RatingScore::Neuromancer;
                    check(std::ranges::find(ratings, score, &RatingEffect::score) == ratings.end());
                    ratings.push_back({score, integer(args[1])});
                    return {};
                }});
            hosts.push_back({"complete_clear", {}, ScriptKind::Nil,
                [&](std::span<const ScriptValue>) -> ScriptValue { choose(BankRobberyOutcome::Clear); return {}; }});
        }

        auto instance = content.activate(target, std::move(hosts), cancellation);
        running = true;
        try { (void)instance->invoke("resolve", {}, cancellation); }
        catch (...) { if (childError) std::rethrow_exception(childError); throw; }
        running = false; if (childError) std::rethrow_exception(childError);
        stopped(); check(!failed && choice.has_value());
        auto after = state;
        for (const auto &rating : ratings)
            after = prepareRatingChange(content, after, PlayerActor{}, rating.score, rating.delta, cancellation);
        if (obituary) after.obituary = std::move(obituary);
        if (paused) after.speed = 0;
        stopped(); after.validate(content); return {std::move(after), *choice};
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Bank robbery outcome failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Bank robbery outcome failed: " + selected.provider); }
}

std::function<bool()> bindBankRobberyEvent(std::string_view effect, std::vector<ScriptHostFunction> &actions,
    const ContentSet &content, SessionState &candidate, const WorldEvent &event, const ResolvedBehavior &handler,
    ScriptCancellation cancellation) {
    if (effect != "bank-robbery") return {};

    using enum ScriptKind;
    auto applied = std::make_shared<std::optional<bool>>();
    const auto apply = [&, applied, cancellation](auto selectRule) {
        if (applied->has_value()) throw std::runtime_error("Duplicate pack event effect");
        *applied = false;
        const auto rule = selectRule();
        const auto attempt = bankRobberyEventData(event);
        if (!attempt) throw std::runtime_error("Bank robbery requires a saved attempt");
        auto result = prepareBankRobberyOutcome(content, candidate, *attempt, rule, cancellation);
        if (result.outcome == BankRobberyOutcome::Unsupported) return false;
        candidate = std::move(result.state);
        *applied = true;
        return true;
    };
    const auto requireSupported = [](bool success) -> ScriptValue {
        if (!success) throw std::runtime_error("Bank robbery outcome is unavailable");
        return {};
    };
    if (handler.requirements.contains("pack-robbery-event-flow-v1")) {
        actions.push_back(packRuleOperation("apply_robbery_outcome", Boolean, event.pack.owner, handler,
            "Unavailable bank robbery outcome rule", [apply](std::string_view rule) {
                return apply([rule] { return rule; });
            }));
    }
    if (handler.requirements.contains("pack-robbery-outcome-rule-v1")) {
        actions.push_back(packRuleOperation("select_robbery_outcome", Nil, event.pack.owner, handler,
            "Unavailable bank robbery outcome rule", [apply, requireSupported](std::string_view rule) {
                return requireSupported(apply([rule] { return rule; }));
            }));
    }
    const auto legacy = [&content, cancellation, apply, requireSupported] {
        return requireSupported(apply([&] {
            std::array<std::string, 1> selection;
            selectPackPolicyTargets(content, "hacker-elite:bank.robbery-outcome-compatibility",
                                    "robbery-outcome-selector-v1", selection, cancellation);
            return std::move(selection.front());
        }));
    };
    actions.push_back({"resolve_bank_robbery", {String}, Nil, [&event, legacy](auto args) {
        if (std::get<std::string>(args[0]) != event.pack.payload)
            throw std::runtime_error("Bank robbery requires the saved payload");
        return legacy();
    }});
    actions.push_back({"apply", {}, Nil, [legacy](auto) { return legacy(); }});
    return [applied = std::move(applied)] { return applied->value_or(false); };
}
}
