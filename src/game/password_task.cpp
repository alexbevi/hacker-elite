// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/password_task.h"
#include "game/access_codes.h"
#include "game/game_session.h"
#include "game/high_security.h"
#include <nlohmann/json.hpp>
#include <sstream>
#include <type_traits>

namespace HackerElite {
struct PasswordTargetState {
    const GameSession *owner;
    std::weak_ptr<TaskRegistry> registry;
    std::weak_ptr<PasswordTargetPresentation> view;
    std::vector<std::string> route;
    AgentRegistration registration;
    std::uint64_t epoch;
    PasswordTargetKind kind;
    std::optional<std::weak_ptr<HighSecurityPresentation>> child;
    std::optional<std::uint32_t> lanPage;
    bool live = true;
};
PasswordTarget::~PasswordTarget() { close(); }
PasswordTarget &PasswordTarget::operator=(PasswordTarget &&other) noexcept {
    if (this != &other) {
        close();
        _state = std::move(other._state);
    }
    return *this;
}
void PasswordTarget::close() noexcept {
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
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::PasswordBreaker; }
    std::string_view targetKind() const noexcept override { return "password-breaker"; }
    PasswordTask(GameSession &session, const ContentSet &content, bool dictionary, const Resources::Reader &resources)
        : _session(session), _content(content), _registry(session._tasks),
          _token(std::make_shared<std::atomic_bool>(false)) {
        if (dictionary) {
            const auto bytes = resources.read("data/wordlist.txt");
            std::istringstream words(std::string(bytes.begin(), bytes.end()));
            words.imbue(std::locale::classic());
            for (std::string word; words >> word;) _words.push_back(std::move(word));
            _dictionary = content.activate("hacker-elite:tasks.dictionary-hacker", {}, _token);
            _snapshot.dictionaryPercent = 0;
        } else {
            _rule = std::make_unique<PasswordBreakerRule>(content, _token);
        }
    }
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
    bool target(const std::shared_ptr<PasswordTargetState> &scope, std::optional<std::string_view> entered) {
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
        const std::string name(!entered ? "" : entered->empty() ? "admin" : *entered);
        const auto field = scope->view.lock();
        require(bool(field), "Password target field is missing");
        std::optional<RemoteCredential> credential;
        if (entered) {
            const auto &registration = _session._state->profile.registration;
            const auto registeredName = _dictionary ? std::string_view{} : registration.name;
            const auto registeredCode = _dictionary ? std::string_view{} : registration.password;
            credential = _session._authentication->credential(scope->route.back(), name, registeredName, registeredCode);
        }
        const auto fallbackName = entered && entered->empty() ? std::optional<std::string_view>(name) : std::nullopt;
        if (entered && !credential) {
            auto fieldCommit = field->prepare(fallbackName, {});
            prepared(fieldCommit);
            auto windowCommit =
                window->prepare({_snapshot, PasswordBreakerStatus::Retired, 0, PasswordPresentationPhase::Target});
            prepared(windowCommit);
            check(revision, random, scope);
            require(_registry.lock()->remove(_handle, TaskRetirement::TargetRejected), "Password task disappeared during retirement");
            fieldCommit->publish();
            windowCommit->publish();
            return false;
        }
        const auto *challenge = entered ? nullptr : _session.passwordScreenChallenge();
        std::string secret = entered ? credential->code : challenge->password;
        const auto difficulty = entered ? credential->difficulty : challenge->difficulty;
        auto protocol = entered ? userIdAccessCode(credential->name, secret) : passwordAccessCode(secret);
        // A retarget is an explicit fresh value-driven evaluation. Its context
        // stays private until all presentation and lifetime checks succeed.
        std::unique_ptr<PasswordBreakerRule> rule;
        PasswordBreakerEvaluation result{{}, SessionRandom(random), PasswordBreakerStatus::Active, 0};
        if (!_dictionary) {
            rule = std::make_unique<PasswordBreakerRule>(_content, _token);
            result = entered ? rule->target(secret, difficulty, credential->security, _snapshot.progress.locked,
                                            SessionRandom(random))
                             : rule->password(secret, difficulty, _snapshot.progress.locked, SessionRandom(random));
        }
        PasswordTaskSnapshot next{true, std::move(result.progress), _dictionary ? std::string{} : secret,
                                  _snapshot.dictionaryPercent};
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
            field->prepare(fallbackName, complete ? std::optional<std::string_view>(secret) : std::nullopt);
        prepared(fieldCommit);
        auto windowCommit =
            window->prepare({next, result.status, result.lockedEvents, PasswordPresentationPhase::Target});
        prepared(windowCommit);
        check(revision, random, scope);
        require(!before || *before == _session._state->codes, "Remembered codes changed during password preparation");
        if (complete || result.status == PasswordBreakerStatus::Retired)
            require(_registry.lock()->remove(_handle, complete ? TaskRetirement::Finished : TaskRetirement::RuleRetired),
                    "Password task disappeared during retirement");
        else if (_session._tasks->selected() == _handle) _session._tasks->completeTarget(_handle);
        if (security) _session.commitSecurity(*security);
        else _session._state->randomSeed = result.random.state();
        _snapshot = std::move(next);
        _secret = std::move(secret);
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
            _registry.lock()->remove(_handle, TaskRetirement::SourceLost);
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
        auto cursor = _cursor;
        PasswordBreakerEvaluation result{{}, SessionRandom(random), PasswordBreakerStatus::Active, 0};
        auto percent = _snapshot.dictionaryPercent;
        if (_dictionary) {
            if (units <= 0) return;
            result.status = scanDictionary(units, cursor);
            if (!_words.empty()) percent = static_cast<int>(100ULL * cursor / _words.size());
        } else {
            result = _rule->advance(_secret, _snapshot.progress, {units, true, true}, SessionRandom(random));
        }
        PasswordTaskSnapshot next{true, std::move(result.progress), _dictionary ? std::string{} : _secret, percent};
        std::optional<std::vector<SessionCode>> before, codes;
        std::unique_ptr<PasswordPresentationCommit> fieldCommit;
        if (result.status == PasswordBreakerStatus::Complete) {
            before = _session._state->codes;
            codes = discoveredCodes(scope, _protocol);
            auto field = scope->view.lock();
            require(bool(field), "Password target field is missing");
            fieldCommit = field->prepare({}, _secret);
            prepared(fieldCommit);
        }
        auto windowCommit = window->prepare({next, result.status, result.lockedEvents});
        prepared(windowCommit);
        check(revision, random, scope);
        require(!before || *before == _session._state->codes, "Remembered codes changed during password preparation");
        if (result.status == PasswordBreakerStatus::Complete || result.status == PasswordBreakerStatus::Retired) {
            // Removal can invoke the selected CPU policy. Do it before the
            // no-throw world/view publication; its bindings cannot mutate world data.
            const auto reason = result.status == PasswordBreakerStatus::Complete ? TaskRetirement::Finished : TaskRetirement::RuleRetired;
            require(_registry.lock()->remove(_handle, reason), "Password task disappeared during retirement");
        }
        _snapshot = std::move(next);
        _session._state->randomSeed = result.random.state();
        _cursor = cursor;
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
                if (registry->active()) registry->remove(_handle, TaskRetirement::Failed);
                else registry->cancel();
            }
        } catch (...) {
            registry->cancel();
        }
    }

  private:
    PasswordBreakerStatus scanDictionary(std::int32_t units, std::size_t &cursor) const {
        const auto batch = std::get<std::int64_t>(_dictionary->invoke("batch", {}, _token));
        require(batch > 0 && batch <= INT32_MAX, "Invalid Dictionary Hacker batch size");
        const auto budget = static_cast<std::uint64_t>(units) * static_cast<std::uint64_t>(batch);
        const auto remaining = _words.size() - cursor;
        const auto end = cursor + static_cast<std::size_t>(std::min<std::uint64_t>(budget, remaining));
        while (cursor < end) {
            if (_words[cursor++] == _secret) return PasswordBreakerStatus::Complete;
        }
        // A partial final batch still consumes its CPU unit. A subsequent unit
        // retires the task at the start, before trying another word.
        const auto usedUnits = (remaining + static_cast<std::uint64_t>(batch) - 1) / batch;
        return static_cast<std::uint64_t>(units) > usedUnits ? PasswordBreakerStatus::Retired
                                                             : PasswordBreakerStatus::Active;
    }
    std::vector<SessionCode> discoveredCodes(const std::shared_ptr<PasswordTargetState> &scope,
                                             const std::string &protocol) const {
        auto candidate = *_session._state;
        const auto address = scope->kind == PasswordTargetKind::PasswordScreen
            ? _session.passwordScreenKey() : std::string_view(scope->route.back());
        const auto lanNode = scope->kind == PasswordTargetKind::PasswordScreen
            ? _session.passwordScreenNodeScope() : std::nullopt;
        candidate.rememberCode({std::string(address), protocol, lanNode});
        candidate.validate(_content);
        return std::move(candidate.codes);
    }
    void check(std::uint64_t revision, SessionRandomState random, const std::shared_ptr<PasswordTargetState> &scope) const {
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
    std::unique_ptr<BehaviorInstance> _dictionary;
    std::vector<std::string> _words;
    std::size_t _cursor = 0;
    std::weak_ptr<PasswordTaskPresentation> _view;
    std::weak_ptr<PasswordTargetState> _target;
    std::string _secret;
    std::string _protocol;
    PasswordTaskSnapshot _snapshot;
    TaskHandle _handle;
    std::uint64_t _revision = 0;
    bool _busy = false;
};
static_assert(std::is_nothrow_move_assignable_v<PasswordTaskSnapshot>);
static_assert(std::is_nothrow_move_assignable_v<std::string>);
bool GameSession::currentPasswordTarget(const std::shared_ptr<PasswordTargetState> &target) const {
    if (!target || !target->live || target->owner != this || target->registry.lock() != _tasks || !_state ||
        !_state->bootComplete || !_state->connected || _state->route.size() < 2 || _state->route != target->route ||
        _state->profile.registration != target->registration || !_authentication ||
        !_authentication->checkActive() || !_authentication->matchesWorld(_state->companyWorld, _state->initializedWorld, _state->criminal))
        return false;
    if (_accessEpoch != target->epoch && (!target->lanPage || !retainsLanPage(*target->lanPage)))
        return false;
    if (target->kind == PasswordTargetKind::PasswordScreen) {
        const auto *computer = _state->computerAt(target->route.back());
        if (!computer || !passwordScreenChallenge()) return false;
        const bool lanPassword = lanPasswordNode() != nullptr;
        const auto role = _state->initializedWorld ? _state->initializedWorld->role(computer->address) : std::nullopt;
        const bool scopedStandalone = isScopedPasswordRole(role) || computer->layout == ComputerLayout::PlotPersonal;
        if (scopedStandalone && highSecurityRequired()) return false;
        if (scopedStandalone || lanPassword || hasBankAdministration(*_state, computer->address) || lanMainServerPage() || lanAuthenticationPage()) {
            const auto *requirements = highSecurityRequirements(*_state);
            const auto source = target->child ? target->child->lock() : nullptr;
            if (!source || !source->active() || !source->belongsTo(*this) || source->challenge()!=SecurityChallengeKind::Password ||
                (!scopedStandalone && !lanPassword && (!requirements ||
                 std::ranges::none_of(*requirements,[](const auto &v){return v.kind==SecurityChallengeKind::Password;})))) return false;
        } else if (target->child || highSecurityRequired() || role != InitializedComputerRole::InterNic) return false;
    }
    const auto view = target->view.lock();
    return view && view->active();
}
TaskHandle GameSession::addPasswordTask(const ContentSet &content, const FileData &program, bool dictionary,
                                        Resources::Reader resources) {
    require(usesGameplay(content), "Password launch requires the active gameplay selection");
    auto task = std::make_unique<PasswordTask>(*this, content, dictionary, resources);
    auto *payload = task.get();
    const auto handle = _tasks->add(program.title, program.version, std::move(task));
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
PasswordTarget GameSession::openUserIdPasswordTarget(std::shared_ptr<PasswordTargetPresentation> view) {
    return openPasswordTarget(std::move(view), PasswordTargetKind::UserId);
}
PasswordTarget GameSession::openPasswordScreenTarget(std::shared_ptr<PasswordTargetPresentation> view,
        std::shared_ptr<HighSecurityPresentation> child) {
    return openPasswordTarget(std::move(view), PasswordTargetKind::PasswordScreen, std::move(child));
}
PasswordTarget GameSession::openPasswordTarget(std::shared_ptr<PasswordTargetPresentation> view, PasswordTargetKind kind,
        std::shared_ptr<HighSecurityPresentation> child) {
    require(_state && _state->bootComplete && _state->connected && _state->route.size() >= 2 && _tasks &&
                _tasks->active() && view && view->active() && _authentication && _authentication->checkActive(),
            "Password target requires a current form");
    auto state = std::make_shared<PasswordTargetState>(PasswordTargetState{
        this, _tasks, std::move(view), _state->route, _state->profile.registration, _accessEpoch, kind, {}, {}, true});
    if (child) state->child = std::move(child);
    if (kind == PasswordTargetKind::PasswordScreen) {
        const auto *node = lanPasswordNode();
        if (!node) node = lanAuthenticationPage();
        if (!node) node = lanMainServerPage();
        if (node) state->lanPage = node->id;
        require(currentPasswordTarget(state), "Password-only target requires its current supported screen");
    }
    return PasswordTarget(std::move(state));
}
bool GameSession::targetPasswordBreaker(TaskHandle handle, const PasswordTarget &target, std::string_view name) {
    nameInput(name);
    return targetPasswordTask(handle, target._state, name);
}
bool GameSession::targetPasswordBreaker(TaskHandle handle, const PasswordTarget &target) {
    return targetPasswordTask(handle, target._state, {});
}
bool GameSession::targetPasswordTask(TaskHandle handle, const std::shared_ptr<PasswordTargetState> &target,
                                    std::optional<std::string_view> name) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<PasswordTask *>(entry->task.get()) : nullptr;
    require(task && _tasks->active() && _tasks->selected() == handle && currentPasswordTarget(target) &&
                name.has_value() == (target->kind == PasswordTargetKind::UserId),
            "Password targeting requires a selected current task and form");
    try {
        return task->target(target, name);
    } catch (...) {
        task->retireAfterError();
        throw;
    }
}
} // namespace HackerElite
