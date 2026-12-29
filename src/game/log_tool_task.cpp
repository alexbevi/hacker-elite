// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/log_tool_task.h"
#include "game/game_session.h"
#include "debug/error_report.h"
#include "debug/log.h"
#include <algorithm>
#include <array>
#include <type_traits>

namespace HackerElite {
namespace {
constexpr std::string_view reselectionTarget = "hacker-elite:tasks.log-tool-reselect";

void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
class LogToolReselection {
  public:
    LogToolReselection(const ContentSet &content, const ScriptCancellation &token) {
        const auto selected = content.behavior(reselectionTarget);
        const auto &exports = selected.declaration.exports;
        const auto pickup = exports.find("pickup");
        const auto select = exports.find("select_pickup");
        _modern = select != exports.end();

        using enum ScriptKind;
        require(selected.requirements.contains("log-tool-reselect-v1") && !selected.declaration.stateSchema &&
                    exports.size() == (_modern ? 2u : 1u) && pickup != exports.end() &&
                    pickup->second.arguments == std::vector{Boolean, Boolean, Boolean} &&
                    pickup->second.result == Boolean,
                "Invalid log tool reselection contract");
        if (_modern) {
            require(selected.requirements.contains("log-tool-reselect-v2") &&
                        select->second.arguments == std::vector{Boolean, Boolean, Boolean, Boolean, Boolean} &&
                        select->second.result == Boolean,
                    "Invalid log tool pickup selection contract");
        }
        _rule = content.activate(reselectionTarget, {}, token);
    }

    struct Facts {
        bool sourceBound, finished, resetting, retired, eligible;
    };

    bool requestsPickup(const Facts &work, const ScriptCancellation &token) {
        const bool canPublish = !work.retired && work.eligible;
        if (!_modern && !canPublish) return false;
        const std::array<ScriptValue, 5> facts{work.sourceBound, work.finished, work.resetting, work.retired, work.eligible};
        const auto result = _modern ? _rule->invoke("select_pickup", facts, token)
                                    : _rule->invoke("pickup", std::span(facts).first<3>(), token);
        const bool pickup = std::get<bool>(result);
        require(!pickup || canPublish, "Log tool requested pickup without a live eligible target");
        return pickup;
    }

  private:
    std::unique_ptr<BehaviorInstance> _rule;
    bool _modern = false;
};

struct TargetCommit final : LogToolTargetCommit {
    bool result;
    std::function<void(const std::function<void()> &)> operation;
    TargetCommit(bool outcome, std::function<void(const std::function<void()> &)> publish)
        : result(outcome), operation(std::move(publish)) {}
    bool admitted() const override { return result; }
    void commit(const std::function<void()> &publish) override {
        require(bool(operation), "Consumed Log tool target");
        auto pending = std::move(operation);
        pending(publish);
    }
};
template <class Bank> std::size_t originals(const Bank &bank) {
    return std::ranges::count_if(bank.entries(), [](const auto &pair) { return pair.original.has_value(); });
}
struct DeletionTool {
    static constexpr std::string_view kind = "log-deleter";
    static constexpr auto targetOutcome = LogTargetOutcome::Deleter;
    static constexpr auto window = TaskWindowKind::LogDeleter;
    using Work = LogDeletionWork;
    using Phase = LogDeletionPhase;
    using Outcome = LogDeletionOutcome;
    using Sample = LogDeletionSample;
    using Result = LogDeletionResult;
    using Rule = LogDeleterRule;
    using Presentation = LogDeleterPresentation;
    static constexpr const char *event = "Log deletion";
    static auto outcomeName(Outcome value) { return logDeletionOutcomeName(value); }
    static Result advance(Rule &rule, const AccessLogBank &bank, const Work &work, float version,
                          std::int32_t units, const SessionState &before) {
        std::vector<std::string> locations;
        for (const auto &host : before.hosts)
            locations.push_back(host.address);
        return rule.advance(bank, work, version, units, before.connected, before.randomSeed, locations);
    }
    static bool needsPublication(const Result &result, const AccessLogBank &bank, SessionRandomState seed) {
        return result.bank != bank || !result.edits.empty() || result.randomSeed != seed;
    }
    static void apply(SessionState &state, const LogBankReference &source, const Result &result,
                      const ContentSet &content) {
        applyLogDeletion(state, source, result, content);
    }
    static auto seed(const Result &result, SessionRandomState) { return result.randomSeed; }
    static Sample sample(const Work &work, std::size_t extent, Outcome outcome) {
        return {work, extent, outcome};
    }
    static bool finished(const Sample &sample) {
        return sample.work.phase == Phase::Finished &&
               (sample.outcome == Outcome::Modified || sample.outcome == Outcome::Compacted);
    }
    static void reportEdits(const Result &result, TaskHandle task, const std::string &provider) {
        for (const auto &edit : result.edits)
            HE_DEBUG(2, Debug::Component::Tracing,
                     "Log deletion edit committed task=%llu operation=%d slot=%d source-slot=%d provider=%s",
                     static_cast<unsigned long long>(task.instance), int(edit.kind), edit.slot, edit.source,
                     provider.c_str());
    }
};
struct RecoveryTool {
    static constexpr std::string_view kind = "log-undeleter";
    static constexpr auto targetOutcome = LogTargetOutcome::Undeleter;
    static constexpr auto window = TaskWindowKind::LogUndeleter;
    using Work = LogRecoveryWork;
    using Phase = LogRecoveryPhase;
    using Outcome = LogRecoveryOutcome;
    using Sample = LogRecoverySample;
    using Result = LogRecoveryResult;
    using Rule = LogUndeleterRule;
    using Presentation = LogUndeleterPresentation;
    static constexpr const char *event = "Log recovery";
    static auto outcomeName(Outcome value) { return logRecoveryOutcomeName(value); }
    static Result advance(Rule &rule, const AccessLogBank &bank, const Work &work, float version,
                          std::int32_t units, const SessionState &before) {
        return rule.advance(bank, work, version, units, before.connected);
    }
    static bool needsPublication(const Result &result, const AccessLogBank &bank, SessionRandomState) {
        return result.bank != bank || result.restoredSlot.has_value();
    }
    static void apply(SessionState &state, const LogBankReference &source, const Result &result,
                      const ContentSet &) {
        applyLogRecovery(state, source, result);
    }
    static auto seed(const Result &, SessionRandomState value) { return value; }
    static Sample sample(const Work &work, std::size_t, Outcome outcome) { return {work, outcome}; }
    static bool finished(const Sample &sample) { return sample.outcome == Outcome::Restored; }
    static void reportEdits(const Result &result, TaskHandle task, const std::string &provider) {
        if (result.restoredSlot)
            HE_DEBUG(2, Debug::Component::Tracing,
                     "Log recovery edit committed task=%llu slot=%d provider=%s",
                     static_cast<unsigned long long>(task.instance), *result.restoredSlot, provider.c_str());
    }
};
} // namespace
template <class Tool> class GameSession::LogToolTask final : public Task {
    using Work = typename Tool::Work;
    using Phase = typename Tool::Phase;
    using Outcome = typename Tool::Outcome;
    using Sample = typename Tool::Sample;
    using Result = typename Tool::Result;
    using Presentation = typename Tool::Presentation;

  public:
    TaskWindowKind windowKind() const noexcept override { return Tool::window; }
    std::string_view targetKind() const noexcept override { return Tool::kind; }
    LogTargetBinding logTargetBinding() const noexcept override {
        return {Tool::targetOutcome, &GameSession::prepareLogToolTarget<Tool>};
    }
    LogToolTask(GameSession &session, const ContentSet &content, float version)
        : _session(session), _content(content), _registry(session._tasks), _revision(session._revision),
          _token(std::make_shared<std::atomic_bool>(false)), _rule(content, _token),
          _reselection(content, _token), _version(version) {}
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override {
        if (!_reportedRetirement)
            report(1, "stopped", "task-retired");
        _reportedRetirement = true;
        _token->store(true);
    }
    const Work &state() const { return _state; }
    bool current() const {
        const auto registry = _registry.lock();
        return !_token->load() && registry && registry == _session._tasks && registry->active() &&
               _session._state && _session._state->bootComplete && _session._revision == _revision &&
               registry->record(_handle);
    }
    void attach(std::shared_ptr<Presentation> view) {
        require(current() && !_busy && _serial != UINT64_MAX, "Log tool attachment is stale or reentered");
        _view = std::move(view);
        ++_serial;
    }
    void tick(std::int32_t units) override {
        try {
            advance(units);
        } catch (const LogDeletionError &error) {
            failWork(error.code, error.what(), error.origin);
        } catch (...) {
            failWork();
        }
    }
    std::unique_ptr<LogToolTargetCommit> prepareTarget(std::shared_ptr<TaskRegistry::Entry> entry,
                                                       const LogBankReference &reference,
                                                       LogSelection selection) {
        require(current() && !_busy && _serial != UINT64_MAX, "Log tool target is stale or reentered");
        _busy = true;
        struct Leave {
            bool &value;
            ~Leave() { value = false; }
        } leave{_busy};
        const auto bank = captureLogBank(*_session._state, reference);
        require(bool(bank), "Log tool requires an available evidence bank");
        const auto before = *_session._state;
        const auto original = _state;
        const auto next = _rule.target(*bank, _state, _version, selection.slot);
        auto source = _source;
        if (next.outcome == Outcome::Admitted)
            source = reference;
        else
            selection.position.reset();
        const auto serial = _serial;
        const auto view = _view.lock();
        const bool visible = view && view->active();
        auto presentation = std::make_shared<std::unique_ptr<FileToolPresentationCommit>>();
        if (visible) {
            *presentation = view->prepare(
                {_state, next.work, next.outcome, _version, bank->entries().size(), selection.position});
            require(bool(*presentation), "Missing Log tool target presentation");
        }
        return std::make_unique<TargetCommit>(
            next.outcome == Outcome::Admitted,
            [this, entry = std::move(entry), before, original, next, source = std::move(source), serial, view,
             visible, presentation, selectedSlot = selection.slot,
             targetAddress = std::string(logTargetAddress(reference))](
                const std::function<void()> &publishSecurity) mutable {
                require(current() && _serial == serial && _state == original &&
                            _session._state->sameWorld(before) && _view.lock() == view &&
                            (!view || view->active() == visible) && _registry.lock()->selected() == _handle,
                        "Log tool target preparation is stale");
                publishSecurity();
                _registry.lock()->completeTarget(_handle);
                _source.swap(source);
                _state = next.work;
                ++_serial;
                if (next.outcome == Outcome::Admitted)
                    _changed = false;
                if (*presentation)
                    (*presentation)->publish();
                const auto outcome = Tool::outcomeName(next.outcome);
                HE_DEBUG(next.outcome == Outcome::Admitted ? 1 : 2, Debug::Component::Tracing,
                         "%s target task=%llu target=%s slot=%d version=%.1f provider=%s outcome=%.*s%s%s",
                         Tool::event, static_cast<unsigned long long>(_handle.instance),
                         targetAddress.c_str(), selectedSlot, double(_version), _rule.provider().c_str(),
                         int(outcome.size()), outcome.data(), _trace ? " ref=" : "",
                         _trace ? Debug::errorReferenceText(_trace).c_str() : "");
            });
    }
    void retireAfterError() noexcept {
        report(1, "failed", "target-preparation");
        _reportedRetirement = true;
        if (auto registry = _registry.lock())
            try {
                if (registry->record(_handle)) {
                    if (registry->active())
                        registry->remove(_handle, TaskRetirement::Failed);
                    else
                        registry->cancel();
                }
            } catch (...) {
                registry->cancel();
            }
    }

  private:
    [[noreturn]] void failWork(const char *code = "log-deleter.work-failed", const char *detail = "",
                              std::source_location origin = std::source_location::current()) {
        _reportedRetirement = true;
        if constexpr (std::is_same_v<Tool, DeletionTool>) {
            Debug::ErrorReport error(Debug::Component::Tracing, code, detail, _trace, origin);
            error.frames.emplace_back(std::string("Log Deleter ") + _stage + " provider=" + _rule.provider());
            error.frames.emplace_back("task " + std::to_string(_handle.instance) + " owner=" +
                                      std::to_string(_handle.owner) + " slot=" + std::to_string(_state.slot));
            throw Debug::DiagnosticError(std::move(error));
        }
        report(1, "failed", _stage);
        throw std::runtime_error(std::string(Tool::event) + " failed at " + _stage + " (" + _rule.provider() + ")");
    }
    void report(unsigned level, const char *event, const char *reason) const noexcept {
        const auto address = _source ? logTargetAddress(*_source) : std::string_view("none");
        HE_DEBUG(level, Debug::Component::Tracing,
                 "%s %s task=%llu target=%.*s slot=%d provider=%s reason=%s", Tool::event, event,
                 static_cast<unsigned long long>(_handle.instance), int(address.size()), address.data(),
                 _state.slot, _rule.provider().c_str(), reason);
    }
    void advance(std::int32_t units) {
        if (!current())
            return;
        const auto view = _view.lock();
        if (!view || !view->active())
            return;
        require(!_busy && _serial != UINT64_MAX, "Log tool work is reentered or exhausted");
        _busy = true;
        struct Leave {
            bool &value;
            ~Leave() { value = false; }
        } leave{_busy};
        const auto registry = _registry.lock();
        const auto selected = registry->selected();
        const bool eligible = registry->isLastTarget(_handle);
        const auto serial = _serial, access = _session._accessEpoch;
        const auto security = _session._security;
        const auto epoch = security ? security->_epoch : 0;
        const auto before = *_session._state;
        auto next = _state;
        auto outcome = Outcome::Unchanged;
        std::optional<SessionState> after;
        std::optional<Result> result;
        std::vector<Sample> samples;
        bool retired = false, clear = false, bankChanged = false;
        _stage = "source-resolution";
        const auto bank = _source ? captureLogBank(before, *_source) : std::nullopt;
        auto extent = bank ? bank->entries().size() : 0;
        if (_source && !bank)
            retired = true;
        else if (_source) {
            _stage = "selected-rule";
            result.emplace(Tool::advance(_rule, *bank, _state, _version, units, before));
            next = result->work;
            outcome = result->outcome;
            samples = result->samples;
            retired = outcome == Outcome::Disconnected;
            clear = next.slot == -1 && next.phase == Phase::Target;
            if (Tool::needsPublication(*result, *bank, before.randomSeed)) {
                _stage = "source-application";
                after = before;
                Tool::apply(*after, *_source, *result, _content);
                bankChanged = !after->sameWorld(before);
                after->randomSeed = Tool::seed(*result, before.randomSeed);
                after->validate(_content);
                extent = result->bank.entries().size();
            }
        }
        _stage = "reselection";
        const bool pickup = _reselection.requestsPickup(
            {.sourceBound = _source.has_value(), .finished = next.phase == Phase::Finished,
             .resetting = clear, .retired = retired, .eligible = eligible},
            _token);
        _stage = "presentation-preflight";
        auto presentation =
            view->prepare({_state, next, outcome, _version, extent, {}, pickup, retired, samples});
        require(bool(presentation), "Missing Log tool work presentation");
        bool committed = false;
        const auto publish = [&] {
            _stage = "checked-publication";
            require(!committed && current() && _serial == serial && _session._accessEpoch == access &&
                        _session._security == security && (!security || security->_epoch == epoch) &&
                        _session._state->sameWorld(before) && _view.lock() == view && view->active() &&
                        registry->selected() == selected && registry->isLastTarget(_handle) == eligible,
                    "Log tool work preparation is stale");
            if (retired) {
                report(1, "interrupted", bank ? "disconnected" : "source-unavailable");
                _reportedRetirement = true;
                require(registry->remove(_handle, bank ? TaskRetirement::Disconnected : TaskRetirement::SourceLost),
                        "Log tool disappeared during retirement");
            } else if (pickup)
                registry->select(_handle);
            if (after) {
                static_assert(std::is_nothrow_swappable_v<AccessLogBank>);
                static_assert(std::is_nothrow_swappable_v<SessionAccountLogBank>);
                using std::swap;
                if (auto *raw = findLogBank(*_session._state, *_source))
                    swap(*raw, *findLogBank(*after, *_source));
                else
                    swap(*findAccountLogBank(*_session._state, *_source),
                         *findAccountLogBank(*after, *_source));
                _session._state->randomSeed = after->randomSeed;
                _changed = _changed || bankChanged;
            }
            const auto previous = _state;
            _state = next;
            ++_serial;
            presentation->publish();
            committed = true;
            const auto final = Tool::sample(next, extent, outcome);
            const auto observations =
                samples.empty() ? std::span<const Sample>(&final, 1) : std::span<const Sample>(samples);
            auto phase = previous.phase;
            for (const auto &observation : observations) {
                if (phase != observation.work.phase)
                    HE_DEBUG(2, Debug::Component::Tracing,
                             "%s phase task=%llu before=%d after=%d provider=%s", Tool::event,
                             static_cast<unsigned long long>(_handle.instance), int(phase),
                             int(observation.work.phase), _rule.provider().c_str());
                phase = observation.work.phase;
            }
            if (bankChanged && result)
                Tool::reportEdits(*result, _handle, _rule.provider());
            const bool finished = std::ranges::any_of(observations, Tool::finished);
            if (finished && _source) {
                const auto *accepted = findLogBank(*_session._state, *_source);
                HE_DEBUG(1, Debug::Component::Tracing,
                         "%s finished task=%llu bank-changed=%d originals-total=%zu provider=%s", Tool::event,
                         static_cast<unsigned long long>(_handle.instance), int(_changed),
                         accepted ? originals(*accepted)
                                  : originals(*findAccountLogBank(*_session._state, *_source)),
                         _rule.provider().c_str());
            }
            if (clear)
                _source.reset();
        };
        if (after)
            view->publishWorld(*after, publish);
        else
            publish();
        require(committed, "Log tool publication was not performed");
    }
    GameSession &_session;
    const ContentSet &_content;
    std::weak_ptr<TaskRegistry> _registry;
    std::uint64_t _revision, _serial = 0;
    std::shared_ptr<std::atomic_bool> _token;
    typename Tool::Rule _rule;
    LogToolReselection _reselection;
    float _version;
    TaskHandle _handle;
    Work _state;
    std::optional<LogBankReference> _source;
    std::weak_ptr<Presentation> _view;
    const char *_stage = "work";
    const Debug::ErrorReference _trace = std::is_same_v<Tool, DeletionTool> ? Debug::nextErrorReference() : 0;
    bool _busy = false, _changed = false, _reportedRetirement = false;
};
TaskHandle GameSession::addLogDeleterTask(const ContentSet &content, const FileData &program) {
    require(usesGameplay(content), "Log tool launch requires active gameplay content");
    auto task = std::make_unique<LogToolTask<DeletionTool>>(*this, content, program.version);
    auto *payload = task.get();
    const auto handle = _tasks->add(program.title, program.version, std::move(task));
    payload->bind(handle);
    return handle;
}
const LogDeletionWork *GameSession::logDeleter(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const LogToolTask<DeletionTool> *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachLogDeleter(TaskHandle handle, std::shared_ptr<LogDeleterPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<LogToolTask<DeletionTool> *>(entry->task.get()) : nullptr;
    require(task, "Log tool handle is stale or foreign");
    task->attach(std::move(view));
}
TaskHandle GameSession::addLogUndeleterTask(const ContentSet &content, const FileData &program) {
    require(usesGameplay(content), "Log tool launch requires active gameplay content");
    auto task = std::make_unique<LogToolTask<RecoveryTool>>(*this, content, program.version);
    auto *payload = task.get();
    const auto handle = _tasks->add(program.title, program.version, std::move(task));
    payload->bind(handle);
    return handle;
}
const LogRecoveryWork *GameSession::logUndeleter(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const LogToolTask<RecoveryTool> *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachLogUndeleter(TaskHandle handle, std::shared_ptr<LogUndeleterPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<LogToolTask<RecoveryTool> *>(entry->task.get()) : nullptr;
    require(task, "Log tool handle is stale or foreign");
    task->attach(std::move(view));
}
class GameSession::LogModifierTask final : public Task {
    struct Target {
        LogBankReference source;
        std::size_t slot;
        std::variant<AccessLogPair, SessionAccountLogPair> pair;
        std::uint64_t access;
    };
    struct Operation {
        bool &busy;
        explicit Operation(bool &flag) : busy(flag) {
            require(!busy, "Log Modifier operation reentered");
            busy = true;
        }
        ~Operation() { busy = false; }
        Operation(const Operation &) = delete;
        Operation &operator=(const Operation &) = delete;
    };

  public:
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::LogModifier; }
    std::string_view targetKind() const noexcept override { return "log-modifier"; }
    LogTargetBinding logTargetBinding() const noexcept override {
        return {LogTargetOutcome::Modifier, &GameSession::prepareLogModifierTarget};
    }
    LogModifierTask(GameSession &session, const ContentSet &content, float version)
        : _session(session), _content(content), _registry(session._tasks), _revision(session._revision),
          _rule(content, _cancellation), _version(version) {}
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _cancellation->store(true); }
    const LogModifierState &state() const { return _state; }
    void attach(std::shared_ptr<LogModifierPresentation> view) {
        require(current() && !_busy, "Log Modifier view is stale");
        _view = std::move(view);
        ++_serial;
    }

    std::unique_ptr<LogToolTargetCommit> prepareTarget(std::shared_ptr<TaskRegistry::Entry> entry,
                                                       const LogBankReference &source, LogSelection selection) {
        Operation operation(_busy);
        const auto view = _view.lock();
        require(current(), "Log Modifier target is stale");
        const auto serial = _serial;
        const auto slot = static_cast<std::size_t>(selection.slot);
        std::optional<Target> target;
        LogModifierState editor{LogModifierPhase::Editing, std::nullopt};
        auto prepared = std::make_shared<std::unique_ptr<FileToolPresentationCommit>>();
        if (view && view->active()) {
            const auto &world = *_session._state;
            const auto *bank = findLogBank(world, source);
            const auto *account = bank ? nullptr : findAccountLogBank(world, source);
            const auto *raw = bank && slot < bank->entries().size() ? &bank->entries()[slot] : nullptr;
            const auto *mixed = account && slot < account->size() ? &account->entries()[slot] : nullptr;
            const bool visible = (raw && raw->visible) || (mixed && mixed->visible);
            if (_rule.admitsTarget(_state.phase, visible)) {
                if (raw) {
                    const auto &row = *raw->visible;
                    target = Target{source, slot, *raw, _session._accessEpoch};
                    editor.draft = LogModificationDraft{row.type, row.source, row.data[0].value_or("")};
                } else {
                    target = Target{source, slot, *mixed, _session._accessEpoch};
                    if (const auto *row = std::get_if<AccessLog>(&*mixed->visible)) {
                        editor.draft = LogModificationDraft{row->type, row->source, row->data[0].value_or("")};
                    } else {
                        const auto &catalogRow = std::get<SessionAccountLog>(*mixed->visible);
                        editor.draft = LogModificationDraft{catalogRow.type, catalogRow.source,
                            formatSessionText(_content, "en", catalogRow.description)};
                    }
                }
                *prepared = view->prepare(editor, selection.position);
                require(bool(*prepared), "Missing Log Modifier editor presentation");
            }
        }
        return std::make_unique<TargetCommit>(target.has_value(),
            [this, entry = std::move(entry), serial, view, target = std::move(target),
             editor = std::move(editor), prepared](const std::function<void()> &publishSecurity) mutable {
                Operation operation(_busy);
                require(current() && _serial == serial && _view.lock() == view &&
                            (!target || (view->active() && rowMatches(*_session._state, *target))),
                        "Log Modifier target became stale");
                publishSecurity();
                _registry.lock()->completeTarget(_handle);
                if (target) {
                    _target = std::move(target);
                    _state = std::move(editor);
                    ++_serial;
                    (*prepared)->publish();
                }
            });
    }

    bool commitDraft(LogModificationDraft draft) {
        Operation operation(_busy);
        const auto view = _view.lock();
        if (!current() || !view || !view->active() || _state.phase != LogModifierPhase::Editing ||
            !canEdit())
            return false;
        const auto bank = captureLogBank(*_session._state, _target->source);
        require(bool(bank), "Log Modifier source disappeared");
        auto work = _rule.commit(*bank, _target->slot, _version, std::move(draft));
        if (!work)
            return false;
        const SessionState before = *_session._state;
        const auto security = _session._security;
        const auto epoch = security ? security->_epoch : 0;
        LogModifierState next{LogModifierPhase::Working, work->draft, work->remaining, work->remaining};
        auto prepared = view->prepare(next, {});
        require(prepared && publicationCurrent(view, before, security, epoch),
                "Log Modifier commit preparation became stale");
        _work = std::move(work);
        _state = std::move(next);
        ++_serial;
        prepared->publish();
        return true;
    }

    void tick(std::int32_t units) override {
        Operation operation(_busy);
        const auto view = _view.lock();
        if (!current() || !view || !view->active())
            return;
        if (_state.phase == LogModifierPhase::Finished) {
            if (_rule.shouldRetire(units))
                _registry.lock()->remove(_handle, TaskRetirement::Finished);
            return;
        }
        if (_state.phase != LogModifierPhase::Working)
            return;
        if (!canEdit()) {
            _registry.lock()->remove(_handle, TaskRetirement::SourceLost);
            return;
        }
        const auto bank = captureLogBank(*_session._state, _target->source);
        require(bool(bank), "Log Modifier source disappeared");
        const auto result = _rule.advance(*bank, *_work, units, _session._state->connected);
        if (result.outcome == LogModificationOutcome::Idle)
            return;
        const SessionState before = *_session._state;
        const auto security = _session._security;
        const auto epoch = security ? security->_epoch : 0;
        auto next = _state;
        next.remaining = result.remaining;
        if (!next.remaining)
            next.phase = LogModifierPhase::Finished;
        auto presentation = view->prepare(next, {});
        require(bool(presentation), "Missing Log Modifier work presentation");
        bool committed = false;
        const auto publish = [&](SessionState *after = nullptr) {
            require(!committed && publicationCurrent(view, before, security, epoch),
                    "Log Modifier work preparation became stale");
            if (after) {
                using std::swap;
                if (auto *raw = findLogBank(*_session._state, _target->source))
                    swap(*raw, *findLogBank(*after, _target->source));
                else
                    swap(*findAccountLogBank(*_session._state, _target->source),
                         *findAccountLogBank(*after, _target->source));
                HE_DEBUG(2, Debug::Component::Tracing, "Log Modifier edit committed task=%llu slot=%zu",
                         static_cast<unsigned long long>(_handle.instance), _target->slot);
            }
            _work->remaining = next.remaining;
            _state = std::move(next);
            ++_serial;
            presentation->publish();
            committed = true;
        };
        if (result.bank) {
            auto after = before;
            if (auto *raw = findLogBank(after, _target->source))
                *raw = *result.bank;
            else {
                auto *account = findAccountLogBank(after, _target->source);
                *account = account->applyModification(_target->slot, *result.bank);
            }
            after.validate(_content);
            view->publishWorld(after, [&] { publish(&after); });
        } else
            publish();
        require(committed, "Log Modifier publication was not performed");
    }

  private:
    bool current() const {
        const auto registry = _registry.lock();
        return !_cancellation->load() && registry && registry == _session._tasks && registry->active() &&
               registry->record(_handle) && _session._state && _session._state->bootComplete &&
               _session._revision == _revision;
    }
    static bool rowMatches(const SessionState &world, const Target &target) {
        if (const auto *raw = std::get_if<AccessLogPair>(&target.pair)) {
            const auto *bank = findLogBank(world, target.source);
            return bank && target.slot < bank->entries().size() && bank->entries()[target.slot] == *raw;
        }
        const auto *account = findAccountLogBank(world, target.source);
        return account && target.slot < account->size() &&
               account->entries()[target.slot] == std::get<SessionAccountLogPair>(target.pair);
    }
    bool canEdit() const {
        return _target && _session._state->connected && _session._accessEpoch == _target->access &&
               rowMatches(*_session._state, *_target);
    }
    bool publicationCurrent(const std::shared_ptr<LogModifierPresentation> &view, const SessionState &before,
                            const std::shared_ptr<SessionSecurity> &security, std::uint64_t epoch) const {
        return current() && canEdit() && _view.lock() == view && view->active() && _session._security == security &&
               (!security || security->_epoch == epoch) && _session._state->sameWorld(before);
    }
    GameSession &_session;
    const ContentSet &_content;
    std::weak_ptr<TaskRegistry> _registry;
    std::uint64_t _revision, _serial = 0;
    std::shared_ptr<std::atomic_bool> _cancellation = std::make_shared<std::atomic_bool>(false);
    LogModifierRule _rule;
    float _version;
    TaskHandle _handle;
    std::weak_ptr<LogModifierPresentation> _view;
    LogModifierState _state;
    std::optional<Target> _target;
    std::optional<LogModificationWork> _work;
    bool _busy = false;
};
TaskHandle GameSession::addLogModifierTask(const ContentSet &content, const FileData &program) {
    require(usesGameplay(content), "Log Modifier launch requires active gameplay content");
    auto task = std::make_unique<LogModifierTask>(*this, content, program.version);
    auto *payload = task.get();
    const auto handle = _tasks->add(program.title, program.version, std::move(task));
    payload->bind(handle);
    return handle;
}
const LogModifierState *GameSession::logModifier(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const LogModifierTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachLogModifier(TaskHandle handle, std::shared_ptr<LogModifierPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<LogModifierTask *>(entry->task.get()) : nullptr;
    require(task, "Log Modifier handle is stale or foreign");
    task->attach(std::move(view));
}
bool GameSession::commitLogModification(TaskHandle handle, LogModificationDraft draft) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<LogModifierTask *>(entry->task.get()) : nullptr;
    require(task, "Log Modifier handle is stale or foreign");
    try {
        return task->commitDraft(std::move(draft));
    } catch (...) {
        if (_tasks && _tasks->active() && _tasks->record(handle))
            _tasks->remove(handle, TaskRetirement::Failed);
        throw std::runtime_error("Log Modifier commit failed");
    }
}
template<class Tool>
std::unique_ptr<LogToolTargetCommit> GameSession::prepareLogToolTarget(
    TaskHandle handle, const LogBankReference &reference, LogSelection selection) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<LogToolTask<Tool> *>(entry->task.get()) : nullptr;
    require(task, "Log tool handle is stale or foreign");
    try {
        return task->prepareTarget(entry, reference, selection);
    } catch (...) {
        task->retireAfterError();
        throw std::runtime_error("Log tool target preparation failed");
    }
}

std::unique_ptr<LogToolTargetCommit> GameSession::prepareLogModifierTarget(
    TaskHandle handle, const LogBankReference &reference, LogSelection selection) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<LogModifierTask *>(entry->task.get()) : nullptr;
    require(task, "Log Modifier handle is stale or foreign");
    return task->prepareTarget(entry, reference, selection);
}
} // namespace HackerElite
