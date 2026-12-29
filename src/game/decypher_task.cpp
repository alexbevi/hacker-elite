// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/decypher_task.h"
#include "game/game_session.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
constexpr std::string_view windowFlow = "hacker-elite:tasks.decypher-window-flow";

std::unique_ptr<BehaviorInstance> activateWindowFlow(const ContentSet &content, const ScriptCancellation &token) {
    const auto selected = content.behavior(windowFlow);
    const auto &exports = selected.declaration.exports;
    const auto choose = exports.find("choose");
    using enum ScriptKind;
    require(selected.requirements.contains("decypher-window-flow-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && choose != exports.end() &&
                choose->second.arguments == std::vector{String, Boolean, Boolean} &&
                choose->second.result == String,
            "Invalid Decypher window flow contract");
    return content.activate(windowFlow, {}, token);
}
} // namespace
class GameSession::DecypherTask final : public Task {
  public:
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::Decypher; }
    std::string_view targetKind() const noexcept override { return "decypher"; }
    DecypherTask(GameSession &session, const ContentSet &content, float version)
        : _session(session), _registry(session._tasks), _revision(session._revision),
          _token(std::make_shared<std::atomic_bool>(false)), _rule(content, _token),
          _windowFlow(activateWindowFlow(content, _token)), _version(version) {}
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _token->store(true); }
    const DecypherState &state() const { return _state; }
    bool current() const {
        const auto registry = _registry.lock();
        return !_token->load() && registry && registry == _session._tasks && registry->active() &&
               _session._state && _session._state->bootComplete && _session._revision == _revision &&
               registry->record(_handle);
    }
    void attach(std::shared_ptr<DecypherPresentation> view) {
        require(current() && !_busy && _serial != UINT64_MAX, "Decypher attachment is stale or reentered");
        _view = std::move(view);
        ++_serial;
    }
    void target() { evaluate(0, true); }
    void tick(std::int32_t units) override { evaluate(units, false); }

  private:
    void evaluate(std::int32_t units, bool targeting) {
        if (!current())
            return;
        const auto view = _view.lock();
        if (!view || !view->active()) {
            require(!targeting, "Decypher targeting requires its visible window");
            return;
        }
        require(!_busy && _serial != UINT64_MAX, "Decypher work is reentered or exhausted");
        _busy = true;
        struct Leave {
            bool &value;
            ~Leave() { value = false; }
        } leave{_busy};
        const auto registry = _registry.lock();
        if (targeting)
            require(registry->selected() == _handle, "Decypher targeting requires the selected task");
        const auto serial = _serial, access = _session._accessEpoch;
        const auto owner = _session._security;
        const auto epoch = owner ? owner->_epoch : 0;
        const auto before = targeting ? std::optional(*_session._state) : std::nullopt;
        const auto selected = registry->selected();
        const auto grid = view->grid();
        const bool gridActive = grid && grid->active();
        constexpr std::array phases{"idle", "work", "finished"};
        const std::array<ScriptValue, 3> facts{
            std::string(phases.at(static_cast<std::size_t>(_state.phase))), targeting, gridActive,
        };
        std::string action;
        try {
            action = std::get<std::string>(_windowFlow->invoke("choose", facts, _token));
        } catch (...) {
            throw std::runtime_error("Decypher window flow evaluation failed: " + _windowFlow->provider());
        }
        if (action == "hold")
            return;

        const bool retire = action == "close";
        const bool attach = action == "attach";
        const bool update = action == "update";
        const bool confirm = action == "confirm";
        require((retire && !targeting) ||
                    (attach && targeting && _state.phase == DecypherPhase::Idle) ||
                    (confirm && targeting && _state.phase != DecypherPhase::Idle) ||
                    (update && !targeting && _state.phase == DecypherPhase::Work),
                "Invalid Decypher window action");
        auto next = _state;
        std::optional<DecypherPosition> position;
        std::optional<CypherTarget> scope;
        std::optional<SessionSecurityChange> security;
        std::unique_ptr<DecypherCells> cells;
        SessionRandomState random = _session._state->randomSeed;
        if (!retire) {
            require(gridActive, "Decypher requires its current cypher page");
            require(_session.security(), "Decypher requires current connection security");
            scope.emplace(_session.openCypherTarget(grid));
            if (attach) {
                const auto difficulty = _session.cypherDifficulty();
                const auto *description = _session.securityComputer();
                require(difficulty && description,
                        "Decypher target metadata is unavailable");
                const bool monitor = std::ranges::any_of(description->systems, [](const auto &s) {
                    return s.type == 4 && s.enabled && !s.bypassed;
                });
                const auto result = _rule.target(*difficulty, monitor, SessionRandom(random));
                next = {DecypherPhase::Work, result.required, 0};
                random = result.random.state();
                position = grid->anchor();
                if (result.trace) {
                    auto candidate = *before;
                    candidate.randomSeed = random;
                    security.emplace(_session.prepareSecurity(SecurityEvent::TraceRequest, candidate));
                }
            } else if (update) {
                const auto result = _rule.advance(
                    {_state.required, _state.completed, units, _version, 420 - grid->unlocked()});
                next.completed = result.completed;
                if (result.outcome == DecypherOutcome::Complete)
                    next.phase = DecypherPhase::Finished;
                cells = grid->prepareLocks(result.locked);
                require(bool(cells), "Missing Decypher cell preparation");
            }
        }
        auto presentation = view->prepare(
            {.before = _state, .after = next, .position = position, .work = update, .retired = retire});
        require(bool(presentation), "Missing Decypher window preparation");
        require(current() && _serial == serial && _session._accessEpoch == access &&
                    _session._security == owner && (!owner || owner->_epoch == epoch) &&
                    (!before || _session._state->sameWorld(*before)) && _view.lock() == view &&
                    view->active() && registry->selected() == selected && view->grid() == grid &&
                    (bool(grid && grid->active()) == gridActive) &&
                    (!scope || (_session.security() && _session.currentCypherTarget(scope->_state))) &&
                    (!position || grid->anchor() == *position) && (!cells || cells->current()) &&
                    presentation->current() && (!security || _session.currentSecurity(*security)),
                "Decypher publication is stale or cancelled");
        if (retire) {
            auto reason = TaskRetirement::RuleRetired;
            if (_state.phase == DecypherPhase::Finished)
                reason = TaskRetirement::Finished;
            else if (!gridActive)
                reason = TaskRetirement::SourceLost;
            require(registry->remove(_handle, reason), "Decypher disappeared during retirement");
        } else if (targeting)
            registry->completeTarget(_handle);
        if (security)
            _session.commitSecurity(*security);
        else if (targeting)
            _session._state->randomSeed = random;
        _state = next;
        ++_serial;
        if (cells)
            cells->publish();
        presentation->publish();
    }
    GameSession &_session;
    std::weak_ptr<TaskRegistry> _registry;
    std::uint64_t _revision, _serial = 0;
    std::shared_ptr<std::atomic_bool> _token;
    DecypherRule _rule;
    std::unique_ptr<BehaviorInstance> _windowFlow;
    float _version;
    TaskHandle _handle;
    DecypherState _state;
    std::weak_ptr<DecypherPresentation> _view;
    bool _busy = false;
};
TaskHandle GameSession::addDecypherTask(const ContentSet &content, const FileData &program) {
    require(usesGameplay(content), "Decypher launch requires active gameplay content");
    auto task = std::make_unique<DecypherTask>(*this, content, program.version);
    auto *payload = task.get();
    const auto handle = _tasks->add(program.title, program.version, std::move(task));
    payload->bind(handle);
    return handle;
}
const DecypherState *GameSession::decypher(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const DecypherTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachDecypher(TaskHandle handle, std::shared_ptr<DecypherPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<DecypherTask *>(entry->task.get()) : nullptr;
    require(task, "Decypher handle is stale or foreign");
    task->attach(std::move(view));
}
void GameSession::targetDecypher(TaskHandle handle) {
    const auto registry = _tasks;
    const auto entry = registry ? registry->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<DecypherTask *>(entry->task.get()) : nullptr;
    require(task, "Decypher handle is stale or foreign");
    try {
        task->target();
    } catch (...) {
        try {
            if (registry->active())
                registry->remove(handle, TaskRetirement::Failed);
            else
                registry->cancel();
        } catch (...) {
            registry->cancel();
        }
        throw;
    }
}
} // namespace HackerElite
