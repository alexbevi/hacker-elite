// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/security_disable.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <utility>

namespace HackerElite {
namespace {
std::pair<std::string_view, std::string_view> behavior(SecurityDisableKind kind) {
    switch (kind) {
    case SecurityDisableKind::Proxy: return {"hacker-elite:tasks.proxy-disable", "proxy-disable-v1"};
    case SecurityDisableKind::Firewall: return {"hacker-elite:tasks.firewall-disable", "firewall-disable-v1"};
    }
    throw std::invalid_argument("Unknown security-disable kind");
}
constexpr std::array outcomes{"progress", "ready", "succeeded", "failed"};
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid Security Disable contract or work");
}
std::string stageName(SecurityDisableStage stage) {
    require(stage == SecurityDisableStage::Analyze || stage == SecurityDisableStage::Disable);
    return stage == SecurityDisableStage::Analyze ? "analyze" : "disable";
}
std::int32_t workValue(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    require(number >= 0 && number <= INT32_MAX);
    return static_cast<std::int32_t>(number);
}
} // namespace
SecurityDisableRule::SecurityDisableRule(const ContentSet &content, SecurityDisableKind kind, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto [target, feature] = behavior(kind);
    _target = target;
    const auto selected = content.behavior(_target);
    _provider = selected.provider;
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](std::string_view name, std::vector<ScriptKind> args, ScriptKind result) {
        const auto found = exports.find(std::string(name));
        return found != exports.end() && found->second.arguments == args && found->second.result == result;
    };
    require(selected.requirements.contains(std::string(feature)) && !selected.declaration.stateSchema &&
            exports.size() == 2 && matches("required", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Integer) &&
            matches("advance", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
                                ScriptKind::Integer, ScriptKind::Number}, ScriptKind::Nil));
}
bool SecurityDisableRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
std::int32_t SecurityDisableRule::required(SecurityDisableStage stage, std::int32_t systems) {
    const auto name = stageName(stage);
    require(systems >= 0 && std::size_t(systems) <= WorldSecurity::maxSystems);
    if (!checkActive()) throw std::runtime_error("Security Disable rule is inactive");
    try {
        auto instance = _content->activate(_target, {}, _cancellation);
        const std::array<ScriptValue, 2> args{name, std::int64_t(systems)};
        const auto result = workValue(instance->invoke("required", args, _cancellation));
        require(checkActive());
        return result;
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Security Disable required-work evaluation failed: " + _provider);
    }
}
std::uint64_t SecurityDisableRule::retirementSecond(SecurityDisableKind kind, SecurityDisableOutcome outcome,
                                                   std::uint32_t completedSecond) {
    require(outcome == SecurityDisableOutcome::Succeeded || outcome == SecurityDisableOutcome::Failed);
    if (!checkActive()) throw std::runtime_error("Security Disable rule is inactive");

    using enum ScriptKind;
    constexpr auto target = "hacker-elite:tasks.security-disable-retirement";
    const auto selected = _content->behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto operation = exports.find("retire_at");
    require(selected.requirements.contains("security-disable-retirement-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && operation != exports.end() &&
            operation->second.arguments == std::vector{String, String, Integer} && operation->second.result == Integer);
    try {
        const std::array<ScriptValue, 3> args{
            std::string(kind == SecurityDisableKind::Proxy ? "proxy" : "firewall"),
            std::string(outcomes[static_cast<std::size_t>(outcome)]), std::int64_t(completedSecond)};
        auto instance = _content->activate(target, {}, _cancellation);
        const auto result = std::get<std::int64_t>(instance->invoke("retire_at", args, _cancellation));
        require(result >= completedSecond && std::uint64_t(result) <= UINT64_MAX / 1000 && checkActive());
        return std::uint64_t(result);
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Security Disable retirement evaluation failed: " + selected.provider);
    }
}

SecurityDisableProgress SecurityDisableRule::advance(const SecurityDisableWork &work,
                                              std::span<const SecuritySystemState> systems) {
    const auto name = stageName(work.stage);
    require(work.required >= 0 && work.completed >= 0 && work.units >= 0 &&
            std::isfinite(work.version) && work.version > 0 && work.version <= 1000 &&
            systems.size() <= WorldSecurity::maxSystems);
    for (const auto &system : systems) require(system.type >= 0 && system.level >= 0);
    if (!checkActive()) throw std::runtime_error("Security Disable rule is inactive");
    try {
        bool running = false;
        std::optional<SecurityDisableProgress> pending;
        std::vector<std::size_t> disabled;
        const auto index = [&](const ScriptValue &value) {
            require(running && !pending);
            const auto result = std::get<std::int64_t>(value);
            require(result >= 0 && std::uint64_t(result) < systems.size());
            return static_cast<std::size_t>(result);
        };
        std::vector<ScriptHostFunction> hosts{
            {"system_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
                require(running && !pending); return std::int64_t(systems.size());
            }},
            {"disable", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto at = index(a[0]);
                require(std::ranges::find(disabled, at) == disabled.end());
                disabled.push_back(at); return {};
            }},
            {"publish", {ScriptKind::Integer, ScriptKind::String, ScriptKind::Boolean}, ScriptKind::Nil,
             [&](std::span<const ScriptValue> a) -> ScriptValue {
                require(running && !pending);
                const auto found = std::ranges::find(outcomes, std::get<std::string>(a[1]));
                require(found != outcomes.end());
                const auto outcome = static_cast<SecurityDisableOutcome>(found - outcomes.begin());
                require(outcome == SecurityDisableOutcome::Progress ||
                    (work.stage == SecurityDisableStage::Analyze ? outcome == SecurityDisableOutcome::Ready :
                        outcome == SecurityDisableOutcome::Succeeded || outcome == SecurityDisableOutcome::Failed));
                pending = SecurityDisableProgress{workValue(a[0]), outcome, std::get<bool>(a[2]), std::move(disabled)};
                return {};
            }}
        };
        const auto system = [&](std::string host, ScriptKind kind, auto read) {
            hosts.push_back({std::move(host), {ScriptKind::Integer}, kind,
                [&, read](std::span<const ScriptValue> a) -> ScriptValue { return read(systems[index(a[0])]); }});
        };
        system("system_type", ScriptKind::Integer, [](const auto &s) -> ScriptValue { return std::int64_t(s.type); });
        system("system_level", ScriptKind::Integer, [](const auto &s) -> ScriptValue { return std::int64_t(s.level); });
        system("system_enabled", ScriptKind::Boolean, [](const auto &s) -> ScriptValue { return s.enabled; });
        system("system_bypassed", ScriptKind::Boolean, [](const auto &s) -> ScriptValue { return s.bypassed; });
        auto instance = _content->activate(_target, std::move(hosts), _cancellation);
        const std::array<ScriptValue, 5> args{name, std::int64_t(work.required), std::int64_t(work.completed),
                                             std::int64_t(work.units), double(work.version)};
        running = true;
        (void)instance->invoke("advance", args, _cancellation);
        require(pending.has_value() && checkActive());
        return std::move(*pending);
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Security Disable progress evaluation failed: " + _provider);
    }
}
} // namespace HackerElite
