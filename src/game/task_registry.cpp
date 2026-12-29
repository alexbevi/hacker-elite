// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/task_registry.h"
#include "game/file_task_target.h"
#include "game/log_tool_task.h"
#include "debug/log.h"
#include "engine/pack_rule.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <limits>
#include <stdexcept>

namespace HackerElite {
std::string_view taskWindowKindId(TaskWindowKind kind) {
    using enum TaskWindowKind;
    switch (kind) {
    case None: return "";
    case FileCopier: return "file-copier";
    case FileDeleter: return "file-deleter";
    case Defrag: return "defrag";
    case Decrypter: return "decrypter";
    case LogDeleter: return "log-deleter";
    case LogUndeleter: return "log-undeleter";
    case LogModifier: return "log-modifier";
    case VoiceAnalyser: return "voice-analyser";
    case IpLookup: return "ip-lookup";
    case AgentDirectory: return "agent-directory";
    case RevelationTracker: return "revelation-tracker";
    case TraceTracker: return "trace-tracker";
    case MotionSensor: return "motion-sensor";
    case SelfDestruct: return "self-destruct";
    case SecurityBypass: return "security-bypass";
    case ProgressTool: return "progress-tool";
    case Decypher: return "decypher";
    case PasswordBreaker: return "password-breaker";
    case Tutorial: return "tutorial";
    }
    throw std::logic_error("Unknown task window kind");
}

FileTargetBinding Task::fileTargetBinding() const noexcept { return {}; }
LogTargetBinding Task::logTargetBinding() const noexcept { return {}; }

namespace {
std::array<std::string, 4> registryPolicies(const ContentSet &content, const ScriptCancellation &cancellation) {
    constexpr std::string_view selector = "hacker-elite:tasks.registry-policy";
    constexpr std::string_view current = "task-registry-policy-v2";
    const auto selected = content.behavior(selector);
    std::array<std::string, 4> targets;
    if (selected.requirements.contains(std::string(current))) {
        selectPackPolicyTargets(content, selector, current, targets, cancellation);
    } else {
        selectPackPolicyTargets(content, selector, "task-registry-policy-v1",
                                std::span(targets).first<3>(), cancellation);
        targets.back() = "hacker-elite:tasks.cpu-policy";
    }
    return targets;
}

void validateRule(const ContentSet &content, std::string_view target, std::string_view operation,
                  std::vector<ScriptKind> arguments, ScriptKind result) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto entry = exports.find(operation);
    if (!selected.requirements.contains("task-cpu-policy-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || entry == exports.end() || entry->second.arguments != arguments ||
        entry->second.result != result)
        throw std::runtime_error("Invalid task rule contract for " + std::string(target));
}

std::uint64_t nextOwner() {
    static std::atomic<std::uint64_t> next{1};
    auto value = next.load();
    do {
        if (value == UINT64_MAX) throw std::runtime_error("Task registry identity exhausted");
    } while (!next.compare_exchange_weak(value, value + 1));
    return value;
}
const char *retirementReason(TaskRetirement reason) {
    switch (reason) {
    case TaskRetirement::Closed: return "closed";
    case TaskRetirement::Failed: return "failed";
    case TaskRetirement::Finished: return "finished";
    case TaskRetirement::SourceLost: return "source-lost";
    case TaskRetirement::Disconnected: return "disconnected";
    case TaskRetirement::ConnectionChanged: return "connection-changed";
    case TaskRetirement::TargetRejected: return "target-rejected";
    case TaskRetirement::RuleRetired: return "rule-retired";
    case TaskRetirement::Requested: return "requested";
    }
    return "unknown";
}
}
TaskRegistry::TaskRegistry(const ContentSet &content, ScriptCancellation cancellation)
    : TaskRegistry(content, registryPolicies(content, cancellation), cancellation) {}

TaskRegistry::TaskRegistry(const ContentSet &content, const std::array<std::string, 4> &targets,
                           ScriptCancellation cancellation)
    : _policy(content, targets.back(), cancellation), _cancellation(std::move(cancellation)), _owner(nextOwner()) {
    using enum ScriptKind;
    const auto &[cycleFlowTarget, traversalTarget, selectionTarget, cpuTarget] = targets;
    validateRule(content, cycleFlowTarget, "run", {Integer}, Nil);
    validateRule(content, traversalTarget, "next_task", {Integer, Integer}, Integer);
    validateRule(content, selectionTarget, "choose", {String, String, Number}, Boolean);
    _traversal = content.activate(traversalTarget, {
        {"visited", {Integer}, Boolean, [this](auto args) -> ScriptValue {
            const auto index = std::get<std::int64_t>(args[0]);
            if (index < 1 || index > static_cast<std::int64_t>(_entries.size()))
                throw std::runtime_error("Task CPU traversal index is out of range");
            return _entries[static_cast<std::size_t>(index - 1)]->visited;
        }},
    }, _cancellation);
    _selectionPolicy = content.activate(selectionTarget, {}, _cancellation);
    _cycleFlow = content.activate(cycleFlowTarget, {
        {"dispatch_next", {Integer}, Integer, [this](auto args) -> ScriptValue {
            const auto previous = std::get<std::int64_t>(args[0]);
            if (!_dispatch || _dispatch->finished || _dispatch->visits == TaskCpuPolicy::maxTasks ||
                previous != static_cast<std::int64_t>(_dispatch->index))
                throw std::runtime_error("Invalid task CPU cycle flow operation");
            try {
                return std::int64_t(dispatchNext(*_dispatch));
            } catch (...) {
                _dispatch->failure = std::current_exception();
                throw;
            }
        }},
    }, _cancellation);
    _entries.reserve(TaskCpuPolicy::maxTasks);
}
TaskRegistry::~TaskRegistry() { cancel(); }
bool TaskRegistry::active() {
    if (!_stopped && !_failed && !_policy.checkActive()) _failed = true;
    return !_stopped && !_failed;
}
void TaskRegistry::requireActive() {
    if (!active()) throw std::runtime_error("Task registry is inactive");
}
std::shared_ptr<TaskRegistry::Entry> TaskRegistry::find(TaskHandle handle) const {
    if (handle.owner != _owner || !handle.instance) return {};
    const auto found = std::ranges::find_if(_entries, [&](const auto &entry) { return entry->record.handle == handle; });
    return found == _entries.end() ? nullptr : *found;
}
std::vector<TaskCpuState> TaskRegistry::inputs() const {
    std::vector<TaskCpuState> result;
    result.reserve(_entries.size());
    for (const auto &entry : _entries) result.push_back(entry->record.cpu);
    return result;
}
void TaskRegistry::publish(std::span<const TaskCpuState> states) noexcept {
    for (std::size_t i = 0; i < _entries.size(); ++i) _entries[i]->record.cpu = states[i];
}
bool TaskRegistry::chooseSelection(std::string_view event, std::string_view title, float version) {
    const std::array<ScriptValue, 3> facts{std::string(event), std::string(title), double(version)};
    try {
        return std::get<bool>(_selectionPolicy->invoke("choose", facts, _cancellation));
    } catch (...) {
        _failed = true;
        throw;
    }
}
TaskHandle TaskRegistry::add(std::string title, float version, std::unique_ptr<Task> task) {
    requireActive();
    if (!task || title.empty() || title.size() > 63 || !std::isfinite(version) || version <= 0 || version > 1000 ||
        std::ranges::any_of(title, [](unsigned char c) { return c <= 32 || c >= 127; }))
        throw std::invalid_argument("Task requires a canonical title, finite version and owned implementation");
    if (_entries.size() == TaskCpuPolicy::maxTasks) throw std::invalid_argument("Task CPU count limit reached");
    if (_next == UINT64_MAX) throw std::runtime_error("Task instance identity exhausted");
    const bool selectOnLaunch = chooseSelection("launch", title, version);
    const bool rememberTarget = chooseSelection("complete-target", title, version);
    const bool clearOnRetire = chooseSelection("retire", title, version);
    const TaskHandle handle{_owner, _next};
    auto entry = std::make_shared<Entry>(Entry{{handle, std::move(title), version, {}, task->windowKind()},
                                               std::move(task), rememberTarget, clearOnRetire});
    const auto states = evaluate([&] { return _policy.add(inputs()); });
    _entries.push_back(std::move(entry));
    publish(states);
    ++_next;
    if (selectOnLaunch) {
        _selected = handle;
        _completedTarget = {};
    }
    HE_DEBUG(1, Debug::Component::Tasks,
             "Task launched owner=%llu instance=%llu title=%s version=%.2f active-tasks=%zu cpu-share=%.6f selected=%d",
             static_cast<unsigned long long>(_owner), static_cast<unsigned long long>(handle.instance),
             _entries.back()->record.title.c_str(), version, _entries.size(), _entries.back()->record.cpu.priority, selectOnLaunch);
    return handle;
}
bool TaskRegistry::remove(TaskHandle handle, TaskRetirement reason) {
    const auto entry = find(handle);
    if (!entry) return false;
    requireActive();
    const auto index = static_cast<std::size_t>(std::ranges::find(_entries, entry) - _entries.begin());
    const auto states = evaluate([&] { return _policy.remove(inputs(), index); });
    _entries.erase(_entries.begin() + static_cast<std::ptrdiff_t>(index));
    publish(states);
    retire(*entry, reason);
    return true;
}
bool TaskRegistry::removeTogether(TaskHandle first, TaskHandle second, TaskRetirement reason) {
    const auto firstEntry = find(first), secondEntry = find(second);
    if (!firstEntry || !secondEntry || firstEntry == secondEntry) return false;
    requireActive();
    const auto firstIndex = std::ranges::find(_entries, firstEntry) - _entries.begin();
    auto secondIndex = std::ranges::find(_entries, secondEntry) - _entries.begin();
    if (secondIndex > firstIndex) --secondIndex;
    // Both CPU reallocations must succeed before either task is retired.
    const auto remaining = evaluate([&] { return _policy.remove(inputs(), static_cast<std::size_t>(firstIndex)); });
    const auto states = evaluate([&] { return _policy.remove(remaining, static_cast<std::size_t>(secondIndex)); });
    _entries.erase(_entries.begin() + firstIndex);
    _entries.erase(_entries.begin() + secondIndex);
    publish(states);
    retire(*firstEntry, reason);
    retire(*secondEntry, reason);
    return true;
}
void TaskRegistry::retire(const Entry &entry, TaskRetirement reason) noexcept {
    const auto handle = entry.record.handle;
    if (entry.clearOnRetire || _selected == handle) _selected = {};
    if (entry.clearOnRetire || _completedTarget == handle) _completedTarget = {};
    HE_DEBUG(1, Debug::Component::Tasks, "Task retired owner=%llu instance=%llu title=%s reason=%s active-tasks=%zu",
             static_cast<unsigned long long>(_owner), static_cast<unsigned long long>(handle.instance),
             entry.record.title.c_str(), retirementReason(reason), _entries.size());
    entry.task->cancel();
}
void TaskRegistry::changePriority(TaskHandle handle, TaskPriorityChange change) {
    const auto entry = find(handle);
    if (!entry) throw std::invalid_argument("Task handle is stale or foreign");
    requireActive();
    const auto index = static_cast<std::size_t>(std::ranges::find(_entries, entry) - _entries.begin());
    const auto previous = entry->record.cpu.priority;
    publish(evaluate([&] { return _policy.change(inputs(), index, change); }));
    HE_DEBUG(2, Debug::Component::Tasks,
             "Task CPU share updated owner=%llu instance=%llu title=%s change=%s previous=%.6f current=%.6f policy=%s",
             static_cast<unsigned long long>(_owner), static_cast<unsigned long long>(handle.instance),
             entry->record.title.c_str(), change == TaskPriorityChange::Increase ? "increase" : "decrease",
             previous, entry->record.cpu.priority, _policy.provider().c_str());
}
std::vector<TaskRecord> TaskRegistry::snapshot() const {
    std::vector<TaskRecord> result;
    result.reserve(_entries.size());
    for (const auto &entry : _entries) result.push_back(entry->record);
    return result;
}
std::optional<TaskRecord> TaskRegistry::record(TaskHandle handle) const {
    if (const auto entry = find(handle)) return entry->record;
    return {};
}
TaskHandle TaskRegistry::first(std::string_view title) const {
    const auto found = std::ranges::find_if(_entries, [&](const auto &entry) { return entry->record.title == title; });
    return found == _entries.end() ? TaskHandle{} : (*found)->record.handle;
}
void TaskRegistry::select(TaskHandle handle) {
    if (!find(handle)) throw std::invalid_argument("Task handle is stale or foreign");
    requireActive();
    _selected = handle;
    _completedTarget = {};
}
void TaskRegistry::deselect() noexcept { _selected = _completedTarget = {}; }
void TaskRegistry::completeTarget(TaskHandle handle) {
    const auto entry = find(handle);
    if (!entry || _selected != handle)
        throw std::invalid_argument("Completed target requires the currently selected live task");
    requireActive();
    _completedTarget = entry->rememberTarget ? handle : TaskHandle{};
    _selected = {};
}
bool TaskRegistry::isLastTarget(TaskHandle handle) {
    return active() && !_selected && _completedTarget == handle && bool(find(handle));
}
void TaskRegistry::observe(std::uint32_t now) noexcept {
    if (!_sampled) {
        _elapsed = now;
        _sampled = true;
    } else {
        const auto delta = now - _lastSample;
        // A backward jump or gap of at least half a uint32 cycle is ambiguous.
        // Rebase instead of turning a clock reset into gameplay work.
        _elapsed = delta >= 0x80000000U ? 0 : static_cast<std::uint32_t>(
            std::min(std::uint64_t(_elapsed) + delta, std::uint64_t(UINT32_MAX)));
    }
    _lastSample = now;
}
std::size_t TaskRegistry::nextTask(std::size_t previousIndex) {
    const auto count = static_cast<std::int64_t>(_entries.size());
    const std::array<ScriptValue, 2> args{static_cast<std::int64_t>(previousIndex), count};
    try {
        const auto requested = std::get<std::int64_t>(_traversal->invoke("next_task", args, _cancellation));
        if (requested < 0 || requested > count)
            throw std::runtime_error("Task CPU traversal index is out of range");
        if (requested && _entries[static_cast<std::size_t>(requested - 1)]->visited)
            throw std::runtime_error("Task CPU traversal repeated a task");
        return static_cast<std::size_t>(requested);
    } catch (const std::exception &error) {
        _failed = true;
        _traversal->cancel();
        throw std::runtime_error("Task CPU traversal provider '" + _traversal->provider() + "' failed: " + error.what());
    }
}
std::size_t TaskRegistry::dispatchNext(CycleDispatch &cycle) {
    cycle.index = _entries.empty() || !active() ? 0 : nextTask(cycle.index);
    if (!cycle.index) {
        cycle.finished = true;
        return 0;
    }
    ++cycle.visits;
    const auto entry = _entries[cycle.index - 1];
    entry->visited = true;
    const auto work = evaluate([&] { return _policy.work(cycle.budget, entry->record.cpu); });
    entry->record.cpu.accumulator = work.accumulated;
    if (!work.units) return cycle.index;
    try {
        entry->task->tick(work.units);
        if (cycle.afterTick) cycle.afterTick(entry->record);
    } catch (...) {
        HE_DEBUG(1, Debug::Component::Tasks,
                 "Task tick failed owner=%llu instance=%llu title=%s work-units=%d cycle-budget=%d speed=%u cpu-policy=%s",
                 static_cast<unsigned long long>(_owner), static_cast<unsigned long long>(entry->record.handle.instance),
                 entry->record.title.c_str(), work.units, cycle.budget, cycle.gameSpeed, _policy.provider().c_str());
        cycle.failure = std::current_exception();
        try {
            if (find(entry->record.handle)) {
                if (active()) remove(entry->record.handle, TaskRetirement::Failed);
                else cancel();
            }
        } catch (...) {
            // Failed CPU redistribution cannot leave live payloads behind
            // or replace the original work error with an inactive-owner error.
            cancel();
        }
        cycle.finished = true;
        return 0;
    }
    if (find(entry->record.handle)) entry->record.cpu.accumulator = work.remainder;
    return cycle.index;
}

void TaskRegistry::update(std::int32_t cpuSpeed, unsigned gameSpeed, const TaskClock &clock,
                          const TaskTickCompletion &afterTick) {
    if (_updating) throw std::logic_error("Task dispatch cannot be reentered");
    if (!active()) return;
    if (cpuSpeed < 0 || gameSpeed > 4 || !clock) throw std::invalid_argument("Invalid task update inputs");
    _updating = true;
    struct Leave { bool &flag; ~Leave() { flag = false; } } leave{_updating};
    observe(clock());
    const auto cycle = evaluate([&] { return _policy.cycle(cpuSpeed, _elapsed, gameSpeed); });
    if (!cycle.due) return;

    CycleDispatch dispatch{afterTick, cycle.budget, gameSpeed};
    if (!_entries.empty() && active()) {
        for (const auto &entry : _entries) entry->visited = false;
        _dispatch = &dispatch;
        struct ClearDispatch {
            CycleDispatch *&current;
            ~ClearDispatch() { current = nullptr; }
        } clearDispatch{_dispatch};
        const std::array<ScriptValue, 1> args{std::int64_t(TaskCpuPolicy::maxTasks)};
        try {
            _cycleFlow->invoke("run", args, _cancellation);
        } catch (const ScriptError &error) {
            if (dispatch.failure) {
                _failed = true;
            } else if (error.reason != ScriptFailure::Cancelled || active()) {
                _failed = true;
                throw ScriptError(error.reason, "Task CPU cycle flow failed: " + _cycleFlow->provider());
            }
        } catch (...) {
            _failed = true;
            throw;
        }
    }
    // A callback may cancel/reset this owner. Never resume it or sample another
    // owner on its behalf. The caller's retained registry keeps this frame safe.
    if (active()) {
        try { _lastSample = clock(); _elapsed = 0; }
        catch (...) { _failed = true; throw; }
    }
    if (dispatch.failure) std::rethrow_exception(dispatch.failure);
}
void TaskRegistry::cancel() noexcept {
    if (_stopped) return;
    _stopped = true;
    if (!_entries.empty())
        HE_DEBUG(2, Debug::Component::Tasks, "Task owner stopped owner=%llu cancelled-tasks=%zu selected-instance=%llu",
                 static_cast<unsigned long long>(_owner), _entries.size(), static_cast<unsigned long long>(_selected.instance));
    deselect();
    for (const auto &entry : _entries) entry->task->cancel();
    _entries.clear();
}
} // namespace HackerElite
