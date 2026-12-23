// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_limits.h"
#include "game/world_authentication.h"
#include <array>
#include <limits>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <utility>
#include <algorithm>
#include <set>

namespace HackerElite {
namespace {
constexpr std::string_view target = "hacker-elite:world.authentication";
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
VoicePhoneFacts prepareVoicePhone(const ContentSet &content, const SessionState &state,
                                  std::string_view address, ScriptCancellation cancellation) {
    constexpr std::string_view phoneTarget = "hacker-elite:world.voice-phone";
    if (address.empty() || !text(address, 23)) throw std::invalid_argument("Invalid voice phone address");
    if (cancellation && cancellation->load()) throw std::runtime_error("Voice phone cancelled");
    state.validate(content);
    const auto *computer = state.findComputer(address);
    if (!computer || computer->security.type != 32 || !state.population)
        throw std::invalid_argument("Voice phone requires canonical phone/person facts");
    const auto person = std::ranges::find(state.population->people, computer->company, &SessionPerson::name);
    if (person == state.population->people.end())
        throw std::invalid_argument("Voice phone person is unavailable");
    const auto facts = state.actorFacts(PersonActor{person->id});
    if (!facts || !facts->status) throw std::invalid_argument("Voice phone status is unknown");
    const auto selected = content.behavior(phoneTarget);
    const auto entry = selected.declaration.exports.find("answer");
    if (!selected.requirements.contains("voice-phone-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 1 || entry == selected.declaration.exports.end() ||
        entry->second.arguments != std::vector{ScriptKind::Integer} || entry->second.result != ScriptKind::Boolean)
        throw std::runtime_error("Voice phone requires voice-phone-v1 and stateless answer(integer) -> boolean");
    try {
        auto instance = content.activate(phoneTarget, {}, cancellation);
        const std::array<ScriptValue, 1> arguments{std::int64_t(*facts->status)};
        const auto answered = std::get<bool>(instance->invoke("answer", arguments, cancellation));
        if (cancellation && cancellation->load()) throw std::runtime_error("Voice phone cancelled");
        return {std::string(address), person->name, person->voice, answered};
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Voice phone failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Voice phone failed: " + selected.provider);
    }
}
std::optional<RemotePrincipal> identifyVoice(const ContentSet &content, const SessionState &state,
                                            std::string_view address, std::string_view sampleName,
                                            ScriptCancellation cancellation) {
    constexpr std::string_view voiceTarget = "hacker-elite:world.voice-identification";
    if (address.empty() || !text(address, 23) || !text(sampleName, 127))
        throw std::invalid_argument("Invalid voice identification input");
    if (cancellation && cancellation->load()) throw std::runtime_error("Voice identification cancelled");
    state.validate(content);
    const auto *computer = state.findComputer(address);
    if (!computer) throw std::invalid_argument("Voice identification requires a canonical computer");
    const auto company = std::ranges::find(state.companyWorld->companies, computer->company, &SessionCompany::name);
    if (company == state.companyWorld->companies.end())
        throw std::invalid_argument("Voice identification requires the owning company");
    const auto administrator = company->administrator;
    const auto selected = content.behavior(voiceTarget);
    const auto entry = selected.declaration.exports.find("authenticate");
    if (!selected.requirements.contains("voice-identification-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 1 || entry == selected.declaration.exports.end() ||
        entry->second.arguments != std::vector{ScriptKind::String} || entry->second.result != ScriptKind::Nil)
        throw std::runtime_error("Voice identification requires voice-identification-v1 and stateless authenticate");
    bool active = false, emitted = false;
    std::optional<RemotePrincipal> principal;
    const auto require = [](bool valid) {
        if (!valid) throw std::runtime_error("Invalid voice identification operation");
    };
    std::vector<ScriptHostFunction> hosts;
    hosts.push_back({"administrator_known", {}, ScriptKind::Boolean, [&](auto) -> ScriptValue {
        require(active);
        return administrator.has_value();
    }});
    hosts.push_back({"administrator_name", {}, ScriptKind::String, [&](auto) -> ScriptValue {
        require(active && administrator.has_value());
        return *administrator;
    }});
    hosts.push_back({"grant", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
        [&](std::span<const ScriptValue> a) -> ScriptValue {
            const auto &name = std::get<std::string>(a[0]);
            const auto level = std::get<std::int64_t>(a[1]);
            require(active && !emitted && !name.empty() && text(name, 127) && level >= 0 && level <= INT32_MAX);
            principal = RemotePrincipal{name, static_cast<std::int32_t>(level)};
            emitted = true;
            return {};
        }});
    hosts.push_back({"deny", {}, ScriptKind::Nil, [&](auto) -> ScriptValue {
        require(active && !emitted);
        emitted = true;
        return {};
    }});
    try {
        auto instance = content.activate(voiceTarget, std::move(hosts), cancellation);
        const std::array<ScriptValue, 1> arguments{std::string(sampleName)};
        active = true;
        (void)instance->invoke("authenticate", arguments, cancellation);
        active = false;
        require(emitted && (!cancellation || !cancellation->load()));
        return principal;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Voice identification failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Voice identification failed: " + selected.provider);
    }
}
namespace {
constexpr std::array operationNames{
    "news.read", "missions.list", "software.purchase", "hardware.purchase", "gateway.exchange",
    "rankings.read", "help.read", "host.admin", "files.list", "logs.read", "console.open",
    "records.read", "links.list", "bank.account.read", "bank.account.manage", "bank.statement.read",
    "stocks.browse", "stocks.trade", "project.read", "games.browse", "personal.browse", "campaign.versions.read"};
} // namespace

std::optional<RemoteOperation> remoteOperation(std::string_view name) {
    const auto found = std::ranges::find(operationNames, name);
    if (found == operationNames.end()) return {};
    return static_cast<RemoteOperation>(found - operationNames.begin());
}

std::string_view remoteOperationName(RemoteOperation operation) {
    const auto index = static_cast<unsigned>(operation);
    if (index >= operationNames.size()) throw std::invalid_argument("Unknown remote operation");
    return operationNames[index];
}
WorldAuthentication::WorldAuthentication(const ContentSet &content, ScriptCancellation cancellation,
                                         const SessionCompanyWorld *world, const SessionInitializedWorld *initialized,
                                         const SessionCriminalDatabase *criminal)
    : _cancellation(std::move(cancellation)) {
    if (world) {
        if (world->computers.size() > maxWorldHosts) throw std::invalid_argument("Invalid authentication world");
        std::set<std::string_view> addresses;
        for (const auto &computer : world->computers) {
            if (computer.address.empty() || !text(computer.address, 23) || !addresses.emplace(computer.address).second ||
                computer.company.empty() || !text(computer.company, 63) || computer.security.type < 0 ||
                computer.loginDifficulty < 0)
                throw std::invalid_argument("Invalid authentication computer facts");
            (void)computer.accounts(initialized ? initialized->role(computer.address) : std::nullopt);
            computer.validateHighSecurity();
            if (computer.passwordChallenge && !text(computer.passwordChallenge->password, 63))
                throw std::invalid_argument("Invalid password challenge facts");
        }
        _world = captureWorld(*world);
    }
    if (initialized) {
        std::set<std::string_view> addresses;
        for (const auto &[role, address] : initialized->roles) {
            if (initializedComputerRoleName(role).empty() || !addresses.emplace(address).second || !world ||
                std::ranges::none_of(world->computers, [&](const auto &value) { return value.address == address; }))
                throw std::invalid_argument("Invalid initialized authentication roles");
        }
        _initialized = *initialized;
    }
    if (criminal) {
        if (criminal->host &&
            (!world || std::ranges::none_of(world->computers, [&](const auto &value) { return value.address == *criminal->host; }) ||
             (initialized && initialized->role(*criminal->host))))
            throw std::invalid_argument("Invalid criminal authentication role");
        _criminal = *criminal;
    }
    const auto selected = content.behavior(target);
    const auto login = selected.declaration.exports.find("authenticate");
    const auto permission = selected.declaration.exports.find("permits");
    const auto credential = selected.declaration.exports.find("credential");
    const auto connection = selected.declaration.exports.find("connection");
    const auto cypher = selected.declaration.exports.find("cypher");
    const auto password = selected.declaration.exports.find("password");
    if (!selected.requirements.contains("world-authentication-v10") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 6 || login == selected.declaration.exports.end() ||
        permission == selected.declaration.exports.end() ||
        login->second.arguments != std::vector(5, ScriptKind::String) || login->second.result != ScriptKind::Nil ||
        permission->second.arguments !=
            std::vector{ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::String} ||
        permission->second.result != ScriptKind::Boolean || credential == selected.declaration.exports.end() ||
        credential->second.arguments != std::vector(4, ScriptKind::String) ||
        credential->second.result != ScriptKind::Nil || connection == selected.declaration.exports.end() ||
        connection->second.arguments != std::vector{ScriptKind::String, ScriptKind::String, ScriptKind::String,
                                                   ScriptKind::String, ScriptKind::Boolean, ScriptKind::Boolean} ||
        connection->second.result != ScriptKind::String || cypher == selected.declaration.exports.end() ||
        cypher->second.arguments != std::vector{ScriptKind::Integer} || cypher->second.result != ScriptKind::Nil ||
        password == selected.declaration.exports.end() || password->second.arguments != std::vector{ScriptKind::String} ||
        password->second.result != ScriptKind::Nil)
        throw std::runtime_error(
            "Authentication requires world-authentication-v10 with authenticate, permits, credential, connection, cypher and password");
    std::vector<ScriptHostFunction> hosts;
    hosts.push_back({"grant",
                     {ScriptKind::String, ScriptKind::Integer},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         const auto &name = std::get<std::string>(values[0]);
                         const auto security = std::get<std::int64_t>(values[1]);
                         const bool market = _phase == Phase::Authenticate && _role == "stock-market";
                         if ((_phase != Phase::Authenticate && _phase != Phase::Cypher && _phase != Phase::Password) ||
                             _emitted || (name.empty() && !market) || !text(name, 127) ||
                             security < 0 || security > std::numeric_limits<std::int32_t>::max())
                             throw std::runtime_error("Invalid authentication outcome");
                         _pending = RemotePrincipal{name, static_cast<std::int32_t>(security)};
                         _emitted = true;
                         return {};
                     }});
    hosts.push_back({"deny", {}, ScriptKind::Nil, [this](std::span<const ScriptValue>) -> ScriptValue {
                         if ((_phase != Phase::Authenticate && _phase != Phase::Credential && _phase != Phase::Cypher && _phase != Phase::Password) || _emitted)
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
                         if (_phase != Phase::Credential || _emitted || !text(name, 127) || !text(code, 63) ||
                             ((name.empty() || code.empty()) && _role != "stock-market") ||
                             security < 0 || security > INT32_MAX ||
                             difficulty < INT32_MIN || difficulty > INT32_MAX)
                             throw std::runtime_error("Invalid credential outcome");
                         _credential = RemoteCredential{name, code, static_cast<std::int32_t>(security),
                                                        static_cast<std::int32_t>(difficulty)};
                         _emitted = true;
                         return {};
                     }});
    hosts.push_back({"computer_type", {}, ScriptKind::Integer, [this](std::span<const ScriptValue>) -> ScriptValue {
        if (_phase == Phase::Idle) throw std::runtime_error("Computer facts require an authentication query");
        return std::int64_t(_computer ? _computer->security.type : -1);
    }});
    hosts.push_back({"initialized_known", {}, ScriptKind::Boolean, [this](auto) -> ScriptValue {
        if (_phase == Phase::Idle) throw std::runtime_error("Initialized facts require an authentication query");
        return _initialized.has_value();
    }});
    hosts.push_back({"computer_role", {}, ScriptKind::String, [this](auto) -> ScriptValue {
        if (_phase == Phase::Idle) throw std::runtime_error("Initialized roles require an authentication query");
        return std::string(_role);
    }});
    hosts.push_back({"criminal_known", {}, ScriptKind::Boolean, [this](auto) -> ScriptValue {
        if (_phase == Phase::Idle) throw std::runtime_error("Criminal facts require an authentication query");
        return _criminal.has_value();
    }});
    hosts.push_back({"cypher_known", {}, ScriptKind::Boolean, [this](auto) -> ScriptValue {
        if (_phase != Phase::Cypher) throw std::runtime_error("Cypher facts require a cypher query");
        return _cypherDifficulty.has_value();
    }});
    hosts.push_back({"cypher_difficulty", {}, ScriptKind::Integer, [this](auto) -> ScriptValue {
        if (_phase != Phase::Cypher || !_cypherDifficulty)
            throw std::runtime_error("Cypher difficulty requires known metadata");
        return std::int64_t(*_cypherDifficulty);
    }});
    hosts.push_back({"password_known", {}, ScriptKind::Boolean, [this](auto) -> ScriptValue {
        if (_phase != Phase::Password) throw std::runtime_error("Password facts require a password query");
        return _password != nullptr;
    }});
    hosts.push_back({"password_code", {}, ScriptKind::String, [this](auto) -> ScriptValue {
        if (_phase != Phase::Password || !_password)
            throw std::runtime_error("Password code requires known challenge metadata");
        return _password->password;
    }});
    hosts.push_back({"account_count", {}, ScriptKind::Integer, [this](std::span<const ScriptValue>) -> ScriptValue {
        if (_phase != Phase::Authenticate && _phase != Phase::Credential)
            throw std::runtime_error("Account facts require an account query");
        return std::int64_t(_accounts.size());
    }});
    hosts.push_back({"login_difficulty", {}, ScriptKind::Integer, [this](std::span<const ScriptValue>) -> ScriptValue {
        if ((_phase != Phase::Authenticate && _phase != Phase::Credential) || !_computer)
            throw std::runtime_error("Login difficulty requires a known computer account query");
        return std::int64_t(_computer->loginDifficulty);
    }});
    const auto account = [&](std::string name, ScriptKind kind, auto read) {
        hosts.push_back({std::move(name), {ScriptKind::Integer}, kind,
            [this, read](std::span<const ScriptValue> a) -> ScriptValue {
                const auto index = std::get<std::int64_t>(a[0]);
                if ((_phase != Phase::Authenticate && _phase != Phase::Credential) || !_computer ||
                    index < 0 || std::uint64_t(index) >= _accounts.size())
                    throw std::runtime_error("Invalid authentication account index or phase");
                return read(_accounts[index]);
            }});
    };
    account("account_name", ScriptKind::String, [](const SessionComputerAccount &a) -> ScriptValue { return a.name; });
    account("account_code", ScriptKind::String, [](const SessionComputerAccount &a) -> ScriptValue { return a.password; });
    account("account_security", ScriptKind::Integer,
            [](const SessionComputerAccount &a) -> ScriptValue { return std::int64_t(a.security); });
    try {
        _instance = content.activate(target, std::move(hosts), _cancellation);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Authentication policy activation failed: " + selected.provider);
    }
}
SessionCompanyWorld WorldAuthentication::captureWorld(const SessionCompanyWorld &world) {
    SessionCompanyWorld snapshot;
    snapshot.companies = world.companies;
    snapshot.computers.reserve(world.computers.size());
    for (const auto &computer : world.computers) {
        snapshot.computers.push_back({
            .address = computer.address,
            .name = computer.name,
            .company = computer.company,
            .security = computer.security,
            .loginDifficulty = computer.loginDifficulty,
            .running = computer.running,
            .externallyOpen = computer.externallyOpen,
            .records = computer.records,
            .cypherDifficulty = computer.cypherDifficulty,
            .highSecurity = computer.highSecurity,
            .passwordChallenge = computer.passwordChallenge,
            .layout = computer.layout,
        });
    }
    return snapshot;
}

bool WorldAuthentication::matchesWorld(const std::optional<SessionCompanyWorld> &world,
                                       const std::optional<SessionInitializedWorld> &initialized,
                                       const std::optional<SessionCriminalDatabase> &criminal) const {
    if (_initialized != initialized || _criminal != criminal) return false;
    if (!_world || !world) return bool(_world) == bool(world);
    if (_world->companies != world->companies || _world->computers.size() != world->computers.size()) return false;
    try {
        for (std::size_t i = 0; i < world->computers.size(); ++i) {
            const auto &before = _world->computers[i], &after = world->computers[i];
            // Captured banks were validated at construction or checked publication.
            // Bank reads also depend on Name-only rows and Account Number fields.
            const auto role = initialized ? initialized->role(before.address) : std::nullopt;
            if (before.address != after.address || before.name != after.name || before.company != after.company ||
                before.security != after.security || before.loginDifficulty != after.loginDifficulty ||
                before.cypherDifficulty != after.cypherDifficulty || before.highSecurity != after.highSecurity ||
                before.passwordChallenge != after.passwordChallenge || before.layout != after.layout ||
                before.running != after.running || before.externallyOpen != after.externallyOpen ||
                (before.records != after.records &&
                 (before.security.type == 8 || before.accounts(role) != after.accounts(role)))) return false;
        }
    } catch (...) { return false; }
    return true;
}
void WorldAuthentication::commitWorld(std::optional<SessionCompanyWorld> &world) noexcept {
    _computer = nullptr;
    _role = {};
    _accounts.clear();
    _world.swap(world);
}
void WorldAuthentication::selectComputer(std::string_view address) {
    _computer = nullptr;
    _accounts.clear();
    _role = {};
    const auto role = _initialized ? _initialized->role(address) : std::nullopt;
    if (role) _role = initializedComputerRoleName(*role);
    if (_criminal && _criminal->host == address) _role = "criminal";
    if (!_world) return;
    const auto found = std::ranges::find(_world->computers, address, &SessionComputer::address);
    if (found != _world->computers.end()) {
        _computer = &*found;
        if (_computer->layout == ComputerLayout::FileServer) _role = "file-server";
        if (_computer->layout == ComputerLayout::PlotPersonal) _role = "plot-personal";
        _accounts = _computer->accounts(role);
    }
}
bool WorldAuthentication::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
ConnectionOutcome WorldAuthentication::connection(Endpoint destination, Endpoint source) {
    const auto address = destination.location, sourceAddress = source.location;
    if (address.empty() || !text(address, 23) || sourceAddress.empty() || !text(sourceAddress, 23))
        throw std::invalid_argument("Invalid connection endpoints");
    if (!checkActive()) throw std::runtime_error("Connection policy is inactive");
    try {
        selectComputer(source.computer);
        const auto sourceCompany = _computer ? _computer->company : std::string{};
        selectComputer(destination.computer);
        const std::array<ScriptValue, 6> arguments{std::string(address), std::string(sourceAddress),
            _computer ? _computer->company : std::string{}, sourceCompany,
            !_computer || _computer->running, !_computer || _computer->externallyOpen};
        _phase = Phase::Connection;
        const auto result = std::get<std::string>(_instance->invoke("connection", arguments, _cancellation));
        _phase = Phase::Idle;
        if (!checkActive()) throw std::runtime_error("Connection evaluation cancelled");
        if (result == "allowed") return ConnectionOutcome::Allowed;
        if (result == "offline") return ConnectionOutcome::Offline;
        if (result == "private") return ConnectionOutcome::Private;
        throw std::runtime_error("Unknown connection outcome");
    } catch (...) {
        fail();
        throw std::runtime_error("Connection policy evaluation failed: " + _instance->provider());
    }
}
void WorldAuthentication::fail() {
    _failed = true;
    _phase = Phase::Idle;
    _computer = nullptr;
    _role = {};
    _accounts.clear();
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
        selectComputer(address);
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
        selectComputer(address);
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
                                  RemoteOperation operation, std::optional<LanNodeKind> lanSite) {
    const auto name = remoteOperationName(operation);
    const bool market = _initialized && _initialized->role(address) == InitializedComputerRole::StockMarket;
    if (address.empty() || !text(address, 23) || (principal.name.empty() && !market) || !text(principal.name, 127) ||
        principal.security < 0)
        throw std::invalid_argument("Invalid remote permission input");
    if (!checkActive()) throw std::runtime_error("Authentication policy is inactive");
    try {
        selectComputer(address);
        if (lanSite) {
            if (!_computer || _computer->layout != ComputerLayout::LanRouter ||
                (*lanSite != LanNodeKind::MainServer && *lanSite != LanNodeKind::LogServer))
                throw std::logic_error("LAN permission requires a LAN computer");
            _role = *lanSite == LanNodeKind::LogServer ? "lan-log-server" : "lan-main-server";
        }
        const std::array<ScriptValue, 4> arguments{std::string(address), principal.name,
                                                   std::int64_t(principal.security), std::string(name)};
        _phase = Phase::Permits;
        const auto result = std::get<bool>(_instance->invoke("permits", arguments, _cancellation));
        _phase = Phase::Idle;
        if (!checkActive()) throw std::runtime_error("Remote permission evaluation cancelled");
        return result;
    } catch (...) {
        fail();
        throw std::runtime_error("Remote permission policy evaluation failed: " + _instance->provider());
    }
}
std::optional<RemotePrincipal> WorldAuthentication::cypher(std::string_view address, unsigned unlocked,
                                                             std::optional<std::int32_t> difficulty) {
    if (address.empty() || !text(address, 23) || unlocked > 420)
        throw std::invalid_argument("Invalid cypher authorization input");
    if (!checkActive()) throw std::runtime_error("Cypher authorization is inactive");
    try {
        selectComputer(address);
        _pending.reset();
        _emitted = false;
        _cypherDifficulty = difficulty ? difficulty : _computer ? _computer->cypherDifficulty : std::nullopt;
        _phase = Phase::Cypher;
        const std::array<ScriptValue, 1> arguments{std::int64_t(unlocked)};
        (void)_instance->invoke("cypher", arguments, _cancellation);
        _phase = Phase::Idle;
        if (!_emitted || !checkActive()) throw std::runtime_error("Missing or cancelled cypher outcome");
        return std::exchange(_pending, {});
    } catch (...) {
        fail();
        throw std::runtime_error("Cypher authorization failed: " + _instance->provider());
    }
}
std::optional<RemotePrincipal> WorldAuthentication::password(std::string_view address, std::string_view code,
                                                               const SessionPasswordChallenge *challenge) {
    if (address.empty() || !text(address, 23) || !text(code, 65536))
        throw std::invalid_argument("Invalid password authorization input");
    if (!checkActive()) throw std::runtime_error("Password authorization is inactive");
    try {
        selectComputer(address);
        _password = challenge ? challenge : _computer && _computer->passwordChallenge ? &*_computer->passwordChallenge : nullptr;
        _pending.reset(); _emitted = false; _phase = Phase::Password;
        const std::array<ScriptValue, 1> arguments{std::string(code)};
        (void)_instance->invoke("password", arguments, _cancellation);
        _password = nullptr;
        _phase = Phase::Idle;
        if (!_emitted || !checkActive()) throw std::runtime_error("Missing or cancelled password outcome");
        return std::exchange(_pending, {});
    } catch (...) {
        _password = nullptr;
        fail();
        throw std::runtime_error("Password authorization failed: " + _instance->provider());
    }
}
} // namespace HackerElite
