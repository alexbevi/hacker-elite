// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/gateway_seizure.h"
#include <algorithm>
#include <array>
#include <tuple>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid gateway-seizure contract or candidate");
}
std::int32_t integer(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= INT32_MIN && n <= INT32_MAX); return std::int32_t(n);
}
}
std::int32_t applyGatewayWarningProximity(const ContentSet &content, std::int32_t proximity, std::int32_t increment,
                                         ScriptCancellation cancellation) {
    constexpr auto target = "hacker-elite:world.gateway-warning-proximity";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto apply = exports.find("apply");
    using enum ScriptKind;
    require(selected.requirements.contains("gateway-warning-proximity-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && apply != exports.end() &&
            apply->second.arguments == std::vector{Integer, Integer} && apply->second.result == Integer);
    const std::array<ScriptValue, 2> args{std::int64_t(proximity), std::int64_t(increment)};
    auto rule = content.activate(target, {}, cancellation);
    return integer(rule->invoke("apply", args, std::move(cancellation)));
}

GatewaySeizureRule::GatewaySeizureRule(const ContentSet &content, std::string_view target, ScriptCancellation cancellation)
    : _content(&content), _target(target), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(_target);
    _provider = selected.provider;
    require(selected.requirements.contains("gateway-seizure-v2") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 2);
    for (const auto &[name, args, kind] : std::array{
        std::tuple{"warning", std::vector{ScriptKind::Integer}, ScriptKind::Integer},
        std::tuple{"resolve", std::vector<ScriptKind>{}, ScriptKind::Nil}}) {
        const auto entry = selected.declaration.exports.find(name);
        require(entry != selected.declaration.exports.end() && entry->second.arguments == args && entry->second.result == kind);
    }
}
bool GatewaySeizureRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
void GatewaySeizureRule::active() { require(_running && checkActive()); }
void GatewaySeizureRule::result(bool valid) {
    if (valid) return;
    _failed = true; throw std::runtime_error("Gateway seizure policy returned an invalid result: " + _provider);
}
std::vector<ScriptHostFunction> GatewaySeizureRule::observations(const GatewaySeizureFacts &facts) {
    return {
        {"is_player", {}, ScriptKind::Boolean, [this, &facts](std::span<const ScriptValue>) -> ScriptValue {
            active(); return facts.player;
        }},
        {"captured_id", {}, ScriptKind::Integer, [this, &facts](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(facts.capturedId);
        }},
        {"current_id_known", {}, ScriptKind::Boolean, [this, &facts](std::span<const ScriptValue>) -> ScriptValue {
            active(); return facts.currentId.has_value();
        }},
        {"current_id", {}, ScriptKind::Integer, [this, &facts](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(facts.currentId.has_value()); return std::int64_t(*facts.currentId);
        }}
    };
}
ScriptValue GatewaySeizureRule::invoke(std::string_view operation, std::span<const ScriptValue> arguments,
                                     std::vector<ScriptHostFunction> hosts) {
    require(!_running && checkActive());
    try {
        auto instance = _content->activate(_target, std::move(hosts), _cancellation);
        _running = true;
        auto value = instance->invoke(operation, arguments, _cancellation);
        _running = false; require(checkActive()); return value;
    } catch (const ScriptError &error) {
        _running = false; _failed = true;
        throw ScriptError(error.reason, "Gateway seizure policy failed: " + _provider);
    } catch (...) {
        _running = false; _failed = true;
        throw std::runtime_error("Gateway seizure policy failed: " + _provider);
    }
}
std::int32_t GatewaySeizureRule::warning(const GatewaySeizureFacts &facts, std::int32_t proximity) {
    const std::array<ScriptValue, 1> args{std::int64_t(proximity)};
    const auto value = std::get<std::int64_t>(invoke("warning", args, observations(facts)));
    result(value >= INT32_MIN && value <= INT32_MAX); return std::int32_t(value);
}
GatewaySeizureOutcome GatewaySeizureRule::resolve(const GatewaySeizureFacts &facts) {
    auto hosts = observations(facts);
    std::optional<GatewaySeizureOutcome> outcome;
    hosts.push_back({"outcome", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
        [&](std::span<const ScriptValue> args) -> ScriptValue {
            active(); require(!outcome);
            const auto &name = std::get<std::string>(args[0]);
            const auto uplink = integer(args[1]), neuro = integer(args[2]);
            require(name == "none" || name == "escape" || name == "disavow");
            require(name != "none" || (uplink == 0 && neuro == 0));
            require(facts.player || name == "none");
            outcome = {name == "none" ? GatewaySeizureKind::None :
                name == "escape" ? GatewaySeizureKind::Escaped : GatewaySeizureKind::Disavowed, uplink, neuro};
            return {};
        }});
    (void)invoke("resolve", {}, std::move(hosts)); result(outcome.has_value()); return *outcome;
}
} // namespace HackerElite
