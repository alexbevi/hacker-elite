// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/trace_tracker.h"
#include "game/game_session.h"
#include <algorithm>
#include <limits>

namespace HackerElite {
namespace {
void require(bool valid, const char *message) {
    if (!valid) throw std::runtime_error(message);
}
bool supportedVersion(float version) {
    return version == 1 || version == 2 || version == 3 || version == 4;
}
} // namespace
std::int64_t TraceTrackerState::read(const TaskClock &clock) {
    require(bool(clock), "Trace Tracker requires a task clock");
    const auto now = clock();
    const auto delta = now - _sample;
    require(!_sampled || delta <= INT32_MAX, "Trace Tracker clock regressed or exceeded its supported interval");
    require(!_sampled || _time <= INT64_MAX - delta, "Trace Tracker clock exhausted");
    _time = _sampled ? _time + delta : now;
    _sample = now;
    _sampled = true;
    return _time;
}
TraceTrackerUpdate TraceTrackerState::observe(const TraceTrackerObservation &input, float version,
                                              const TaskClock &clock) const {
    require(supportedVersion(version), "Unsupported Trace Tracker version");
    require(input.remaining >= 0 && (!input.active || (input.size >= 2 && input.size <= 256 && input.cursor >= 0 &&
                                                       input.cursor < input.size)),
            "Invalid shared trace observation");
    auto next = *this;
    const bool beep = next.advance(input, version, clock);
    return {next, beep};
}
bool TraceTrackerState::advance(const TraceTrackerObservation &input, float version, const TaskClock &clock) {
    if (input.active && input.cursor != _previous) {
        require(input.remaining <= INT32_MAX / 1000, "Trace Tracker prediction exceeds native millisecond range");
        const auto now = read(clock);
        const auto duration = std::int64_t(input.remaining) * 1000;
        require(now <= INT64_MAX - duration, "Trace Tracker prediction exhausted");
        _prediction = now + duration;
        _previous = input.cursor;
    }
    bool beep = false;
    if (input.active && _nextBeep <= read(clock)) {
        beep = audio;
        const auto remaining = _prediction - read(clock);
        require(remaining >= INT32_MIN && remaining <= INT32_MAX, "Trace Tracker beep interval exceeds native range");
        // Native truncates the integer millisecond difference before dividing by 20.
        _interval = static_cast<std::int32_t>(remaining / 20);
        _nextBeep = read(clock) + _interval;
    }
    if (input.active && input.cursor == input.size - 1) caption = TraceTrackerCaption::Traced;
    else if (!input.active) caption = TraceTrackerCaption::None;
    else if (!input.cursor) caption = TraceTrackerCaption::Begun;
    else if (read(clock) - _lastCaption >= 500) {
        if (version == 1)
            caption = input.cursor < input.size - 2 ? TraceTrackerCaption::Progress : TraceTrackerCaption::Imminent;
        else if (version == 2) {
            caption = TraceTrackerCaption::Percentage;
            // With at most 256 hops, the native binary32 operands are exact and
            // truncating their quotient agrees with this bounded integer division.
            value = 100 * input.cursor / (input.size - 1);
        } else {
            caption = version == 3 ? TraceTrackerCaption::Seconds : TraceTrackerCaption::Estimate;
            value = input.remaining;
            if (version == 4)
                estimate = static_cast<std::int32_t>(std::max<std::int64_t>(0, (_prediction - read(clock)) / 1000));
        }
        _lastCaption = read(clock);
    }
    return beep;
}
float TraceTrackerState::highlight(const TaskClock &clock, bool active) const {
    if (!active) return 0;
    if (_interval <= 99) return .8f;
    require(bool(clock), "Trace Tracker requires a render clock");
    const auto delta = clock() - _sample;
    require(_sampled && delta <= INT32_MAX, "Invalid Trace Tracker render clock");
    const auto elapsed = _time + delta - (_nextBeep - _interval);
    return static_cast<float>(elapsed) / static_cast<float>(_interval) * .7f;
}
class GameSession::TraceTrackerTask final : public Task {
  public:
    TraceTrackerTask(GameSession &session, float version)
        : _session(session), _registry(session._tasks), _revision(session._revision), _version(version) {}
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _cancelled = true; }
    bool current() const {
        const auto registry = _registry.lock();
        return !_cancelled && registry && registry == _session._tasks && registry->active() && _session._state &&
               _session._state->bootComplete && _session._revision == _revision &&
               registry->record(_handle).has_value();
    }
    const TraceTrackerState &state() const { return _state; }
    void attach(std::shared_ptr<TraceTrackerPresentation> view) {
        require(current() && _serial != UINT64_MAX, "Trace Tracker view is stale");
        _view = std::move(view);
        _state.recreate();
        ++_serial;
    }
    void toggle() {
        require(current() && _serial != UINT64_MAX, "Trace Tracker audio control is stale");
        _state.audio = !_state.audio;
        ++_serial;
    }
    TraceTrackerObservation observation() {
        if (!_session._state->connected) return {};
        const auto *security = _session.security();
        require(security, "Trace Tracker cannot observe an unavailable security rule");
        return {security->progress.tracing, security->progress.cursor,
                static_cast<std::int32_t>(_session._state->route.size()), security->remaining};
    }
    void tick(std::int32_t) override {
        auto view = _view.lock();
        if (!current() || !view || !view->active()) return;
        require(_session._taskDispatchClock && _serial != UINT64_MAX, "Trace Tracker requires scoped task dispatch");
        const auto serial = _serial;
        const auto input = observation();
        auto next = _state.observe(input, _version, *_session._taskDispatchClock);
        auto commit = view->prepare(next);
        require(commit && current() && view->active() && serial == _serial && input == observation(),
                "Trace Tracker presentation changed during preparation");
        _state = next.state;
        ++_serial;
        commit->publish();
    }

  private:
    GameSession &_session;
    std::weak_ptr<TaskRegistry> _registry;
    std::uint64_t _revision, _serial = 0;
    float _version;
    TaskHandle _handle;
    TraceTrackerState _state;
    std::weak_ptr<TraceTrackerPresentation> _view;
    bool _cancelled = false;
};
TaskHandle GameSession::addTraceTrackerTask(const FileData &program) {
    require(supportedVersion(program.version), "Unsupported Trace Tracker version");
    auto task = std::make_unique<TraceTrackerTask>(*this, program.version);
    const auto payload = task.get();
    const auto handle = _tasks->add(program.title, program.version, std::move(task));
    payload->bind(handle);
    return handle;
}
const TraceTrackerState *GameSession::traceTracker(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const TraceTrackerTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachTraceTracker(TaskHandle handle, std::shared_ptr<TraceTrackerPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<TraceTrackerTask *>(entry->task.get()) : nullptr;
    require(task, "Trace Tracker handle is stale or foreign");
    task->attach(std::move(view));
}
void GameSession::toggleTraceTrackerAudio(TaskHandle handle) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<TraceTrackerTask *>(entry->task.get()) : nullptr;
    require(task, "Trace Tracker handle is stale or foreign");
    task->toggle();
}
} // namespace HackerElite
