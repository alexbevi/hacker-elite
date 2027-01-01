// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/fine_failure.h"
#include "engine/pack_rule.h"
#include <array>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid unpaid-fine request scope");
}
void stopped(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load())
        throw ScriptError(ScriptFailure::Cancelled, "Unpaid fine preparation cancelled");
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
std::string selectLegacyFineFollowup(const ContentSet &content, const ScriptCancellation &cancellation) {
    std::array<std::string, 1> selection;
    selectPackPolicyTargets(content, "hacker-elite:missions.fine-followup-compatibility",
                            "fine-followup-rule-selector-v1", selection, cancellation);
    return std::move(selection.front());
}

WorldSchedule prepareUnpaidFineRequests(const ContentSet &content, const SessionState &state,
        const WorldSchedule &schedule, const SessionActorReference &actor, std::int32_t amount,
        std::string_view target, ScriptCancellation cancellation) {
    stopped(cancellation); state.validate(content); schedule.validate(); require(!state.worldSchedule);
    const auto facts = state.actorFacts(actor); require(facts.has_value());
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("fine-failure-v1") && !selected.declaration.stateSchema &&
        exports.size() == 1 && exports.contains("schedule") &&
        exports.at("schedule").arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean} &&
        exports.at("schedule").result == ScriptKind::Nil);
    auto after = schedule;
    LegalEventRequests events(after);
    bool running = false;
    const auto active = [&] { stopped(cancellation); require(running); };
    std::vector<ScriptHostFunction> hosts{
        {"seizure", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); require(state.gateway.instanceId.has_value());
                SessionText reason{std::string(target), std::get<std::string>(args[2]),
                    {{"amount", std::int64_t(integer(args[1]))}}};
                (void)formatSessionText(content, "en", reason);
                return events.create({.kind = WorldEventKind::GatewaySeizure, .date = date(args[0]), .sequence = 0,
                    .seizure = GatewaySeizureEventData{std::string(facts->name), *state.gateway.instanceId, std::move(reason)}});
            }},
        {"arrest", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active();
                SessionText reason{std::string(target), std::get<std::string>(args[3]),
                    {{"amount", std::int64_t(integer(args[1]))}, {"years", std::int64_t(integer(args[2]))}}};
                (void)formatSessionText(content, "en", reason);
                return events.create({.kind = WorldEventKind::Arrest, .date = date(args[0]), .sequence = 0,
                    .legal = PersonLegalEventData{std::string(facts->name), std::move(reason), {}, {}}});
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
        auto instance = content.activate(target, std::move(hosts), cancellation); running = true;
        const std::array<ScriptValue, 3> args{std::int64_t(state.date), std::int64_t(amount),
            std::holds_alternative<PlayerActor>(actor)};
        instance->invoke("schedule", args, cancellation); running = false;
        stopped(cancellation); after.validate(); return after;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Unpaid fine preparation failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Unpaid fine preparation failed: " + selected.provider); }
}
SessionState prepareUnpaidFine(const ContentSet &content, const SessionState &state,
        const SessionActorReference &actor, std::int32_t amount, std::string_view target, ScriptCancellation cancellation) {
    stopped(cancellation); state.validate(content); require(state.worldSchedule.has_value());
    auto after = state;
    auto schedule = std::move(*after.worldSchedule); after.worldSchedule.reset();
    schedule = prepareUnpaidFineRequests(content, after, schedule, actor, amount, target, cancellation);
    after.worldSchedule = std::move(schedule); after.validate(content); return after;
}
}
