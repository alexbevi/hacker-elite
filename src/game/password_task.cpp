// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/password_task.h"
#include "game/access_codes.h"
#include "game/game_session.h"
#include <nlohmann/json.hpp>
#include <type_traits>

namespace HackerElite {
struct PasswordTargetState {
    const GameSession *owner;
    std::weak_ptr<TaskRegistry> registry;
    std::weak_ptr<PasswordTargetPresentation> view;
    std::vector<std::string> route;
    AgentRegistration registration;
    std::uint64_t epoch;
    bool live = true;
};
UserIdPasswordTarget::~UserIdPasswordTarget() { close(); }
UserIdPasswordTarget &UserIdPasswordTarget::operator=(UserIdPasswordTarget &&other) noexcept {
    if (this != &other) {
        close();
        _state = std::move(other._state);
    }
    return *this;
}
void UserIdPasswordTarget::close() noexcept {
    if (_state) _state->live = false;
    _state.reset();
}
namespace {
void require(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
}
template <class T> void prepared(const std::unique_ptr<T> &command) {
    require(bool(command), "Password presentation preparation is missing");
}
void nameInput(std::string_view name) {
    if (name.size() > 127 || name.find('\0') != name.npos) throw std::invalid_argument("Invalid password target name");
    try {
        (void)nlohmann::json(name).dump();
    } catch (const nlohmann::json::exception &) {
        throw std::invalid_argument("Password target name requires UTF-8");
    }
}
} // namespace
class GameSession::PasswordTask final : public Task {
  public:
    PasswordTask(GameSession &session, const ContentSet &content)
        : _session(session), _content(content), _registry(session._tasks),
          _token(std::make_shared<std::atomic_bool>(false)),
          _rule(std::make_unique<PasswordBreakerRule>(content, _token)) {}
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _token->store(true); }
    const PasswordTaskSnapshot &snapshot() const { return _snapshot; }
    void attach(std::shared_ptr<PasswordTaskPresentation> view) {
        require(current(), "Password task is stale or inactive");
        require(_revision != UINT64_MAX, "Password task revision exhausted");
        _view = std::move(view);
        ++_revision;
    }
    bool current() const {
        const auto registry = _registry.lock();
        return !_token->load() && registry && registry == _session._tasks && registry->active() && _session._state &&
               _session._state->bootComplete && registry->record(_handle).has_value();
    }
    bool target(const std::shared_ptr<PasswordTargetState> &scope, std::string_view entered) {
        require(!_busy, "Password task cannot be reentered");
        require(current() && _session.currentPasswordTarget(scope), "Password target is stale or foreign");
        auto window = _view.lock();
        require(window && window->active(), "Password targeting requires a visible task");
        require(_revision != UINT64_MAX, "Password task revision exhausted");
        _busy = true;
        struct Leave {
            bool &busy;
            ~Leave() { busy = false; }
        } leave{_busy};
        const auto revision = _revision;
        const auto random = _session._state->randomSeed;
        const std::string name(entered.empty() ? "admin" : entered);
        const auto field = scope->view.lock();
        require(bool(field), "Password target field is missing");
        auto credential =
            _session._authentication->credential(scope->route.back(), name, _session._state->profile.registration.name,
                                                 _session._state->profile.registration.password);
        const auto fallbackName = entered.empty() ? std::optional<std::string_view>(name) : std::nullopt;
        if (!credential) {
            auto fieldCommit = field->prepare(fallbackName, {});
            prepared(fieldCommit);
            auto windowCommit =
                window->prepare({_snapshot, PasswordBreakerStatus::Retired, 0, PasswordPresentationPhase::Target});
            prepared(windowCommit);
            check(revision, random, scope);
            require(_registry.lock()->remove(_handle), "Password task disappeared during retirement");
            fieldCommit->publish();
            windowCommit->publish();
            return false;
        }
        auto protocol = userIdAccessCode(credential->name, credential->code);
        // A retarget is an explicit fresh value-driven evaluation. Its context
        // stays private until all presentation and lifetime checks succeed.
        auto rule = std::make_unique<PasswordBreakerRule>(_content, _token);
        auto result = rule->target(credential->code, credential->difficulty, credential->security,
                                   _snapshot.progress.locked, SessionRandom(random));
        PasswordTaskSnapshot next{true, std::move(result.progress), credential->code};
        std::optional<std::vector<SessionCode>> before, codes;
        const bool complete = result.status == PasswordBreakerStatus::Complete;
        if (complete) {
            before = _session._state->codes;
            codes = discoveredCodes(scope, protocol);
        }
        std::optional<SessionSecurityChange> security;
        if (result.status != PasswordBreakerStatus::Retired) {
            auto candidate = *_session._state;
            candidate.randomSeed = result.random.state();
            if (codes) candidate.codes = *codes;
            security.emplace(_session.prepareSecurity(SecurityEvent::PasswordTarget, candidate));
        }
        auto fieldCommit =
            field->prepare(fallbackName, complete ? std::optional<std::string_view>(credential->code) : std::nullopt);
        prepared(fieldCommit);
        auto windowCommit =
            window->prepare({next, result.status, result.lockedEvents, PasswordPresentationPhase::Target});
        prepared(windowCommit);
        check(revision, random, scope);
        require(!before || *before == _session._state->codes, "Remembered codes changed during password preparation");
        if (complete || result.status == PasswordBreakerStatus::Retired)
            require(_registry.lock()->remove(_handle), "Password task disappeared during retirement");
        else if (_session._tasks->selected() == _handle) _session._tasks->completeTarget(_handle);
        if (security) _session.commitSecurity(*security);
        else _session._state->randomSeed = result.random.state();
        _snapshot = std::move(next);
        _credential = std::move(*credential);
        _protocol = std::move(protocol);
        _target = scope;
        _rule = std::move(rule);
        if (codes) _session._state->codes.swap(*codes);
        ++_revision;
        fieldCommit->publish();
        windowCommit->publish();
        return true;
    }
    void tick(std::int32_t units) override {
        if (!current() || !_snapshot.targeted) return;
        auto window = _view.lock();
        if (!window || !window->active()) return;
        const auto scope = _target.lock();
        if (!_session.currentPasswordTarget(scope)) {
            _registry.lock()->remove(_handle);
            return;
        }
        require(!_busy, "Password task cannot be reentered");
        require(_revision != UINT64_MAX, "Password task revision exhausted");
        _busy = true;
        struct Leave {
            bool &busy;
            ~Leave() { busy = false; }
        } leave{_busy};
        const auto revision = _revision;
        const auto random = _session._state->randomSeed;
        auto result = _rule->advance(_credential.code, _snapshot.progress, {units, true, true}, SessionRandom(random));
        PasswordTaskSnapshot next{true, std::move(result.progress), _credential.code};
        std::optional<std::vector<SessionCode>> before, codes;
        std::unique_ptr<PasswordPresentationCommit> fieldCommit;
        if (result.status == PasswordBreakerStatus::Complete) {
            before = _session._state->codes;
            codes = discoveredCodes(scope, _protocol);
            auto field = scope->view.lock();
            require(bool(field), "Password target field is missing");
            fieldCommit = field->prepare({}, _credential.code);
            prepared(fieldCommit);
        }
        auto windowCommit = window->prepare({next, result.status, result.lockedEvents});
        prepared(windowCommit);
        check(revision, random, scope);
        require(!before || *before == _session._state->codes, "Remembered codes changed during password preparation");
        if (result.status == PasswordBreakerStatus::Complete || result.status == PasswordBreakerStatus::Retired) {
            // Removal can invoke the selected CPU policy. Do it before the
            // no-throw world/view publication; its bindings cannot mutate world data.
            require(_registry.lock()->remove(_handle), "Password task disappeared during retirement");
        }
        _snapshot = std::move(next);
        _session._state->randomSeed = result.random.state();
        if (codes) _session._state->codes.swap(*codes);
        ++_revision;
        if (fieldCommit) fieldCommit->publish();
        windowCommit->publish();
    }
    void retireAfterError() noexcept {
        const auto registry = _registry.lock();
        if (!registry) return;
        try {
            if (registry->record(_handle)) {
                if (registry->active()) registry->remove(_handle);
                else registry->cancel();
            }
        } catch (...) {
            registry->cancel();
        }
    }

  private:
    std::vector<SessionCode> discoveredCodes(const std::shared_ptr<PasswordTargetState> &scope,
                                             const std::string &protocol) const {
        auto candidate = *_session._state;
        candidate.rememberCode({scope->route.back(), protocol});
        candidate.validate(_content);
        return std::move(candidate.codes);
    }
    void check(std::uint64_t revision, std::uint32_t random, const std::shared_ptr<PasswordTargetState> &scope) const {
        const auto window = _view.lock();
        require(current() && revision == _revision && window && window->active() &&
                    _session.currentPasswordTarget(scope) && random == _session._state->randomSeed,
                "Password preparation is stale or cancelled");
    }
    GameSession &_session;
    const ContentSet &_content;
    std::weak_ptr<TaskRegistry> _registry;
    std::shared_ptr<std::atomic_bool> _token;
    std::unique_ptr<PasswordBreakerRule> _rule;
    std::weak_ptr<PasswordTaskPresentation> _view;
    std::weak_ptr<PasswordTargetState> _target;
    RemoteCredential _credential{};
    std::string _protocol;
    PasswordTaskSnapshot _snapshot;
    TaskHandle _handle;
    std::uint64_t _revision = 0;
    bool _busy = false;
};
static_assert(std::is_nothrow_move_assignable_v<PasswordTaskSnapshot>);
static_assert(std::is_nothrow_move_assignable_v<RemoteCredential>);
bool GameSession::currentPasswordTarget(const std::shared_ptr<PasswordTargetState> &target) const {
    if (!target || !target->live || target->owner != this || target->registry.lock() != _tasks || !_state ||
        !_state->bootComplete || !_state->connected || _state->route.size() < 2 || _state->route != target->route ||
        _accessEpoch != target->epoch || _state->profile.registration != target->registration || !_authentication ||
        !_authentication->checkActive() || !_authentication->matchesWorld(_state->companyWorld, _state->initializedWorld, _state->criminal))
        return false;
    const auto view = target->view.lock();
    return view && view->active();
}
TaskHandle GameSession::addPasswordTask(const ContentSet &content, float version) {
    require(usesGameplay(content), "Password launch requires the active gameplay selection");
    auto task = std::make_unique<PasswordTask>(*this, content);
    auto *payload = task.get();
    const auto handle = _tasks->add("Password_Breaker", version, std::move(task));
    payload->bind(handle);
    _tasks->select(handle);
    return handle;
}
const PasswordTaskSnapshot *GameSession::passwordBreaker(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const PasswordTask *>(entry->task.get()) : nullptr;
    return task ? &task->snapshot() : nullptr;
}
void GameSession::attachPasswordBreaker(TaskHandle handle, std::shared_ptr<PasswordTaskPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<PasswordTask *>(entry->task.get()) : nullptr;
    require(task, "Password task handle is stale or foreign");
    task->attach(std::move(view));
}
UserIdPasswordTarget GameSession::openUserIdPasswordTarget(std::shared_ptr<PasswordTargetPresentation> view) {
    require(_state && _state->bootComplete && _state->connected && _state->route.size() >= 2 && _tasks &&
                _tasks->active() && view && view->active() && _authentication && _authentication->checkActive(),
            "UserID target requires a current form");
    return UserIdPasswordTarget(std::make_shared<PasswordTargetState>(PasswordTargetState{
        this, _tasks, std::move(view), _state->route, _state->profile.registration, _accessEpoch, true}));
}
bool GameSession::targetPasswordBreaker(TaskHandle handle, const UserIdPasswordTarget &target, std::string_view name) {
    nameInput(name);
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<PasswordTask *>(entry->task.get()) : nullptr;
    require(task && _tasks->active() && _tasks->selected() == handle && currentPasswordTarget(target._state),
            "Password targeting requires a selected current task and form");
    try {
        return task->target(target._state, name);
    } catch (...) {
        task->retireAfterError();
        throw;
    }
}
} // namespace HackerElite
