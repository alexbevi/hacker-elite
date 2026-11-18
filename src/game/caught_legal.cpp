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
struct CapturedEvent {
    WorldEvent value;
    bool warned = false, scheduled = false;
};
}
SessionState prepareCaughtLegal(const ContentSet &content, const SessionState &state,
        const SessionActorReference &actor, std::string_view address, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Caught legal preparation cancelled");
    };
    stopped(); state.validate(content);
    const auto facts = state.actorFacts(actor);
    const auto *computer = state.findComputer(address);
    require(facts && computer && state.findHost(address) && state.worldSchedule);
    const auto selected = content.behavior(caughtLegalTarget);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("caught-legal-v1") && !selected.declaration.stateSchema &&
        exports.size() == 1 && exports.contains("schedule") &&
        exports.at("schedule").arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean} &&
        exports.at("schedule").result == ScriptKind::Nil);
    auto after = state;
    std::vector<CapturedEvent> events;
    bool running = false;
    const auto active = [&] { stopped(); require(running); };
    const auto event = [&](const ScriptValue &value) -> CapturedEvent & {
        active(); const auto i = std::get<std::int64_t>(value);
        require(i >= 0 && std::uint64_t(i) < events.size()); return events[std::size_t(i)];
    };
    const auto insert = [&](const WorldEvent &value) {
        if (value.seizure) after.worldSchedule->insertSeizure(value.kind, value.date, *value.seizure);
        else after.worldSchedule->insertLegal(value.kind, value.date, *value.legal);
    };
    std::vector<ScriptHostFunction> hosts{
        {"event", {ScriptKind::String, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); require(events.size() < 256);
                const auto &kind = std::get<std::string>(args[0]);
                require(kind == "gateway-seizure" || kind == "arrest" || kind == "shot-by-feds");
                SessionText reason{std::string(caughtLegalTarget), std::get<std::string>(args[2]), {{"computer", computer->name}}};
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
                events.push_back({std::move(value)}); return std::int64_t(events.size()-1);
            }},
        {"warning", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                auto &captured = event(args[0]); require(!captured.warned);
                auto warning = captured.value;
                warning.kind = warning.kind == WorldEventKind::GatewaySeizure ? WorldEventKind::GatewaySeizureWarning :
                    warning.kind == WorldEventKind::Arrest ? WorldEventKind::ArrestWarning : WorldEventKind::ShotByFedsWarning;
                if (warning.seizure) warning.seizure->wrappedDate = captured.value.date;
                else warning.legal->wrappedDate = captured.value.date;
                warning.date = date(args[1]); insert(warning); captured.warned = true; return {};
            }},
        {"schedule", {ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                auto &captured = event(args[0]); require(!captured.scheduled);
                insert(captured.value); captured.scheduled = true; return {};
            }}
    };
    try {
        auto instance = content.activate(caughtLegalTarget, std::move(hosts), cancellation);
        running = true;
        const std::array<ScriptValue, 3> args{std::int64_t(computer->security.action), std::int64_t(state.date),
            std::holds_alternative<PlayerActor>(actor)};
        instance->invoke("schedule", args, cancellation);
        running = false; stopped(); after.validate(content); return after;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Caught legal preparation failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Caught legal preparation failed: " + selected.provider);
    }
}
}
