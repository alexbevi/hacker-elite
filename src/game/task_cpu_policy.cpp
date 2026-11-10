// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/task_cpu_policy.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <stdexcept>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:tasks.cpu-policy";
bool priority(double value) { return std::isfinite(value) && value >= 0 && value <= 1; }
bool accumulator(double value) { return std::isfinite(value) && value >= 0 && value <= INT32_MAX; }
void validate(std::span<const TaskCpuState> current) {
    if (current.size() > TaskCpuPolicy::maxTasks ||
        !std::all_of(current.begin(), current.end(), [](const auto &s) { return priority(s.priority) && accumulator(s.accumulator); }))
        throw std::invalid_argument("Task CPU state exceeds count, priority or accumulator bounds");
}
std::size_t indexOf(std::span<const ScriptValue> arguments, std::size_t count) {
    const auto value = std::get<std::int64_t>(arguments[0]);
    if (value < 1 || static_cast<std::uint64_t>(value) > count) throw std::runtime_error("Task CPU index is out of range");
    return static_cast<std::size_t>(value - 1);
}
}
TaskCpuPolicy::TaskCpuPolicy(const ContentSet &content, ScriptCancellation cancellation) : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto allocation = exports.find("allocate"), work = exports.find("work"), cycle = exports.find("cycle");
    if (!selected.requirements.contains("task-cpu-policy-v1") || selected.declaration.stateSchema || exports.size() != 3 ||
        allocation == exports.end() || work == exports.end() || cycle == exports.end() ||
        allocation->second.arguments != std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Number} ||
        work->second.arguments != std::vector{ScriptKind::Integer, ScriptKind::Number, ScriptKind::Number} ||
        cycle->second.arguments != std::vector{ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer} ||
        allocation->second.result != ScriptKind::Nil || work->second.result != ScriptKind::Nil || cycle->second.result != ScriptKind::Nil)
        throw std::runtime_error("Task CPU policy requires task-cpu-policy-v1 with allocate, work and cycle signatures");
    auto hosts = _math.bindings();
    hosts.push_back({"priority", {ScriptKind::Integer}, ScriptKind::Number,
        [this](std::span<const ScriptValue> a) -> ScriptValue {
            if (_phase != Phase::Allocate) throw std::runtime_error("Task priorities require allocation phase");
            return _input[indexOf(a, _input.size())].priority;
        }});
    hosts.push_back({"publish_priority", {ScriptKind::Integer, ScriptKind::Number}, ScriptKind::Nil,
        [this](std::span<const ScriptValue> a) -> ScriptValue {
            if (_phase != Phase::Allocate) throw std::runtime_error("Task priorities require allocation phase");
            const auto index = indexOf(a, _pending.size());
            const auto value = std::get<double>(a[1]);
            if (_written[index] || !priority(value)) throw std::runtime_error("Task priority is repeated or out of bounds");
            _pending[index].priority = value;
            _written[index] = true;
            return {};
        }});
    hosts.push_back({"publish_work", {ScriptKind::Number, ScriptKind::Integer, ScriptKind::Number}, ScriptKind::Nil,
        [this](std::span<const ScriptValue> a) -> ScriptValue {
            if (_phase != Phase::Work || _work) throw std::runtime_error("Task work requires one outcome in work phase");
            const auto accumulated = std::get<double>(a[0]), remainder = std::get<double>(a[2]);
            const auto units = std::get<std::int64_t>(a[1]);
            if (!accumulator(accumulated) || !accumulator(remainder) || units < 0 || units > INT32_MAX ||
                (units == 0 && std::bit_cast<std::uint64_t>(accumulated) != std::bit_cast<std::uint64_t>(remainder)))
                throw std::runtime_error("Task work exceeds numeric bounds or changes an undispatched remainder");
            _work = TaskCpuWork{accumulated, remainder, static_cast<std::int32_t>(units)};
            return {};
        }});
    hosts.push_back({"publish_cycle", {ScriptKind::Boolean, ScriptKind::Integer}, ScriptKind::Nil,
        [this](std::span<const ScriptValue> a) -> ScriptValue {
            if (_phase != Phase::Cycle || _cycle) throw std::runtime_error("Task cycle requires one outcome in cycle phase");
            const auto due = std::get<bool>(a[0]);
            const auto budget = std::get<std::int64_t>(a[1]);
            if (budget < 0 || budget > INT32_MAX || (!due && budget != 0))
                throw std::runtime_error("Task cycle budget is out of range or would be ignored");
            _cycle = TaskCpuCycle{due, static_cast<std::int32_t>(budget)};
            return {};
        }});
    _instance = content.activate(target, std::move(hosts), _cancellation);
}
bool TaskCpuPolicy::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) { _failed = true; _instance->cancel(); }
    return !_failed;
}
void TaskCpuPolicy::clear() noexcept {
    _phase = Phase::Idle;
    _math.end();
    _input.clear(); _pending.clear(); _written.clear(); _work.reset(); _cycle.reset();
}
void TaskCpuPolicy::invoke(std::string_view operation, std::span<const ScriptValue> arguments) {
    try {
        _math.begin();
        _instance->invoke(operation, arguments, _cancellation);
        if (!checkActive() || (_phase == Phase::Allocate && !std::all_of(_written.begin(), _written.end(), [](bool v) { return v; })) ||
            (_phase == Phase::Work && !_work) || (_phase == Phase::Cycle && !_cycle))
            throw std::runtime_error("Task CPU outcome is incomplete or cancelled");
        _math.end();
    } catch (const std::exception &error) {
        clear();
        _failed = true;
        _instance->cancel();
        throw std::runtime_error("Task CPU provider '" + provider() + "' " + std::string(operation) + " failed: " + error.what());
    }
}
std::vector<TaskCpuState> TaskCpuPolicy::allocate(std::string_view event, std::vector<TaskCpuState> current,
                                               std::int64_t index, double removed) {
    if (!checkActive()) throw std::runtime_error("Task CPU provider '" + provider() + "' is inactive");
    _input = std::move(current);
    _pending = _input;
    _written.assign(_input.size(), false);
    const std::array<ScriptValue, 4> arguments{std::string(event), static_cast<std::int64_t>(_input.size()), index, removed};
    _phase = Phase::Allocate;
    invoke("allocate", arguments);
    auto result = std::move(_pending);
    clear();
    return result;
}
std::vector<TaskCpuState> TaskCpuPolicy::add(std::span<const TaskCpuState> current) {
    validate(current);
    if (current.size() == maxTasks) throw std::invalid_argument("Task CPU count limit reached");
    std::vector<TaskCpuState> input(current.begin(), current.end());
    input.emplace_back();
    return allocate("add", std::move(input), 0, 0.0);
}
std::vector<TaskCpuState> TaskCpuPolicy::remove(std::span<const TaskCpuState> current, std::size_t index) {
    validate(current);
    if (index >= current.size()) throw std::invalid_argument("Task CPU removal index is out of range");
    const auto removed = current[index].priority;
    std::vector<TaskCpuState> input(current.begin(), current.end());
    input.erase(input.begin() + static_cast<std::ptrdiff_t>(index));
    return allocate("remove", std::move(input), 0, removed);
}
std::vector<TaskCpuState> TaskCpuPolicy::change(std::span<const TaskCpuState> current, std::size_t index, TaskPriorityChange change) {
    validate(current);
    if (index >= current.size() || (change != TaskPriorityChange::Increase && change != TaskPriorityChange::Decrease))
        throw std::invalid_argument("Task CPU priority change is invalid");
    return allocate(change == TaskPriorityChange::Increase ? "increase" : "decrease", {current.begin(), current.end()},
                    static_cast<std::int64_t>(index + 1), 0.0);
}
TaskCpuWork TaskCpuPolicy::work(std::int32_t budget, TaskCpuState current) {
    validate(std::span(&current, 1));
    if (budget < 0) throw std::invalid_argument("Task CPU budget must be nonnegative");
    if (!checkActive()) throw std::runtime_error("Task CPU provider '" + provider() + "' is inactive");
    _phase = Phase::Work;
    const std::array<ScriptValue, 3> arguments{std::int64_t(budget), current.priority, current.accumulator};
    invoke("work", arguments);
    const auto result = *_work;
    clear();
    return result;
}
TaskCpuCycle TaskCpuPolicy::cycle(std::int32_t cpuSpeed, std::uint32_t elapsed, unsigned gameSpeed) {
    if (cpuSpeed < 0 || gameSpeed > 4) throw std::invalid_argument("Task CPU speed input is invalid");
    if (!checkActive()) throw std::runtime_error("Task CPU provider '" + provider() + "' is inactive");
    _phase = Phase::Cycle;
    const std::array<ScriptValue, 3> arguments{std::int64_t(cpuSpeed), std::int64_t(elapsed), std::int64_t(gameSpeed)};
    invoke("cycle", arguments);
    const auto result = *_cycle;
    clear();
    return result;
}
} // namespace HackerElite
