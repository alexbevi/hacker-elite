// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/proxy_disable_task.h"
#include "game/game_session.h"
#include <algorithm>

namespace HackerElite {
namespace {
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
}
class GameSession::ProxyDisableTask final : public Task {
  public:
    ProxyDisableTask(GameSession &session, const ContentSet &content, float version)
        : _session(session), _registry(session._tasks), _revision(session._revision),
          _token(std::make_shared<std::atomic_bool>(false)), _rule(content, SecurityDisableKind::Proxy, _token), _version(version) {}
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _token->store(true); }
    const ProxyDisableState &state() const { return _state; }
    bool current() const {
        const auto registry = _registry.lock();
        return !_token->load() && registry && registry == _session._tasks && registry->active() &&
            _session._state && _session._state->bootComplete && _session._revision == _revision && registry->record(_handle);
    }
    void attach(std::shared_ptr<ProxyDisablePresentation> view) {
        require(current() && !_busy && _serial != UINT64_MAX, "Proxy Disable attachment is stale or reentered");
        _view = std::move(view); ++_serial;
    }
    void go() { evaluate(0, true); }
    void tick(std::int32_t units) override { evaluate(units, false); }

  private:
    void evaluate(std::int32_t units, bool go) {
        if (!current()) return;
        const auto view = _view.lock();
        // Native hidden windows defer endpoint retirement and the terminal timer.
        if (!view || !view->active()) return;
        require(!_busy && _serial != UINT64_MAX, "Proxy Disable work is reentered or exhausted");
        _busy = true; struct Leave { bool &value; ~Leave() { value = false; } } leave{_busy};
        if (!go && _state.phase == ProxyDisablePhase::Idle) return;
        const auto registry = _registry.lock();
        const auto serial = _serial, access = _session._accessEpoch;
        const auto owner = _session._security;
        const auto epoch = owner ? owner->_epoch : 0;
        const auto endpoint = _session._state->route.back();
        bool retire = !go && endpoint != _target;
        std::optional<SecurityComputer> computer;
        if (!retire) {
            const auto *description = _session.securityComputer();
            require(description && _session._state->findComputer(endpoint),
                "Proxy Disable requires a canonical endpoint; adapter mutation is unsupported");
            computer = *description;
        }
        auto next = _state;
        auto target = _target;
        auto deadline = _deadline, time = _time;
        auto sample = _sample;
        std::optional<SecurityDisableWork> work;
        std::optional<SessionSecurityChange> security;
        if (go) {
            next = {ProxyDisablePhase::Analyze, _rule.required(SecurityDisableStage::Analyze, computer->systems.size()), 0};
            target = endpoint; deadline = 0;
        } else if (!retire && (_state.phase == ProxyDisablePhase::Analyze || _state.phase == ProxyDisablePhase::Disable)) {
            const auto stage = _state.phase == ProxyDisablePhase::Analyze ? SecurityDisableStage::Analyze : SecurityDisableStage::Disable;
            const auto progress = _rule.advance({stage, _state.required, _state.completed, units, _version}, computer->systems);
            next.completed = progress.completed;
            work = SecurityDisableWork{stage, _state.required, progress.completed, units, _version};
            if (progress.outcome == SecurityDisableOutcome::Ready)
                next = {ProxyDisablePhase::Disable, _rule.required(SecurityDisableStage::Disable, computer->systems.size()), 0};
            else if (progress.outcome == SecurityDisableOutcome::Succeeded || progress.outcome == SecurityDisableOutcome::Failed) {
                next.phase = progress.outcome == SecurityDisableOutcome::Succeeded ? ProxyDisablePhase::Success : ProxyDisablePhase::Failed;
                require(bool(_session._taskDispatchClock), "Proxy Disable requires a scoped task clock");
                sample = (*_session._taskDispatchClock)(); time = sample; deadline = time / 1000 + 2;
            }
            if (progress.trace || !progress.disabled.empty())
                security.emplace(_session.prepareSystemDisable({progress.disabled, progress.trace}, _token));
        } else if (!retire) {
            require(bool(_session._taskDispatchClock), "Proxy Disable requires a scoped task clock");
            const auto now = (*_session._taskDispatchClock)();
            const auto delta = now - sample;
            require(delta <= INT32_MAX && time <= UINT64_MAX - delta, "Proxy Disable clock regressed or exhausted");
            time += delta; sample = now; retire = time / 1000 > deadline;
        }
        auto presentation = view->prepare({_state, next, work, retire});
        require(bool(presentation), "Missing Proxy Disable presentation preparation");
        bool committed = false;
        const auto publish = [&] {
            const auto *description = _session.securityComputer();
            require(!committed && current() && _serial == serial && _session._accessEpoch == access &&
                _session._security == owner && (!owner || owner->_epoch == epoch) &&
                _session._state->route.back() == endpoint && _view.lock() == view && view->active() &&
                (!computer || (description && *description == *computer)), "Proxy Disable preparation is stale");
            if (security) _session.commitSecurity(*security);
            if (retire) require(registry->remove(_handle), "Proxy Disable disappeared during retirement");
            _state = next; _target.swap(target); _deadline = deadline; _time = time; _sample = sample; ++_serial;
            presentation->publish(); committed = true;
        };
        if (security) view->publishWorld(security->state(), publish);
        else publish();
        require(committed, "Proxy Disable publication was not performed");
    }
    GameSession &_session;
    std::weak_ptr<TaskRegistry> _registry;
    std::uint64_t _revision, _serial = 0, _deadline = 0, _time = 0;
    std::uint32_t _sample = 0;
    std::shared_ptr<std::atomic_bool> _token;
    SecurityDisableRule _rule;
    float _version;
    TaskHandle _handle;
    ProxyDisableState _state;
    std::string _target;
    std::weak_ptr<ProxyDisablePresentation> _view;
    bool _busy = false;
};
TaskHandle GameSession::addProxyDisableTask(const ContentSet &content, float version) {
    require(usesGameplay(content), "Proxy Disable launch requires active gameplay content");
    auto task = std::make_unique<ProxyDisableTask>(*this, content, version); auto *payload = task.get();
    const auto handle = _tasks->add("Proxy_Disable", version, std::move(task)); payload->bind(handle); return handle;
}
const ProxyDisableState *GameSession::proxyDisable(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const ProxyDisableTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachProxyDisable(TaskHandle handle, std::shared_ptr<ProxyDisablePresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<ProxyDisableTask *>(entry->task.get()) : nullptr;
    require(task, "Proxy Disable handle is stale or foreign"); task->attach(std::move(view));
}
void GameSession::goProxyDisable(TaskHandle handle) {
    const auto registry = _tasks;
    const auto entry = registry ? registry->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<ProxyDisableTask *>(entry->task.get()) : nullptr;
    require(task, "Proxy Disable handle is stale or foreign");
    try { task->go(); }
    catch (...) {
        try { if (registry->active()) registry->remove(handle); else registry->cancel(); }
        catch (...) { registry->cancel(); }
        throw;
    }
}
} // namespace HackerElite
