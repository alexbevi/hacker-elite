// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_robbery_admission.h"
#include "game/session_record_codec.h"
#include <algorithm>

namespace HackerElite {
void queueBankRobberyAttempt(WorldSchedule &schedule, std::uint32_t date, const BankRobberyEventData &data) {
    schedule.insertPack(date, {"hacker-elite", std::string(bankRobberyEventName),
                               SessionRecordCodec::robberyJson(data).dump(), true});
}

std::optional<WorldSchedule> prepareBankRobberyAdmission(const ContentSet &content, const SessionState &state,
        const SessionActorReference &actor, const BankTransferSubmission &request, ScriptCancellation cancellation) {
    const auto selected = content.behavior(bankRobberyAdmissionTarget);
    bool running = false, failed = false;
    const auto check = [&](bool value) {
        if (!value) { failed = true; throw std::runtime_error("Invalid bank robbery admission"); }
    };
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Bank robbery admission cancelled");
    };
    const auto active = [&] { stopped(); check(running && !failed); };
    try {
        stopped(); state.validate(content); request.validate();
        check(state.actorFacts(actor).has_value());
        for (const auto *key : {&request.source, &request.destination})
            check(key->bank.size() + 1 + key->account.size() <= 127);
        const auto &exports = selected.declaration.exports;
        const auto entry = exports.find("admit");
        check(selected.requirements.contains("bank-robbery-admission-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && entry != exports.end() && entry->second.arguments.empty() && entry->second.result == ScriptKind::Nil);
        std::optional<WorldSchedule> result;
        const auto key = [&](const ScriptValue &value) -> const BankTransferAccountKey & {
            active(); const auto side = std::get<std::int64_t>(value); check(side == 0 || side == 1);
            return side == 0 ? request.source : request.destination;
        };
        const auto linksKnown = [&] { return state.financial && state.financial->playerAccounts.has_value(); };
        std::vector<ScriptHostFunction> hosts{
            {"player_links_known", {}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue>) -> ScriptValue { active(); return linksKnown(); }},
            {"player_account", {ScriptKind::Integer}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto &value = key(a[0]);
                    const auto text = value.bank + " " + value.account;
                    check(text.size() <= 63 && linksKnown());
                    return std::ranges::any_of(*state.financial->playerAccounts, [&](const auto &reference) {
                        return text == reference.bank + " " + std::to_string(reference.number);
                    });
                }},
            {"actor_player", {}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::holds_alternative<PlayerActor>(actor); }},
            {"now", {}, ScriptKind::Integer,
                [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(state.date); }},
            {"bank", {ScriptKind::Integer}, ScriptKind::String,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return key(a[0]).bank; }},
            {"account", {ScriptKind::Integer}, ScriptKind::String,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return key(a[0]).account; }},
            {"amount", {}, ScriptKind::Integer,
                [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(request.amount); }},
            {"schedule", {ScriptKind::Integer}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    active(); const auto date = std::get<std::int64_t>(a[0]);
                    check(!result && state.worldSchedule && date > 0 && std::uint64_t(date) <= UINT32_MAX);
                    try {
                        auto schedule = *state.worldSchedule;
                        queueBankRobberyAttempt(schedule, std::uint32_t(date), {request, state.date});
                        result = std::move(schedule);
                    }
                    catch (...) { failed = true; throw; }
                    return {};
                }}
        };
        auto instance = content.activate(bankRobberyAdmissionTarget, std::move(hosts), cancellation);
        running = true; (void)instance->invoke("admit", {}, cancellation); running = false;
        stopped(); check(!failed); if (result) result->validate(); return result;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Bank robbery admission failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Bank robbery admission failed: " + selected.provider); }
}
}
