// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/caught_legal.h"
#include <array>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid caught-legal request scope");
}
std::uint32_t date(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n > 0 && std::uint64_t(n) <= UINT32_MAX); return std::uint32_t(n);
}
}
WorldSchedule prepareCaughtLegal(const ContentSet &content, const SessionState &state,
        const WorldSchedule &sourceSchedule, std::string_view rule, const SessionActorReference &actor,
        std::string_view address, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Caught legal preparation cancelled");
    };
    stopped(); state.validate(content); sourceSchedule.validate(); require(!state.worldSchedule);
    const auto facts = state.actorFacts(actor);
    const auto *computer = state.findComputer(address);
    require(facts && computer && state.findHost(address));
    const auto selected = content.behavior(rule);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("caught-legal-v1") && !selected.declaration.stateSchema &&
        exports.size() == 1 && exports.contains("schedule") &&
        exports.at("schedule").arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean} &&
        exports.at("schedule").result == ScriptKind::Nil);
    auto after = sourceSchedule;
    LegalEventRequests events(after);
    bool running = false;
    const auto active = [&] { stopped(); require(running); };
    std::vector<ScriptHostFunction> hosts{
        {"event", {ScriptKind::String, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active();
                const auto &kind = std::get<std::string>(args[0]);
                require(kind == "gateway-seizure" || kind == "arrest" || kind == "shot-by-feds");
                SessionText reason{std::string(rule), std::get<std::string>(args[2]), {{"computer", computer->name}}};
                (void)formatSessionText(content, "en", reason);
                WorldEvent value{WorldEventKind::GatewaySeizure, date(args[1]), 0, {}};
                if (kind == "gateway-seizure") {
                    require(state.gateway.instanceId.has_value());
                    value.seizure = GatewaySeizureEventData{std::string(facts->name), *state.gateway.instanceId, std::move(reason)};
                } else {
                    value.kind = kind == "arrest" ? WorldEventKind::Arrest : WorldEventKind::ShotByFeds;
                    value.legal = PersonLegalEventData{std::string(facts->name), std::move(reason),
                        kind == "arrest" ? std::optional(computer->address) : std::nullopt};
                }
                return events.create(std::move(value));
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
        auto instance = content.activate(rule, std::move(hosts), cancellation);
        running = true;
        const std::array<ScriptValue, 3> args{std::int64_t(computer->security.action), std::int64_t(state.date),
            std::holds_alternative<PlayerActor>(actor)};
        instance->invoke("schedule", args, cancellation);
        running = false; stopped(); after.validate(); return after;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Caught legal preparation failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Caught legal preparation failed: " + selected.provider);
    }
}
SessionState prepareCaughtLegal(const ContentSet &content, const SessionState &state,
        std::string_view rule, const SessionActorReference &actor, std::string_view address, ScriptCancellation cancellation) {
    require(state.worldSchedule.has_value());
    auto after = state; auto schedule = std::move(*after.worldSchedule); after.worldSchedule.reset();
    after.worldSchedule = prepareCaughtLegal(content, after, schedule, rule, actor, address, std::move(cancellation));
    after.validate(content); return after;
}
}
