// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/trace_tracker.h"
#include "game/game_session.h"
#include "game/task_panel_presentation.h"
#include <algorithm>

namespace HackerElite {
namespace {
void require(bool valid, const char *message) {
    if (!valid) throw std::runtime_error(message);
}
constexpr std::int64_t maxClock = INT64_MAX - 2 * std::int64_t(INT32_MAX);
constexpr auto target = "hacker-elite:software.trace-tracker";

std::int64_t integer(const ScriptValue &value, std::int64_t minimum, std::int64_t maximum) {
    const auto amount = std::get<std::int64_t>(value);
    require(amount >= minimum && amount <= maximum, "Trace Tracker rule output is out of range");
    return amount;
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
    require(!_sampled || _time <= maxClock - delta, "Trace Tracker clock exhausted");
    _time = _sampled ? _time + delta : now;
    _sample = now;
    _sampled = true;
    return _time;
}
struct TraceTrackerRule::Sample {
    TraceTrackerState state;
    const TaskClock &clock;
};

TraceTrackerRule::Sample &TraceTrackerRule::sample() {
    require(_sample, "Trace Tracker binding requires an observation");
    return *_sample;
}

TraceTrackerRule::TraceTrackerRule(const ContentSet &content) {
    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("trace-tracker-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && exports.contains("observe") && exports.at("observe").result == Boolean &&
                exports.at("observe").arguments ==
                    std::vector{Integer, Boolean, Integer, Integer, Integer, Boolean, Integer, Integer, Integer, Integer},
            "Trace Tracker requires the stateless trace-tracker-v1 observation rule");
    _rule = content.activate(target, {
        {"clock", {}, Integer, [this](auto) -> ScriptValue {
            auto &active = sample();
            return active.state.read(active.clock);
        }},
        {"prediction", {Integer, Integer}, Nil, [this](auto args) -> ScriptValue {
            auto &state = sample().state;
            require(state._sampled, "Trace Tracker prediction needs a clock sample");
            state._previous = integer(args[0], 0, 255);
            state._prediction = integer(args[1], 0, state._time + INT32_MAX);
            return {};
        }},
        {"schedule", {Integer, Integer}, Nil, [this](auto args) -> ScriptValue {
            auto &state = sample().state;
            require(state._sampled, "Trace Tracker beep schedule needs a clock sample");
            state._nextBeep = integer(args[0], 0, state._time + INT32_MAX);
            state._interval = integer(args[1], INT32_MIN, INT32_MAX);
            return {};
        }},
        {"caption", {String, Integer, Integer, Integer}, Nil, [this](auto args) -> ScriptValue {
            auto &state = sample().state;
            const auto phase = std::ranges::find(traceTrackerPhases, std::get<std::string>(args[0]));
            require(phase != traceTrackerPhases.end(), "Unknown Trace Tracker caption phase");
            state.caption = static_cast<TraceTrackerCaption>(phase - traceTrackerPhases.begin());
            state.value = integer(args[1], 0, INT32_MAX);
            state.estimate = integer(args[2], 0, INT32_MAX);
            const auto refreshed = integer(args[3], -1, state._time);
            if (refreshed >= 0) state._lastCaption = refreshed;
            return {};
        }},
    });
}
TraceTrackerRule::~TraceTrackerRule() = default;

TraceTrackerUpdate TraceTrackerRule::observe(const TraceTrackerState &accepted, const TraceTrackerObservation &input,
                                             float version, const TaskClock &clock) {
    require(supportedVersion(version), "Unsupported Trace Tracker version");
    require(input.remaining >= 0 && (!input.active || (input.size >= 2 && input.size <= 256 && input.cursor >= 0 &&
                                                       input.cursor < input.size)),
            "Invalid shared trace observation");
    require(!_sample, "Trace Tracker observation is already running");
    Sample candidate{accepted, clock};
    _sample = &candidate;
    struct Reset {
        Sample *&sample;
        ~Reset() { sample = nullptr; }
    } reset{_sample};
    const std::array<ScriptValue, 10> args{
        std::int64_t(version), input.active, std::int64_t(input.cursor), std::int64_t(input.size),
        std::int64_t(input.remaining), accepted.audio, std::int64_t(accepted._previous), accepted._prediction,
        accepted._nextBeep, accepted._lastCaption};
    const bool beep = std::get<bool>(_rule->invoke("observe", args));
    require(!beep || (accepted.audio && input.active), "Inactive or muted Trace Tracker requested a beep");
    return {candidate.state, beep};
}
TaskPanelStatus TraceTrackerState::panelStatus() const {
    MessageArguments args;
    if (caption == TraceTrackerCaption::Percentage) args.emplace("percentage", std::int64_t(value));
    if (caption == TraceTrackerCaption::Seconds || caption == TraceTrackerCaption::Estimate)
        args.emplace("seconds", std::int64_t(value));
    if (caption == TraceTrackerCaption::Estimate) args.emplace("estimate", std::int64_t(estimate));
    return {traceTrackerPhases.at(static_cast<std::size_t>(caption)), std::move(args)};
}

float TraceTrackerState::highlight(const TaskClock &clock, bool active, const TaskPanelSignalStyle &style) const {
    if (!active) return 0;
    if (_interval < style.steadyBelowMs) return style.steadyLevel;
    require(bool(clock), "Trace Tracker requires a render clock");
    const auto delta = clock() - _sample;
    require(_sampled && delta <= INT32_MAX, "Invalid Trace Tracker render clock");
    const auto elapsed = _time + delta - (_nextBeep - _interval);
    return static_cast<float>(elapsed) / static_cast<float>(_interval) * style.pulseScale;
}
class GameSession::TraceTrackerTask final : public Task {
  public:
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::TraceTracker; }
    std::string_view targetKind() const noexcept override { return "trace-tracker"; }
    TraceTrackerTask(GameSession &session, const ContentSet &content, float version)
        : _session(session), _registry(session._tasks), _revision(session._revision), _version(version), _rule(content) {}
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _cancelled = true; }
    bool current() const {
        const auto registry = _registry.lock();
        return !_cancelled && registry && registry == _session._tasks && registry->active() && _session._state &&
               _session._state->bootComplete && _session._revision == _revision &&
               registry->record(_handle).has_value();
    }
    const TraceTrackerState &state() const { return _state; }
    void attach(std::shared_ptr<TaskPanelPresentation> view) {
        require(current() && _serial != UINT64_MAX, "Trace Tracker view is stale");
        _view = std::move(view);
        _state.recreate();
        ++_serial;
    }
    void setAudio(bool enabled) {
        require(current() && _serial != UINT64_MAX, "Trace Tracker audio control is stale");
        if (_state.audio == enabled) return;
        _state.audio = enabled;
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
        auto next = _rule.observe(_state, input, _version, *_session._taskDispatchClock);
        auto commit = view->prepare(next.state.panelStatus(), next.beep);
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
    TraceTrackerRule _rule;
    TraceTrackerState _state;
    std::weak_ptr<TaskPanelPresentation> _view;
    bool _cancelled = false;
};
TaskHandle GameSession::addTraceTrackerTask(const ContentSet &content, const FileData &program) {
    require(supportedVersion(program.version), "Unsupported Trace Tracker version");
    auto task = std::make_unique<TraceTrackerTask>(*this, content, program.version);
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
void GameSession::attachTraceTracker(TaskHandle handle, std::shared_ptr<TaskPanelPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<TraceTrackerTask *>(entry->task.get()) : nullptr;
    require(task, "Trace Tracker handle is stale or foreign");
    task->attach(std::move(view));
}
void GameSession::setTraceTrackerAudio(TaskHandle handle, bool enabled) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<TraceTrackerTask *>(entry->task.get()) : nullptr;
    require(task, "Trace Tracker handle is stale or foreign");
    task->setAudio(enabled);
}
} // namespace HackerElite
