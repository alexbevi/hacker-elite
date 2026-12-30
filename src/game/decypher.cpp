// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/decypher.h"
#include "game/world_security.h"
#include "scripts/extended_math.h"
#include <array>
#include <cmath>
#include <iterator>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view behavior = "hacker-elite:tasks.decypher";
constexpr std::string_view monitorBehavior = "hacker-elite:tasks.decypher-monitor";
void require(bool value) {
    if (!value)
        throw std::runtime_error("Invalid Decypher contract or candidate");
}
std::int32_t integer(const ScriptValue &value) {
    const auto result = std::get<std::int64_t>(value);
    require(result >= INT32_MIN && result <= INT32_MAX);
    return static_cast<std::int32_t>(result);
}
} // namespace
DecypherRule::DecypherRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(behavior);
    _provider = selected.provider;
    _readsSystems = selected.requirements.contains("decypher-target-systems-v1");
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](std::string_view name, std::vector<ScriptKind> args) {
        const auto found = exports.find(std::string(name));
        return found != exports.end() && found->second.arguments == args &&
               found->second.result == ScriptKind::Nil;
    };
    require(selected.requirements.contains("decypher-v1") && !selected.declaration.stateSchema &&
            exports.size() == 2 && matches("target", {ScriptKind::Integer, ScriptKind::Boolean}) &&
            matches("advance", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
                                ScriptKind::Number, ScriptKind::Integer}));
}
bool DecypherRule::checkActive() {
    if (_cancellation && _cancellation->load())
        _failed = true;
    return !_failed;
}
DecypherTarget DecypherRule::target(std::int32_t difficulty, std::span<const SecuritySystemState> systems,
                                   SessionRandom random) {
    if (difficulty < 0 || systems.size() > WorldSecurity::maxSystems)
        throw std::invalid_argument("Invalid Decypher target inputs");
    if (!checkActive())
        throw std::runtime_error("Decypher rule is inactive");
    try {
        bool running = false;
        std::optional<DecypherTarget> pending;
        using enum ScriptKind;
        std::vector<ScriptHostFunction> systemHosts{
            {"system_count", {}, Integer, [&](auto) -> ScriptValue {
                require(running && !pending);
                return std::int64_t(systems.size());
            }},
        };
        const auto system = [&](std::string name, ScriptKind kind, auto read) {
            systemHosts.push_back({std::move(name), {Integer}, kind, [&, read](auto args) -> ScriptValue {
                require(running && !pending);
                const auto index = integer(args[0]);
                require(index >= 0 && std::size_t(index) < systems.size());
                return read(systems[index]);
            }});
        };
        system("system_type", Integer, [](const auto &s) { return std::int64_t(s.type); });
        system("system_enabled", Boolean, [](const auto &s) { return s.enabled; });
        system("system_bypassed", Boolean, [](const auto &s) { return s.bypassed; });

        bool monitor;
        {
            auto selectorHosts = _readsSystems ? systemHosts : std::move(systemHosts);
            auto selector = _content->activate(monitorBehavior, std::move(selectorHosts), _cancellation);
            running = true;
            monitor = std::get<bool>(selector->invoke("active", {}, _cancellation));
            running = false;
        }
        ScriptExtendedMath math;
        auto hosts = math.bindings();
        if (_readsSystems)
            hosts.insert(hosts.end(), std::make_move_iterator(systemHosts.begin()),
                         std::make_move_iterator(systemHosts.end()));
        hosts.push_back(math.binary32StoreBinding());
        hosts.push_back(
            {"random31", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
                 require(running && !pending);
                 return std::int64_t(random.draw(0, INT32_MAX));
             }});
        hosts.push_back({"required",
                         {ScriptKind::Integer, ScriptKind::Boolean},
                         ScriptKind::Nil,
                         [&](std::span<const ScriptValue> args) -> ScriptValue {
                             require(running && !pending);
                             pending = DecypherTarget{integer(args[0]), std::get<bool>(args[1]), random};
                             return {};
                         }});
        auto instance = _content->activate(behavior, std::move(hosts), _cancellation);
        const std::array<ScriptValue, 2> args{std::int64_t(difficulty), monitor};
        math.begin();
        running = true;
        (void)instance->invoke("target", args, _cancellation);
        require(pending.has_value() && checkActive());
        return *pending;
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Decypher target evaluation failed: " + _provider);
    }
}
DecypherProgress DecypherRule::advance(const DecypherWork &work) {
    if (work.units < 0 || work.locked > 420 || !std::isfinite(work.version) || work.version <= 0 ||
        work.version > 1000)
        throw std::invalid_argument("Invalid Decypher work extent or version");
    if (!checkActive())
        throw std::runtime_error("Decypher rule is inactive");
    try {
        bool running = false;
        std::optional<DecypherProgress> pending;
        ScriptExtendedMath math;
        auto hosts = math.bindings();
        hosts.push_back(math.binary32StoreBinding());
        hosts.push_back({"publish",
                         {ScriptKind::Integer, ScriptKind::String, ScriptKind::Integer},
                         ScriptKind::Nil,
                         [&](std::span<const ScriptValue> args) -> ScriptValue {
                             require(running && !pending);
                             const auto locked = integer(args[2]);
                             const auto &outcome = std::get<std::string>(args[1]);
                             require(locked >= 0 && locked <= 420 && unsigned(locked) >= work.locked &&
                                     (outcome == "progress" || outcome == "complete"));
                             pending = DecypherProgress{integer(args[0]),
                                                        outcome == "progress" ? DecypherOutcome::Progress
                                                                              : DecypherOutcome::Complete,
                                                        unsigned(locked)};
                             return {};
                         }});
        auto instance = _content->activate(behavior, std::move(hosts), _cancellation);
        const std::array<ScriptValue, 5> args{std::int64_t(work.required), std::int64_t(work.completed),
                                              std::int64_t(work.units), double(work.version),
                                              std::int64_t(work.locked)};
        math.begin();
        running = true;
        (void)instance->invoke("advance", args, _cancellation);
        require(pending.has_value() && checkActive());
        return *pending;
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Decypher progress evaluation failed: " + _provider);
    }
}
} // namespace HackerElite
