// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "debug/log.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:tasks.security-bypass";
constexpr std::string_view upgrade = "HUD_ConnectionAnalysis";
enum class Decision { Ignore, Insufficient, Apply };
}
class GameSession::SecurityBypassTask final : public Task {
public:
    SecurityBypassTask(GameSession &session, const ContentSet &content, std::int32_t kind, float version,
                       ScriptCancellation stop)
        : state{kind}, _session(session), _version(version), _stop(std::move(stop)) {
        using Kind = ScriptKind;
        const auto rule = content.behavior(target);
        const auto entry = rule.declaration.exports.find("target");
        if (!rule.requirements.contains("security-bypass-v1") || rule.declaration.stateSchema ||
            rule.declaration.exports.size() != 1 || entry == rule.declaration.exports.end() ||
            entry->second.arguments != std::vector{Kind::Integer, Kind::Integer, Kind::Integer, Kind::Number} ||
            entry->second.result != Kind::Integer)
            throw std::runtime_error("Security bypass requires the stateless security-bypass-v1 target export: " + rule.provider);
        _rule = content.activate(target, {}, _stop);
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
        if (state.phase == SecurityBypassPhase::Idle) return;
        const bool resume = state.phase == SecurityBypassPhase::Paused;
        setBypassed(resume);
        state.phase = resume ? SecurityBypassPhase::Active : SecurityBypassPhase::Paused;
        refresh();
    }

    void connectionEnded() noexcept {
        _retire |= state.phase != SecurityBypassPhase::Idle;
        release();
    }

    void tick(std::int32_t) override {
        if (_retire) {
            _session.tasks()->remove(handle, TaskRetirement::ConnectionChanged);
            return;
        }
        refresh();
    }

    void cancel() noexcept override {
        release();
        _rule->cancel();
    }

    void refresh() noexcept {
        const auto *system = selectedSystem();
        state.effective = state.phase != SecurityBypassPhase::Idle && system &&
                          (system->bypassed || !system->enabled);
    }

    TaskHandle handle;
    SecurityBypassState state;

private:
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
    std::unique_ptr<BehaviorInstance> _rule;
    std::string _address;
    std::size_t _ordinal = 0;
    bool _retire = false;
};

std::optional<TaskHandle> GameSession::addSecurityBypassTask(std::string_view title, float version, const ContentSet &content) {
    constexpr std::array titles{"Proxy_Bypass", "Firewall_Bypass", "Monitor_Bypass"};
    constexpr std::array<std::int32_t, 3> deviceTypes{1, 2, 4};
    const auto name = std::ranges::find(titles, title);
    if (name == titles.end() || !_security || !usesGameplay(content) ||
        std::ranges::find(_state->gateway.upgrades, upgrade) == _state->gateway.upgrades.end())
        return {};
    auto task = std::make_unique<SecurityBypassTask>(*this, content, deviceTypes[name - titles.begin()],
                                                     version, _security->_cancellation);
    auto *owner = task.get();
    const auto handle = _tasks->add(std::string(title), version, std::move(task));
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
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    if (auto *task = entry ? dynamic_cast<SecurityBypassTask *>(entry->task.get()) : nullptr)
        task->toggle();
}

void GameSession::endSecurityBypasses() noexcept {
    if (!_tasks) return;
    for (const auto &entry : _tasks->_entries)
        if (auto *task = dynamic_cast<SecurityBypassTask *>(entry->task.get())) task->connectionEnded();
}
}
