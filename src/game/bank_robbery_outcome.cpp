// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_robbery_outcome.h"
#include "game/game_date_text.h"
#include "game/obituary.h"
#include "game/rating_change.h"
#include <algorithm>
#include <exception>

namespace HackerElite {
namespace {
BankRobberyEvidence evidence(const SessionState &state, const BankRobberyAccountKey &key) {
    if (!state.financial) return {};
    const auto *bank = state.findFinancialBank(key.bank);
    if (!bank) return {BankRobberyEvidence::State::Missing, {}};
    const auto &entries = bank->entries();
    const auto entry = std::ranges::find_if(entries, [&](const auto &value) { return std::to_string(value.number) == key.account; });
    if (entry == entries.end()) return {BankRobberyEvidence::State::Missing, {}};
    if (const auto *owned = std::get_if<OwnedFinancialAccount>(&entry->value))
        return {BankRobberyEvidence::State::Known, owned->logs};
    if (const auto *player = std::get_if<PlayerFinancialAccount>(&entry->value))
        return {BankRobberyEvidence::State::Known, player->logs};
    return {BankRobberyEvidence::State::Known, state.account.logs.originalEvidence()};
}
}
BankRobberyResolution prepareBankRobberyOutcome(const ContentSet &content, const SessionState &state,
        const BankRobberyEventData &event, ScriptCancellation cancellation) {
    const auto selected = content.behavior(bankRobberyOutcomeTarget);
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
        std::int32_t uplink = 0, neuromancer = 0;
        std::string reason;
        std::exception_ptr queryError;
        const auto choose = [&](BankRobberyOutcome value) { active(); check(!choice); choice = value; };
        const auto integer = [&](const ScriptValue &value) {
            const auto n = std::get<std::int64_t>(value); check(n >= INT32_MIN && n <= INT32_MAX); return std::int32_t(n);
        };
        const auto key = [&](const ScriptValue &value) -> const BankRobberyAccountKey & {
            active(); const auto side = std::get<std::int64_t>(value); check(side == 0 || side == 1);
            return side == 0 ? event.transfer.source : event.transfer.destination;
        };
        std::vector<ScriptHostFunction> hosts{
            {"query", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
                active();
                if (!observed) try {
                    observed = evaluateBankRobbery(content, event.transfer,
                        [&](const auto &reference) { return evidence(state, reference); }, cancellation);
                } catch (...) { failed = true; queryError = std::current_exception(); throw; }
                switch (*observed) {
                case BankRobberyOutcome::Caught: return std::string("caught");
                case BankRobberyOutcome::Clear: return std::string("clear");
                default: return std::string("unsupported");
                }
            }},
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
                    choose(BankRobberyOutcome::Clear); uplink = integer(a[0]); neuromancer = integer(a[1]); return {};
                }},
            {"caught", {ScriptKind::String}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    choose(BankRobberyOutcome::Caught); reason = std::get<std::string>(a[0]); return {};
                }},
            {"unsupported", {}, ScriptKind::Nil,
                [&](std::span<const ScriptValue>) -> ScriptValue { choose(BankRobberyOutcome::Unsupported); return {}; }}
        };
        auto instance = content.activate(bankRobberyOutcomeTarget, std::move(hosts), cancellation);
        running = true;
        try { (void)instance->invoke("resolve", {}, cancellation); }
        catch (...) { if (queryError) std::rethrow_exception(queryError); throw; }
        running = false; if (queryError) std::rethrow_exception(queryError);
        stopped(); check(!failed && choice.has_value());
        auto after = state;
        if (*choice == BankRobberyOutcome::Clear) {
            after = prepareRatingChange(content, after, PlayerActor{}, RatingScore::Uplink, uplink, cancellation);
            after = prepareRatingChange(content, after, PlayerActor{}, RatingScore::Neuromancer, neuromancer, cancellation);
        } else if (*choice == BankRobberyOutcome::Caught) {
            const auto *source = state.findComputer(event.transfer.source.bank); check(source != nullptr);
            SessionText text{std::string(bankRobberyOutcomeTarget), std::move(reason),
                {{"date", formatGameDate(content.catalogs(), "en", GameDate(state.date)).longText.message.text},
                 {"computer", source->name}}};
            after.obituary = captureObituary(content, state, std::move(text), cancellation);
            after.speed = 0;
        }
        stopped(); after.validate(content); return {std::move(after), *choice};
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Bank robbery outcome failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Bank robbery outcome failed: " + selected.provider); }
}
}
