// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "scripts/extended_math.h"

namespace HackerElite {
enum class TaskPriorityChange { Increase, Decrease };
struct TaskCpuState {
    double priority = 0, accumulator = 0;
    bool operator==(const TaskCpuState &) const = default;
};
struct TaskCpuWork {
    double accumulated, remainder;
    std::int32_t units;
};
struct TaskCpuCycle {
    bool due;
    std::int32_t budget;
};
// Selected transient game policy. Produces checked candidates, never calls tasks
// or changes caller state. Registry ownership/publication belongs to T3a3.
class TaskCpuPolicy {
public:
    static constexpr std::size_t maxTasks = 256;
    TaskCpuPolicy(const ContentSet &content, std::string_view target, ScriptCancellation cancellation = {});
    TaskCpuPolicy(const TaskCpuPolicy &) = delete;
    TaskCpuPolicy &operator=(const TaskCpuPolicy &) = delete;
    std::vector<TaskCpuState> add(std::span<const TaskCpuState> current);
    std::vector<TaskCpuState> remove(std::span<const TaskCpuState> current, std::size_t index);
    std::vector<TaskCpuState> change(std::span<const TaskCpuState> current, std::size_t index, TaskPriorityChange change);
    // One current task per call so callback priority changes can affect later
    // tasks in native list order. Publish accumulated before Tick, remainder after.
    TaskCpuWork work(std::int32_t budget, TaskCpuState current);
    TaskCpuCycle cycle(std::int32_t cpuSpeed, std::uint32_t elapsed, unsigned gameSpeed);
    bool checkActive();
    const std::string &provider() const { return _instance->provider(); }

private:
    std::vector<TaskCpuState> allocate(std::string_view event, std::vector<TaskCpuState> current,
                                       std::int64_t index, double removed);
    void invoke(std::string_view operation, std::span<const ScriptValue> arguments);
    void clear() noexcept;
    enum class Phase { Idle, Allocate, Work, Cycle };
    ScriptCancellation _cancellation;
    ScriptExtendedMath _math;
    std::unique_ptr<BehaviorInstance> _instance;
    std::vector<TaskCpuState> _input, _pending;
    std::vector<bool> _written;
    std::optional<TaskCpuWork> _work;
    std::optional<TaskCpuCycle> _cycle;
    Phase _phase = Phase::Idle;
    bool _failed = false;
};
} // namespace HackerElite
