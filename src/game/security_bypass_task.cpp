// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "debug/log.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
constexpr std::string_view target = "hacker-elite:tasks.security-bypass";
constexpr std::string_view transition = "hacker-elite:tasks.security-bypass-transition";
constexpr std::string_view connection = "hacker-elite:tasks.security-bypass-connection";
constexpr std::string_view upgrade = "HUD_ConnectionAnalysis";
enum class Decision { Ignore, Insufficient, Apply };

std::string phaseName(SecurityBypassPhase phase) {
    static constexpr std::array<std::string_view, 3> names{"idle", "active", "paused"};
    return std::string(names.at(static_cast<std::size_t>(phase)));
}

std::unique_ptr<BehaviorInstance> activateBypassRule(const ContentSet &content, std::string_view id, std::string_view operation,
                                                   const std::vector<ScriptKind> &arguments, ScriptKind result,
                                                   const ScriptCancellation &cancellation) {
    const auto rule = content.behavior(id);
    const auto &exports = rule.declaration.exports;
    const auto entry = exports.find(operation);
    if (!rule.requirements.contains("security-bypass-v1") || rule.declaration.stateSchema || exports.size() != 1 ||
        entry == exports.end() || entry->second.arguments != arguments || entry->second.result != result)
        throw std::runtime_error("Invalid Security Bypass " + std::string(operation) + " rule: " + rule.provider);
    return content.activate(id, {}, cancellation);
}
}
class GameSession::SecurityBypassTask final : public Task {
public:
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::SecurityBypass; }
    SecurityBypassTask(GameSession &session, const ContentSet &content, std::int32_t kind, float version,
                       ScriptCancellation stop)
        : state{kind}, _session(session), _version(version), _stop(std::move(stop)) {
        using enum ScriptKind;
        _rule = activateBypassRule(content, target, "target", {Integer, Integer, Integer, Number}, Integer, _stop);
        _transition = activateBypassRule(content, transition, "toggle", {Integer, String}, String, _stop);
        _connection = activateBypassRule(content, connection, "connection_changed", {Integer, String, String}, Boolean, _stop);
    }

    Decision decide(const SecuritySystemState &system) {
        const std::array<ScriptValue, 4> args{std::int64_t(state.kind), std::int64_t(system.type),
                                             std::int64_t(system.level), double(_version)};
        const auto result = std::get<std::int64_t>(_rule->invoke("target", args, _stop));
        if (result < 0 || result > 2 || (result != 0 && system.type != state.kind))
            throw std::runtime_error("Security bypass provider returned an invalid target decision: " + _rule->provider());
        return static_cast<Decision>(result);
    }

    bool apply(std::string address, std::size_t ordinal, const SecuritySystemState &system) {
        resolveConnectionChange();
        if (_retire) return false;
        const auto decision = decide(system);
        if (decision == Decision::Ignore) return false;
        release();
        _address = std::move(address);
        _ordinal = ordinal;
        if (decision == Decision::Apply) {
            setBypassed(true);
            state.phase = SecurityBypassPhase::Active;
        }
        HE_DEBUG(1, Debug::Component::Tasks, "Bypass target chosen instance=%llu target=%s slot=%zu type=%d level=%d version=%.2f outcome=%s provider=%s",
                 static_cast<unsigned long long>(handle.instance), _address.c_str(), ordinal, system.type, system.level,
                 double(_version), decision == Decision::Apply ? "applied" : "declined", _rule->provider().c_str());
        refresh();
        return true;
    }

    void toggle() {
        if (_retire || _pendingConnection) return;
        const std::array<ScriptValue, 2> args{std::int64_t(state.kind), phaseName(state.phase)};
        const auto action = std::get<std::string>(_transition->invoke("toggle", args, _stop));
        if (action.empty()) return;
        const bool pause = action == "pause" && state.phase == SecurityBypassPhase::Active;
        const bool resume = action == "resume" && state.phase == SecurityBypassPhase::Paused;
        if (!pause && !resume)
            throw std::runtime_error("Security Bypass provider returned an invalid phase transition: " + _transition->provider());

        const auto &world = *_session._state;
        if (!world.connected || world.route.empty() || world.computerAddressAt(world.route.back()) != _address ||
            !selectedSystem() || _session._security->_epoch == UINT64_MAX)
            return;
        setBypassed(resume);
        state.phase = resume ? SecurityBypassPhase::Active : SecurityBypassPhase::Paused;
        refresh();
    }

    void connectionEnded(BypassConnectionEvent event) noexcept {
        if (!_retire && !_pendingConnection) _pendingConnection.emplace(state.phase, event);
        release();
    }

    void tick(std::int32_t) override {
        resolveConnectionChange();
        if (_retire) {
            _session.tasks()->remove(handle, TaskRetirement::ConnectionChanged);
            return;
        }
        refresh();
    }

    void cancel() noexcept override {
        release();
        _rule->cancel();
        _transition->cancel();
        _connection->cancel();
    }

    void refresh() noexcept {
        const auto *system = selectedSystem();
        state.effective = state.phase != SecurityBypassPhase::Idle && system &&
                          (system->bypassed || !system->enabled);
    }

    TaskHandle handle;
    SecurityBypassState state;

private:
    void resolveConnectionChange() {
        const auto pending = std::exchange(_pendingConnection, std::nullopt);
        if (!pending) return;

        _retire = true;
        static constexpr std::array<std::string_view, 3> events{"disconnected", "replaced", "caught"};
        const std::array<ScriptValue, 3> args{
            std::int64_t(state.kind), phaseName(pending->phase),
            std::string(events.at(static_cast<std::size_t>(pending->event))),
        };
        _retire = std::get<bool>(_connection->invoke("connection_changed", args, _stop));
    }

    SecuritySystemState *selectedSystem() const noexcept {
        if (!_session._security || _address.empty()) return nullptr;
        const auto entry = _session._security->_computers.find(_address);
        if (entry == _session._security->_computers.end() || !entry->second ||
            _ordinal >= entry->second->systems.size()) return nullptr;
        auto &system = entry->second->systems[_ordinal];
        return system.type == state.kind ? &system : nullptr;
    }

    void setBypassed(bool value) noexcept {
        if (auto *system = selectedSystem(); system && system->bypassed != value) {
            system->bypassed = value;
            if (_session._security->_epoch != UINT64_MAX) ++_session._security->_epoch;
        }
    }

    void release() noexcept {
        if (state.phase != SecurityBypassPhase::Idle) setBypassed(false);
        _address.clear();
        state.phase = SecurityBypassPhase::Idle;
        state.effective = false;
    }

    GameSession &_session;
    float _version;
    ScriptCancellation _stop;
    std::unique_ptr<BehaviorInstance> _rule, _transition, _connection;
    struct ConnectionChange {
        SecurityBypassPhase phase;
        BypassConnectionEvent event;
    };
    std::optional<ConnectionChange> _pendingConnection;
    std::string _address;
    std::size_t _ordinal = 0;
    bool _retire = false;
};

std::optional<TaskHandle> GameSession::addSecurityBypassTask(const ContentSet &content, const FileData &program,
                                                           SecurityBypassKind kind) {
    if (!_security || !usesGameplay(content) ||
        std::ranges::find(_state->gateway.upgrades, upgrade) == _state->gateway.upgrades.end())
        return {};
    auto task = std::make_unique<SecurityBypassTask>(*this, content, static_cast<std::int32_t>(kind),
                                                     program.version, _security->_cancellation);
    auto *owner = task.get();
    const auto handle = _tasks->add(program.title, program.version, std::move(task));
    owner->handle = handle;
    return handle;
}

const SecurityBypassState *GameSession::securityBypass(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<SecurityBypassTask *>(entry->task.get()) : nullptr;
    if (!task) return nullptr;
    task->refresh();
    return &task->state;
}

bool GameSession::targetSecurityBypass(TaskHandle handle, std::string_view endpoint, std::size_t ordinal) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<SecurityBypassTask *>(entry->task.get()) : nullptr;
    if (!task || !_state || !_state->connected || _state->route.empty() || _state->route.back() != endpoint ||
        _tasks->selected() != handle || !_tasks->active() ||
        std::ranges::find(_state->gateway.upgrades, upgrade) == _state->gateway.upgrades.end() ||
        !_security || _security->_epoch == UINT64_MAX) return false;
    const auto *computer = securityComputer();
    if (!computer || ordinal >= computer->systems.size()) return false;
    const auto system = computer->systems[ordinal];
    auto address = std::string(_state->computerAddressAt(endpoint));
    _tasks->completeTarget(handle);
    return task->apply(std::move(address), ordinal, system);
}

void GameSession::toggleSecurityBypass(TaskHandle handle) {
    const auto entry = _tasks && _tasks->active() ? _tasks->find(handle) : nullptr;
    if (auto *task = entry ? dynamic_cast<SecurityBypassTask *>(entry->task.get()) : nullptr)
        task->toggle();
}

void GameSession::endSecurityBypasses(BypassConnectionEvent event) noexcept {
    if (!_tasks) return;
    for (const auto &entry : _tasks->_entries)
        if (auto *task = dynamic_cast<SecurityBypassTask *>(entry->task.get())) task->connectionEnded(event);
}
}
