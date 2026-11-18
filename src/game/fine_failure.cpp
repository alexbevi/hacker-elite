// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/fine_failure.h"
#include <array>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid unpaid-fine request scope");
}
std::uint32_t date(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n > 0 && std::uint64_t(n) <= UINT32_MAX); return std::uint32_t(n);
}
std::int32_t integer(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= INT32_MIN && n <= INT32_MAX); return std::int32_t(n);
}
}
SessionState prepareUnpaidFine(const ContentSet &content, const SessionState &state,
        const SessionActorReference &actor, std::int32_t amount, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Unpaid fine preparation cancelled");
    };
    stopped(); state.validate(content);
    const auto facts = state.actorFacts(actor); require(facts && state.worldSchedule);
    const auto selected = content.behavior(fineFailureTarget);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("fine-failure-v1") && !selected.declaration.stateSchema &&
        exports.size() == 1 && exports.contains("schedule") &&
        exports.at("schedule").arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean} &&
        exports.at("schedule").result == ScriptKind::Nil);
    auto after = state;
    LegalEventRequests events(*after.worldSchedule);
    bool running = false;
    const auto active = [&] { stopped(); require(running); };
    std::vector<ScriptHostFunction> hosts{
        {"seizure", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); require(state.gateway.instanceId.has_value());
                SessionText reason{std::string(fineFailureTarget), std::get<std::string>(args[2]),
                    {{"amount", std::int64_t(integer(args[1]))}}};
                (void)formatSessionText(content, "en", reason);
                return events.create({WorldEventKind::GatewaySeizure, date(args[0]), 0, {},
                    GatewaySeizureEventData{std::string(facts->name), *state.gateway.instanceId, std::move(reason)}});
            }},
        {"arrest", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active();
                SessionText reason{std::string(fineFailureTarget), std::get<std::string>(args[3]),
                    {{"amount", std::int64_t(integer(args[1]))}, {"years", std::int64_t(integer(args[2]))}}};
                (void)formatSessionText(content, "en", reason);
                return events.create({WorldEventKind::Arrest, date(args[0]), 0, {}, {},
                    PersonLegalEventData{std::string(facts->name), std::move(reason), {}, {}}});
            }},
        {"warning", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); events.warning(std::get<std::int64_t>(args[0]), date(args[1])); return {};
            }},
        {"schedule", {ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); events.schedule(std::get<std::int64_t>(args[0])); return {};
            }}
    };
    try {
        auto instance = content.activate(fineFailureTarget, std::move(hosts), cancellation); running = true;
        const std::array<ScriptValue, 3> args{std::int64_t(state.date), std::int64_t(amount),
            std::holds_alternative<PlayerActor>(actor)};
        instance->invoke("schedule", args, cancellation); running = false;
        stopped(); after.validate(content); return after;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Unpaid fine preparation failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Unpaid fine preparation failed: " + selected.provider); }
}
}
