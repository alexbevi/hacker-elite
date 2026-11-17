// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_security.h"
#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view behavior = "org.hackerelite.base:world.security";
void require(bool condition) {
    if (!condition) throw std::runtime_error("Invalid security contract or outcome");
}
std::int32_t integer(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= INT32_MIN && n <= INT32_MAX);
    return static_cast<std::int32_t>(n);
}
std::uint32_t date(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= 0 && n <= UINT32_MAX);
    return static_cast<std::uint32_t>(n);
}
bool text(std::string_view value, std::size_t limit) {
    if (value.size() > limit || value.find('\0') != value.npos) return false;
    try {
        (void)nlohmann::json(value).dump();
        return true;
    } catch (const nlohmann::json::exception &) {
        return false;
    }
}
void computerInput(const SecurityComputer &computer) {
    require(computer.type >= 0 && computer.action >= 0 && computer.action <= 31 &&
            computer.systems.size() <= WorldSecurity::maxSystems);
    for (const auto &system : computer.systems)
        require(system.type >= 0 && system.level >= 0);
}
void stateInput(const SecurityState &state, const SecurityContext &context) {
    require(state.cursor >= 0 && std::size_t(state.cursor) < context.accounts.size() && state.monitor >= 0 &&
            state.monitor <= 2 && state.index >= 0 &&
            std::size_t(state.index) < std::max<std::size_t>(1, context.computer.systems.size()));
    if (state.monitor == 2) require(state.flagged >= 0 && std::size_t(state.flagged) < context.computer.systems.size());
    else require(state.flagged == -1);
}
} // namespace
WorldSecurity::WorldSecurity(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(behavior);
    const auto describe = selected.declaration.exports.find("describe"),
               evaluate = selected.declaration.exports.find("evaluate"),
               caught = selected.declaration.exports.find("caught"), idle = selected.declaration.exports.find("idle"),
               fileTarget = selected.declaration.exports.find("file_target_allowed"),
               logTarget = selected.declaration.exports.find("log_target_allowed");
    require(selected.requirements.contains("world-security-v9") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 6 && describe != selected.declaration.exports.end() &&
            logTarget != selected.declaration.exports.end() && logTarget->second.arguments.empty() &&
            logTarget->second.result == ScriptKind::Boolean &&
            fileTarget != selected.declaration.exports.end() && fileTarget->second.arguments.empty() &&
            fileTarget->second.result == ScriptKind::Boolean && idle != selected.declaration.exports.end() &&
            idle->second.result == ScriptKind::Integer &&
            idle->second.arguments == std::vector(2, ScriptKind::Integer) &&
            caught != selected.declaration.exports.end() && caught->second.result == ScriptKind::Nil &&
            caught->second.arguments == std::vector(4, ScriptKind::Integer) &&
            evaluate != selected.declaration.exports.end() &&
            describe->second.arguments == std::vector{ScriptKind::String, ScriptKind::String} &&
            describe->second.result == ScriptKind::Nil && evaluate->second.result == ScriptKind::Nil &&
            evaluate->second.arguments == std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::String,
                                                      ScriptKind::Boolean, ScriptKind::Integer, ScriptKind::Integer,
                                                      ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
                                                      ScriptKind::Integer, ScriptKind::Integer});
    auto hosts = _math.bindings();
    hosts.push_back(_math.binary32StoreBinding());
    hosts.push_back({"has_computer", {}, ScriptKind::Boolean, [this](std::span<const ScriptValue>) -> ScriptValue {
        require(_phase == Phase::Describe);
        return _context != nullptr;
    }});
    hosts.push_back({"initialized_known", {}, ScriptKind::Boolean, [this](auto) -> ScriptValue {
        require(_phase == Phase::Describe); return _initialized.known;
    }});
    hosts.push_back({"computer_role", {}, ScriptKind::String, [this](auto) -> ScriptValue {
        require(_phase == Phase::Describe); return std::string(_initialized.role);
    }});
    hosts.push_back({"computer",
                     {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> a) -> ScriptValue {
                         require(_phase == Phase::Describe && !_described);
                         _computer = SecurityComputer{integer(a[0]), integer(a[1]), integer(a[2]), {}};
                         computerInput(*_computer);
                         _described = true;
                         return {};
                     }});
    hosts.push_back({"unavailable", {}, ScriptKind::Nil, [this](std::span<const ScriptValue>) -> ScriptValue {
                         require(_phase == Phase::Describe && !_described);
                         _described = true;
                         return {};
                     }});
    hosts.push_back({"system",
                     {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> a) -> ScriptValue {
                         require(_phase == Phase::Describe && _computer && _computer->systems.size() < maxSystems);
                         const SecuritySystemState system{integer(a[0]), integer(a[1]), std::get<bool>(a[2]),
                                                          std::get<bool>(a[3])};
                         require(system.type >= 0 && system.level >= 0);
                         _computer->systems.push_back(system);
                         return {};
                     }});
    const auto scalar = [&](std::string name, auto read) {
        hosts.push_back(
            {std::move(name), {}, ScriptKind::Integer, [this, read](std::span<const ScriptValue>) -> ScriptValue {
                 require((_phase == Phase::Describe || _phase == Phase::Evaluate || _phase == Phase::TargetPermission) && _context);
                 return std::int64_t(read(*_context));
             }});
    };
    scalar("computer_type", [](const SecurityContext &c) { return c.computer.type; });
    scalar("trace_speed", [](const SecurityContext &c) { return c.computer.speed; });
    scalar("trace_action", [](const SecurityContext &c) { return c.computer.action; });
    scalar("system_count", [](const SecurityContext &c) { return c.computer.systems.size(); });
    hosts.push_back({"route_size", {}, ScriptKind::Integer, [this](std::span<const ScriptValue>) -> ScriptValue {
                         require(_phase == Phase::Evaluate && _context);
                         return std::int64_t(_context->accounts.size());
                     }});
    hosts.push_back(
        {"account", {ScriptKind::Integer}, ScriptKind::Integer, [this](std::span<const ScriptValue> a) -> ScriptValue {
             require(_phase == Phase::Evaluate && _context);
             const auto index = integer(a[0]);
             require(index >= 0 && std::size_t(index) < _context->accounts.size());
             return std::int64_t(_context->accounts[index]);
         }});
    const auto system = [&](std::string name, ScriptKind kind, auto read) {
        hosts.push_back(
            {std::move(name), {ScriptKind::Integer}, kind, [this, read](std::span<const ScriptValue> a) -> ScriptValue {
                 require((_phase == Phase::Describe || _phase == Phase::Evaluate || _phase == Phase::TargetPermission) && _context);
                 const auto index = integer(a[0]);
                 require(index >= 0 && std::size_t(index) < _context->computer.systems.size());
                 return read(_context->computer.systems[index]);
             }});
    };
    system("system_type", ScriptKind::Integer,
           [](const SecuritySystemState &s) -> ScriptValue { return std::int64_t(s.type); });
    system("system_level", ScriptKind::Integer,
           [](const SecuritySystemState &s) -> ScriptValue { return std::int64_t(s.level); });
    system("system_enabled", ScriptKind::Boolean,
           [](const SecuritySystemState &s) -> ScriptValue { return s.enabled; });
    system("system_bypassed", ScriptKind::Boolean,
           [](const SecuritySystemState &s) -> ScriptValue { return s.bypassed; });
    hosts.push_back({"random31", {}, ScriptKind::Integer, [this](std::span<const ScriptValue>) -> ScriptValue {
                         require(_phase == Phase::Evaluate && _random);
                         return std::int64_t(_random->draw(0, INT32_MAX));
                     }});
    hosts.push_back(
        {"publish",
         {ScriptKind::Boolean, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
          ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Integer},
         ScriptKind::Nil,
         [this](std::span<const ScriptValue> a) -> ScriptValue {
             require(_phase == Phase::Evaluate && !_pending && _context && _random);
             SecurityState state{std::get<bool>(a[0]), integer(a[1]), date(a[2]),    integer(a[3]),
                                 integer(a[4]),        date(a[5]),    integer(a[6]), date(a[7])};
             stateInput(state, *_context);
             const auto caught = std::get<bool>(a[8]);
             const auto remaining = integer(a[9]);
             require(remaining >= 0 &&
                     (!caught || (state.tracing && std::size_t(state.cursor) == _context->accounts.size() - 1)));
             _pending = SecurityEvaluation{state, *_random, caught, remaining};
             return {};
         }});
    hosts.push_back({"caught",
                     {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> a) -> ScriptValue {
                         require(_phase == Phase::Caught && !_caught);
                         const RecentHacks counters{integer(a[0]), integer(a[1]), integer(a[2])};
                         require(counters.recent >= 0 && counters.currentPeriod >= 0 && counters.previousPeriod >= 0);
                         constexpr std::array outcomes{"none", "disconnect", "unsupported"};
                         const auto found = std::ranges::find(outcomes, std::get<std::string>(a[3]));
                         require(found != outcomes.end());
                         _caught = SecurityCaughtEvaluation{
                             counters, static_cast<SecurityCaughtOutcome>(found - outcomes.begin())};
                         return {};
                     }});
    _instance = content.activate(behavior, std::move(hosts), _cancellation);
}
void WorldSecurity::fail() noexcept {
    _failed = true;
    _phase = Phase::Idle;
    _context = nullptr;
    _initialized = {};
    _computer.reset();
    _pending.reset();
    _caught.reset();
    _random.reset();
    _math.end();
    if (_instance) _instance->cancel();
}
void WorldSecurity::cancel() noexcept { fail(); }
bool WorldSecurity::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
std::optional<SecurityComputer> WorldSecurity::describe(std::string_view address, std::string_view bank,
                                                       const SecurityComputer *facts, InitializedSecurityFacts initialized) {
    if (address.empty() || !text(address, 23) || !text(bank, 23) || !text(initialized.role, 31) ||
        (!initialized.role.empty() && (!initialized.known || !facts)))
        throw std::invalid_argument("Invalid security host input");
    if (!checkActive()) throw std::runtime_error("Security rule is inactive");
    SecurityContext context{};
    if (facts) {
        computerInput(*facts);
        for (const auto &system : facts->systems) require(!system.bypassed);
        context.computer = *facts;
    }
    try {
        require(_phase == Phase::Idle);
        _computer.reset();
        _described = false;
        _context = facts ? &context : nullptr;
        _initialized = initialized;
        _phase = Phase::Describe;
        const std::array<ScriptValue, 2> arguments{std::string(address), std::string(bank)};
        (void)_instance->invoke("describe", arguments, _cancellation);
        require(_described && checkActive());
        _context = nullptr;
        _initialized = {};
        _phase = Phase::Idle;
        return std::exchange(_computer, {});
    } catch (...) {
        fail();
        throw std::runtime_error("Security description failed: " + _instance->provider());
    }
}
SecurityEvaluation WorldSecurity::evaluate(SecurityEvent event, const SecurityContext &context,
                                           const SecurityState &current, SessionRandom random) {
    constexpr std::array names{"connect", "password-target", "login", "update", "end-trace", "disconnect", "trace-request", "systems-changed", "log-target"};
    const auto index = static_cast<unsigned>(event);
    const bool localChange = context.accounts.size() == 1 &&
        (event == SecurityEvent::TraceRequest || event == SecurityEvent::SystemsChanged);
    if (index >= names.size() || (context.accounts.size() < 2 && !localChange) || context.accounts.size() > maxRoute ||
        !text(context.loginName, 127) || std::ranges::any_of(context.accounts, [](auto value) { return value < -1; }))
        throw std::invalid_argument("Invalid security evaluation input");
    computerInput(context.computer);
    stateInput(current, context);
    if (!checkActive()) throw std::runtime_error("Security rule is inactive");
    try {
        require(_phase == Phase::Idle);
        _context = &context;
        _pending.reset();
        _random = random;
        _phase = Phase::Evaluate;
        _math.begin();
        const std::array<ScriptValue, 11> arguments{std::string(names[index]),
                                                    std::int64_t(context.now),
                                                    context.loginName,
                                                    current.tracing,
                                                    std::int64_t(current.cursor),
                                                    std::int64_t(current.deadline),
                                                    std::int64_t(current.monitor),
                                                    std::int64_t(current.index),
                                                    std::int64_t(current.monitorDeadline),
                                                    std::int64_t(current.flagged),
                                                    std::int64_t(current.nextUpdate)};
        (void)_instance->invoke("evaluate", arguments, _cancellation);
        require(_pending && checkActive());
        // Capture the final draw cursor, including draws after publish. Outcomes
        // and RNG are one candidate; hosts never mutate the caller's generator.
        _pending->random = *_random;
        auto result = std::move(*_pending);
        _pending.reset();
        _random.reset();
        _context = nullptr;
        _phase = Phase::Idle;
        _math.end();
        return result;
    } catch (...) {
        fail();
        throw std::runtime_error("Security evaluation failed: " + _instance->provider());
    }
}
SecurityCaughtEvaluation WorldSecurity::caught(std::int32_t action, RecentHacks current) {
    if (action < 0 || action > 31 || current.recent < 0 || current.currentPeriod < 0 || current.previousPeriod < 0)
        throw std::invalid_argument("Invalid caught-hack input");
    if (!checkActive()) throw std::runtime_error("Security rule is inactive");
    try {
        require(_phase == Phase::Idle);
        _caught.reset();
        _phase = Phase::Caught;
        const std::array<ScriptValue, 4> arguments{std::int64_t(action), std::int64_t(current.recent),
                                                   std::int64_t(current.currentPeriod),
                                                   std::int64_t(current.previousPeriod)};
        (void)_instance->invoke("caught", arguments, _cancellation);
        require(_caught && checkActive());
        auto result = *_caught;
        _caught.reset();
        _phase = Phase::Idle;
        return result;
    } catch (...) {
        fail();
        throw std::runtime_error("Caught-hack evaluation failed: " + _instance->provider());
    }
}
std::uint32_t WorldSecurity::idle(std::uint32_t now, std::uint32_t nextUpdate) {
    if (!checkActive()) throw std::runtime_error("Security rule is inactive");
    try {
        require(_phase == Phase::Idle);
        const std::array<ScriptValue, 2> arguments{std::int64_t(now), std::int64_t(nextUpdate)};
        const auto result = _instance->invoke("idle", arguments, _cancellation);
        require(checkActive());
        return date(result);
    } catch (...) {
        fail();
        throw std::runtime_error("Security idle update failed: " + _instance->provider());
    }
}
bool WorldSecurity::fileTargetAllowed(const SecurityComputer &computer) {
    return targetAllowed(computer,"file_target_allowed");
}
bool WorldSecurity::logTargetAllowed(const SecurityComputer &computer) {
    return targetAllowed(computer,"log_target_allowed");
}
bool WorldSecurity::targetAllowed(const SecurityComputer &computer, std::string_view operation) {
    computerInput(computer);
    if (!checkActive()) throw std::runtime_error("Security rule is inactive");
    const SecurityContext context{computer, {}, 0, {}};
    try {
        require(_phase == Phase::Idle);
        _context = &context;
        _phase = Phase::TargetPermission;
        const auto result = _instance->invoke(operation, {}, _cancellation);
        require(checkActive());
        _context = nullptr;
        _phase = Phase::Idle;
        return std::get<bool>(result);
    } catch (...) {
        fail();
        throw std::runtime_error("Target permission failed: " + _instance->provider());
    }
}
} // namespace HackerElite
