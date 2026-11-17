// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/password_breaker.h"
#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view behavior = "org.hackerelite.base:tasks.password-breaker";
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid password breaker contract or outcome");
}
std::int32_t integer(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= INT32_MIN && n <= INT32_MAX);
    return static_cast<std::int32_t>(n);
}
void secretInput(std::string_view secret) {
    if (secret.size() > PasswordBreakerRule::maxSecretBytes || secret.find('\0') != secret.npos)
        throw std::invalid_argument("Password breaker requires a bounded secret");
    try {
        (void)nlohmann::json(secret).dump();
    } catch (const nlohmann::json::exception &) {
        throw std::invalid_argument("Password breaker secret requires UTF-8");
    }
}
void progressInput(const PasswordBreakerProgress &p, std::size_t length) {
    if (p.locked < 0 || p.locked > int(PasswordBreakerRule::maxSecretBytes) || p.guess.size() != length ||
        p.guess.find('\0') != p.guess.npos)
        throw std::invalid_argument("Invalid password breaker state extent");
}
} // namespace
PasswordBreakerRule::PasswordBreakerRule(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(behavior);
    const auto target = selected.declaration.exports.find("target"),
               advance = selected.declaration.exports.find("advance"), password = selected.declaration.exports.find("password");
    require(selected.requirements.contains("password-breaker-v2") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 3 && target != selected.declaration.exports.end() &&
            advance != selected.declaration.exports.end() &&
            target->second.arguments ==
                std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer} &&
            target->second.result == ScriptKind::Nil &&
            advance->second.arguments == std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
                                                     ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String,
                                                     ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean} &&
            advance->second.result == ScriptKind::Nil && password != selected.declaration.exports.end() &&
            password->second.arguments == std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer} &&
            password->second.result == ScriptKind::Nil);
    auto hosts = _math.bindings();
    hosts.push_back(_math.binary32StoreBinding());
    hosts.push_back({"random31", {}, ScriptKind::Integer, [this](std::span<const ScriptValue>) -> ScriptValue {
                         require(_invoking && _random.has_value());
                         return std::int64_t(_random->draw(0, INT32_MAX));
                     }});
    hosts.push_back({"publish",
                     {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
                      ScriptKind::String, ScriptKind::String, ScriptKind::Integer},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> a) -> ScriptValue {
                         require(_invoking && !_pending);
                         PasswordBreakerProgress next{integer(a[0]), integer(a[1]), integer(a[2]), integer(a[3]),
                                                      std::get<std::string>(a[4])};
                         progressInput(next, _length);
                         constexpr std::array names{"active", "idle", "complete", "retired"};
                         const auto &status = std::get<std::string>(a[5]);
                         const auto found = std::ranges::find(names, status);
                         const auto events = integer(a[6]);
                         require(found != names.end() && events >= 0 && events <= int(maxSecretBytes));
                         _status = static_cast<PasswordBreakerStatus>(found - names.begin());
                         _events = static_cast<unsigned>(events);
                         _pending = std::move(next);
                         return {};
                     }});
    _instance = content.activate(behavior, std::move(hosts), _cancellation);
}
void PasswordBreakerRule::fail() noexcept {
    _failed = true;
    _invoking = false;
    _pending.reset();
    _random.reset();
    _math.end();
    if (_instance) _instance->cancel();
}
bool PasswordBreakerRule::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
PasswordBreakerEvaluation PasswordBreakerRule::invoke(std::string_view operation,
                                                      std::span<const ScriptValue> arguments, std::size_t length,
                                                      SessionRandom random) {
    if (!checkActive()) throw std::runtime_error("Password breaker rule is inactive");
    try {
        require(!_invoking);
        _length = length;
        _pending.reset();
        _random = random;
        _events = 0;
        _invoking = true;
        _math.begin();
        (void)_instance->invoke(operation, arguments, _cancellation);
        require(_pending.has_value() && checkActive());
        PasswordBreakerEvaluation next{std::move(*_pending), *_random, _status, _events};
        _invoking = false;
        _pending.reset();
        _random.reset();
        _math.end();
        return next;
    } catch (...) {
        fail();
        // Provider errors may contain the target's secret or its raw guess bytes.
        throw std::runtime_error("Password breaker evaluation failed: " + _instance->provider());
    }
}
PasswordBreakerEvaluation PasswordBreakerRule::target(std::string_view secret, std::int32_t difficulty,
                                                      std::int32_t security, std::int32_t locked,
                                                      SessionRandom random) {
    secretInput(secret);
    if (secret.empty() || security < 0 || locked < 0 || locked > int(maxSecretBytes))
        throw std::invalid_argument("Invalid password breaker target input");
    const std::array<ScriptValue, 4> arguments{std::string(secret), std::int64_t(difficulty), std::int64_t(security),
                                               std::int64_t(locked)};
    return invoke("target", arguments, secret.size(), random);
}
PasswordBreakerEvaluation PasswordBreakerRule::password(std::string_view secret, std::int32_t difficulty,
                                                        std::int32_t locked, SessionRandom random) {
    secretInput(secret);
    if (locked < 0 || locked > int(maxSecretBytes))
        throw std::invalid_argument("Invalid password-only breaker target input");
    const std::array<ScriptValue, 3> arguments{std::string(secret), std::int64_t(difficulty), std::int64_t(locked)};
    return invoke("password", arguments, secret.size(), random);
}
PasswordBreakerEvaluation PasswordBreakerRule::advance(std::string_view secret, const PasswordBreakerProgress &current,
                                                       PasswordBreakerWork work, SessionRandom random) {
    secretInput(secret);
    progressInput(current, secret.size());
    if (work.units < 0) throw std::invalid_argument("Password breaker work exceeds its supported range");
    PasswordBreakerEvaluation result{current, random, PasswordBreakerStatus::Active, 0};
    do {
        const auto count = std::min(work.units, workQuantum);
        const auto &p = result.progress;
        const std::array<ScriptValue, 9> arguments{std::string(secret),       std::int64_t(p.nominal),
                                                   std::int64_t(p.threshold), std::int64_t(p.counter),
                                                   std::int64_t(p.locked),    p.guess,
                                                   std::int64_t(count),       work.visible,
                                                   work.targetAlive};
        auto next = invoke("advance", arguments, secret.size(), result.random);
        if (next.lockedEvents > maxSecretBytes - result.lockedEvents) {
            fail();
            throw std::runtime_error("Password breaker character-event limit exceeded: " + _instance->provider());
        }
        next.lockedEvents += result.lockedEvents;
        result = std::move(next);
        work.units -= count;
        if (result.status != PasswordBreakerStatus::Active) break;
    } while (work.units);
    return result;
}
} // namespace HackerElite
