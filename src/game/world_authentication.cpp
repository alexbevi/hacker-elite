// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_authentication.h"
#include <array>
#include <limits>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:world.authentication";
bool text(std::string_view value, std::size_t limit) {
    if (value.size() > limit || value.find('\0') != value.npos) return false;
    try {
        (void)nlohmann::json(value).dump();
        return true;
    } catch (const nlohmann::json::exception &) {
        return false;
    }
}
} // namespace
std::string_view remoteOperationName(RemoteOperation operation) {
    constexpr std::array names{"news.read",        "missions.list", "software.purchase", "hardware.purchase",
                               "gateway.exchange", "rankings.read", "help.read",         "host.admin",
                               "files.list",       "logs.read",     "console.open"};
    const auto index = static_cast<unsigned>(operation);
    if (index >= names.size()) throw std::invalid_argument("Unknown remote operation");
    return names[index];
}
WorldAuthentication::WorldAuthentication(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(target);
    const auto login = selected.declaration.exports.find("authenticate");
    const auto permission = selected.declaration.exports.find("permits");
    const auto credential = selected.declaration.exports.find("credential");
    if (!selected.requirements.contains("world-authentication-v2") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 3 || login == selected.declaration.exports.end() ||
        permission == selected.declaration.exports.end() ||
        login->second.arguments != std::vector(5, ScriptKind::String) || login->second.result != ScriptKind::Nil ||
        permission->second.arguments !=
            std::vector{ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::String} ||
        permission->second.result != ScriptKind::Boolean || credential == selected.declaration.exports.end() ||
        credential->second.arguments != std::vector(4, ScriptKind::String) ||
        credential->second.result != ScriptKind::Nil)
        throw std::runtime_error(
            "Authentication requires world-authentication-v2 with authenticate, permits and credential");
    std::vector<ScriptHostFunction> hosts;
    hosts.push_back({"grant",
                     {ScriptKind::String, ScriptKind::Integer},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         const auto &name = std::get<std::string>(values[0]);
                         const auto security = std::get<std::int64_t>(values[1]);
                         if (_phase != Phase::Authenticate || _emitted || name.empty() || !text(name, 127) ||
                             security < 0 || security > std::numeric_limits<std::int32_t>::max())
                             throw std::runtime_error("Invalid authentication outcome");
                         _pending = RemotePrincipal{name, static_cast<std::int32_t>(security)};
                         _emitted = true;
                         return {};
                     }});
    hosts.push_back({"deny", {}, ScriptKind::Nil, [this](std::span<const ScriptValue>) -> ScriptValue {
                         if (_phase == Phase::Idle || _emitted)
                             throw std::runtime_error("Invalid authentication outcome");
                         _pending.reset();
                         _credential.reset();
                         _emitted = true;
                         return {};
                     }});
    hosts.push_back({"credential",
                     {ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         const auto &name = std::get<std::string>(values[0]), &code = std::get<std::string>(values[1]);
                         const auto security = std::get<std::int64_t>(values[2]),
                                    difficulty = std::get<std::int64_t>(values[3]);
                         if (_phase != Phase::Credential || _emitted || name.empty() || !text(name, 127) ||
                             code.empty() || !text(code, 63) || security < 0 || security > INT32_MAX ||
                             difficulty < INT32_MIN || difficulty > INT32_MAX)
                             throw std::runtime_error("Invalid credential outcome");
                         _credential = RemoteCredential{name, code, static_cast<std::int32_t>(security),
                                                        static_cast<std::int32_t>(difficulty)};
                         _emitted = true;
                         return {};
                     }});
    _instance = content.activate(target, std::move(hosts), _cancellation);
}
bool WorldAuthentication::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
void WorldAuthentication::fail() {
    _failed = true;
    _phase = Phase::Idle;
    _pending.reset();
    _credential.reset();
    if (_instance) _instance->cancel();
}
std::optional<RemotePrincipal> WorldAuthentication::authenticate(std::string_view address, std::string_view name,
                                                                 std::string_view code, std::string_view registeredName,
                                                                 std::string_view registeredCode) {
    if (address.empty() || !text(address, 23) || !text(name, 65536) || !text(code, 65536) ||
        !text(registeredName, 65536) || !text(registeredCode, 65536))
        throw std::invalid_argument("Invalid authentication input");
    if (!checkActive()) throw std::runtime_error("Authentication policy is inactive");
    try {
        const std::array<ScriptValue, 5> arguments{std::string(address), std::string(name), std::string(code),
                                                   std::string(registeredName), std::string(registeredCode)};
        _pending.reset();
        _emitted = false;
        _phase = Phase::Authenticate;
        (void)_instance->invoke("authenticate", arguments, _cancellation);
        _phase = Phase::Idle;
        if (!_emitted || !checkActive()) throw std::runtime_error("Missing or cancelled authentication outcome");
        return std::exchange(_pending, {});
    } catch (...) {
        fail();
        // A provider can include entered credentials in its exception text.
        throw std::runtime_error("Authentication policy evaluation failed: " + _instance->provider());
    }
}
std::optional<RemoteCredential> WorldAuthentication::credential(std::string_view address, std::string_view name,
                                                                std::string_view registeredName,
                                                                std::string_view registeredCode) {
    if (address.empty() || !text(address, 23) || !text(name, 127) || !text(registeredName, 65536) ||
        !text(registeredCode, 65536))
        throw std::invalid_argument("Invalid credential input");
    if (!checkActive()) throw std::runtime_error("Authentication policy is inactive");
    try {
        const std::array<ScriptValue, 4> arguments{std::string(address), std::string(name), std::string(registeredName),
                                                   std::string(registeredCode)};
        _credential.reset();
        _emitted = false;
        _phase = Phase::Credential;
        (void)_instance->invoke("credential", arguments, _cancellation);
        _phase = Phase::Idle;
        if (!_emitted || !checkActive()) throw std::runtime_error("Missing or cancelled credential outcome");
        return std::exchange(_credential, {});
    } catch (...) {
        fail();
        throw std::runtime_error("Credential policy evaluation failed: " + _instance->provider());
    }
}
bool WorldAuthentication::permits(std::string_view address, const RemotePrincipal &principal,
                                  RemoteOperation operation) {
    const auto name = remoteOperationName(operation);
    if (address.empty() || !text(address, 23) || principal.name.empty() || !text(principal.name, 127) ||
        principal.security < 0)
        throw std::invalid_argument("Invalid remote permission input");
    if (!checkActive()) throw std::runtime_error("Authentication policy is inactive");
    try {
        const std::array<ScriptValue, 4> arguments{std::string(address), principal.name,
                                                   std::int64_t(principal.security), std::string(name)};
        const auto result = std::get<bool>(_instance->invoke("permits", arguments, _cancellation));
        if (!checkActive()) throw std::runtime_error("Remote permission evaluation cancelled");
        return result;
    } catch (...) {
        fail();
        throw std::runtime_error("Remote permission policy evaluation failed: " + _instance->provider());
    }
}
} // namespace HackerElite
