// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/player_runtime.h"
#include <array>
#include <set>

namespace HackerElite {
namespace {
constexpr std::string_view behavior = "org.hackerelite.base:world.player-runtime";
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid player runtime contract or candidate");
}
std::int32_t integer(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= INT32_MIN && n <= INT32_MAX);
    return std::int32_t(n);
}
std::optional<std::int32_t> observation(const SessionState &state, std::string_view name) {
    if (name == "instance_id") return state.gateway.instanceId;
    if (name == "proximity") return state.gateway.proximity;
    if (name == "definition_value") return state.gateway.definitionValue;
    require(name == "lives_ruined" || name == "systems_destroyed" || name == "special_missions");
    if (!state.progress) return {};
    if (name == "lives_ruined") return state.progress->livesRuined;
    if (name == "systems_destroyed") return state.progress->systemsDestroyed;
    return state.progress->legacySpecialMask();
}
}
SessionState preparePlayerRuntime(const ContentSet &content, const SessionState &state, bool newSession,
                                 const GatewayValueSource &source, ScriptCancellation cancellation) {
    state.validate(content);
    const auto selected = content.behavior(behavior);
    require(selected.requirements.contains("player-runtime-v1") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 1);
    const auto entry = selected.declaration.exports.find("prepare");
    require(entry != selected.declaration.exports.end() && entry->second.arguments == std::vector{ScriptKind::Boolean} &&
            entry->second.result == ScriptKind::Nil);
    auto after = state;
    const bool extendedObjectives = selected.requirements.contains("special-objectives-v1");
    bool running = false, progressWritten = false;
    std::optional<std::int32_t> sourceValue;
    std::set<std::string> written;
    const auto active = [&] {
        require(running);
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Player runtime preparation cancelled");
    };
    std::vector<ScriptHostFunction> hosts{
        {"known", {ScriptKind::String}, ScriptKind::Boolean, [&](std::span<const ScriptValue> args) -> ScriptValue {
            active(); const auto &name = std::get<std::string>(args[0]);
            if (name == "progress") return state.progress.has_value();
            return observation(state, name).has_value();
        }},
        {"value", {ScriptKind::String}, ScriptKind::Integer, [&](std::span<const ScriptValue> args) -> ScriptValue {
            active(); const auto value = observation(state, std::get<std::string>(args[0]));
            require(value.has_value()); return std::int64_t(*value);
        }},
        {"definition_key", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return state.gateway.definition;
        }},
        {"definition_available", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return bool(source);
        }},
        {"definition_value", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(bool(source));
            if (!sourceValue) sourceValue = source(state.gateway.definition);
            return std::int64_t(*sourceValue);
        }},
        {"set", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); const auto &name = std::get<std::string>(args[0]);
                const auto value = integer(args[1]);
                require(written.emplace(name).second);
                if (name == "instance_id") after.gateway.instanceId = value;
                else if (name == "proximity") after.gateway.proximity = value;
                else { require(name == "definition_value"); after.gateway.definitionValue = value; }
                return {};
            }},
        {"progress", std::vector(3, ScriptKind::Integer), ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); require(!progressWritten); progressWritten = true;
                auto progress = SessionProgress{integer(args[0]), integer(args[1]), integer(args[2])};
                if (state.progress) {
                    const auto &objectives = state.progress->completedObjectives;
                    progress.completedObjectives.insert(objectives.lower_bound(32), objectives.end());
                }
                after.progress = std::move(progress);
                return {};
            }}
    };
    if (extendedObjectives) {
        hosts.push_back({"progress_counters", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); require(!progressWritten); progressWritten = true;
                if (!after.progress) after.progress.emplace();
                after.progress->livesRuined = integer(args[0]);
                after.progress->systemsDestroyed = integer(args[1]);
                return {};
            }});
    }
    try {
        auto instance = content.activate(behavior, std::move(hosts), cancellation);
        running = true;
        const std::array<ScriptValue, 1> args{newSession};
        (void)instance->invoke("prepare", args, cancellation);
        active(); after.validate(content);
        return after;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Player runtime policy failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Player runtime policy failed: " + selected.provider);
    }
}
} // namespace HackerElite
