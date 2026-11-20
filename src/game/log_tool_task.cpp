// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/log_tool_task.h"
#include "game/game_session.h"
#include "debug/log.h"
#include <algorithm>
#include <type_traits>

namespace HackerElite {
namespace {
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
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
    using Work = LogDeletionWork;
    using Phase = LogDeletionPhase;
    using Outcome = LogDeletionOutcome;
    using Sample = LogDeletionSample;
    using Result = LogDeletionResult;
    using Rule = LogDeleterRule;
    using Presentation = LogDeleterPresentation;
    static constexpr const char *event = "Log deletion";
    static constexpr const char *program = "Log_Deleter";
    static auto outcomeName(Outcome value) { return logDeletionOutcomeName(value); }
    static Result advance(Rule &rule, const AccessLogBank &bank, const Work &work, float version,
                          std::int32_t units, const SessionState &before) {
        std::vector<std::string> locations;
        for (const auto &host : before.hosts)
            locations.push_back(host.address);
        return rule.advance(bank, work, version, units, before.connected, before.randomSeed, locations);
    }
    static bool needsPublication(const Result &result, const AccessLogBank &bank, std::uint32_t seed) {
        return result.bank != bank || !result.edits.empty() || result.randomSeed != seed;
    }
    static void apply(SessionState &state, const LogBankReference &source, const Result &result,
                      const ContentSet &content) {
        applyLogDeletion(state, source, result, content);
    }
    static auto seed(const Result &result, std::uint32_t) { return result.randomSeed; }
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
    using Work = LogRecoveryWork;
    using Phase = LogRecoveryPhase;
    using Outcome = LogRecoveryOutcome;
    using Sample = LogRecoverySample;
    using Result = LogRecoveryResult;
    using Rule = LogUndeleterRule;
    using Presentation = LogUndeleterPresentation;
    static constexpr const char *event = "Log recovery";
    static constexpr const char *program = "Log_UnDeleter";
    static auto outcomeName(Outcome value) { return logRecoveryOutcomeName(value); }
    static Result advance(Rule &rule, const AccessLogBank &bank, const Work &work, float version,
                          std::int32_t units, const SessionState &before) {
        return rule.advance(bank, work, version, units, before.connected);
    }
    static bool needsPublication(const Result &result, const AccessLogBank &bank, std::uint32_t) {
        return result.bank != bank || result.restoredSlot.has_value();
    }
    static void apply(SessionState &state, const LogBankReference &source, const Result &result,
                      const ContentSet &) {
        applyLogRecovery(state, source, result);
    }
    static auto seed(const Result &, std::uint32_t value) { return value; }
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
    LogToolTask(GameSession &session, const ContentSet &content, float version)
        : _session(session), _content(content), _registry(session._tasks), _revision(session._revision),
          _token(std::make_shared<std::atomic_bool>(false)), _rule(content, _token), _version(version) {}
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
        } catch (...) {
            report(1, "failed", _stage);
            _reportedRetirement = true;
            throw std::runtime_error("Log tool work failed: " + _rule.provider());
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
        auto presentation = std::make_shared<std::unique_ptr<LogToolPresentationCommit>>();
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
                         "%s target task=%llu target=%s slot=%d version=%.1f provider=%s outcome=%.*s",
                         Tool::event, static_cast<unsigned long long>(_handle.instance),
                         targetAddress.c_str(), selectedSlot, double(_version), _rule.provider().c_str(),
                         int(outcome.size()), outcome.data());
            });
    }
    void retireAfterError() noexcept {
        report(1, "failed", "target-preparation");
        _reportedRetirement = true;
        if (auto registry = _registry.lock())
            try {
                if (registry->record(_handle)) {
                    if (registry->active())
                        registry->remove(_handle);
                    else
                        registry->cancel();
                }
            } catch (...) {
                registry->cancel();
            }
    }

  private:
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
        const bool pickup = !retired && eligible && (next.phase == Phase::Finished || clear || !_source);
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
                require(registry->remove(_handle), "Log tool disappeared during retirement");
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
    float _version;
    TaskHandle _handle;
    Work _state;
    std::optional<LogBankReference> _source;
    std::weak_ptr<Presentation> _view;
    const char *_stage = "work";
    bool _busy = false, _changed = false, _reportedRetirement = false;
};
TaskHandle GameSession::addLogDeleterTask(const ContentSet &content, float version) {
    require(usesGameplay(content), "Log tool launch requires active gameplay content");
    auto task = std::make_unique<LogToolTask<DeletionTool>>(*this, content, version);
    auto *payload = task.get();
    const auto handle = _tasks->add(DeletionTool::program, version, std::move(task));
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
TaskHandle GameSession::addLogUndeleterTask(const ContentSet &content, float version) {
    require(usesGameplay(content), "Log tool launch requires active gameplay content");
    auto task = std::make_unique<LogToolTask<RecoveryTool>>(*this, content, version);
    auto *payload = task.get();
    const auto handle = _tasks->add(RecoveryTool::program, version, std::move(task));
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
std::unique_ptr<LogToolTargetCommit> GameSession::prepareLogToolTarget(TaskHandle handle,
                                                                       const LogBankReference &reference,
                                                                       LogSelection selection) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    require(bool(entry), "Log tool handle is stale or foreign");
    const auto prepare = [&](auto *task) {
        try {
            return task->prepareTarget(entry, reference, selection);
        } catch (...) {
            task->retireAfterError();
            throw std::runtime_error("Log tool target preparation failed");
        }
    };
    if (auto *task = dynamic_cast<LogToolTask<DeletionTool> *>(entry->task.get()))
        return prepare(task);
    if (auto *task = dynamic_cast<LogToolTask<RecoveryTool> *>(entry->task.get()))
        return prepare(task);
    throw std::logic_error("Log tool handle is foreign");
}
} // namespace HackerElite
