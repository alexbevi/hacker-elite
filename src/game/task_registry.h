// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/task_cpu_policy.h"
#include <array>
#include <exception>
#include <functional>

namespace HackerElite {
struct TaskHandle {
    std::uint64_t owner = 0, instance = 0;
    explicit operator bool() const { return owner && instance; }
    bool operator==(const TaskHandle &) const = default;
};
enum class TaskWindowKind {
    None, FileCopier, FileDeleter, Defrag, Decrypter, LogDeleter, LogUndeleter, LogModifier,
    VoiceAnalyser, IpLookup, AgentDirectory, RevelationTracker, TraceTracker,
    MotionSensor, SelfDestruct, SecurityBypass, ProgressTool, Decypher, PasswordBreaker, Tutorial
};
std::string_view taskWindowKindId(TaskWindowKind kind);

struct TaskRecord {
    TaskHandle handle;
    std::string title;
    float version;
    TaskCpuState cpu;
    TaskWindowKind window = TaskWindowKind::None;
};
struct FileTargetBinding;
struct LogTargetBinding;
class Task {
public:
    virtual ~Task() = default;
    virtual void tick(std::int32_t units) = 0;
    virtual TaskWindowKind windowKind() const noexcept { return TaskWindowKind::None; }
    virtual std::string_view targetKind() const noexcept { return "unsupported"; }
    virtual FileTargetBinding fileTargetBinding() const noexcept;
    virtual LogTargetBinding logTargetBinding() const noexcept;
    // Invalidate owned work without calling back into the registry.
    virtual void cancel() noexcept = 0;
};
using TaskClock = std::function<std::uint32_t()>;
using TaskTickCompletion = std::function<void(const TaskRecord &)>;
enum class TaskRetirement {
    Requested, Closed, Failed, Finished, SourceLost, Disconnected, ConnectionChanged, TargetRejected, RuleRetired
};
// Thread-confined ownership and checked dispatch of selected CPU rules.
// The caller keeps this registry alive until update and its callbacks return.
class TaskRegistry {
public:
    explicit TaskRegistry(const ContentSet &content, ScriptCancellation cancellation = {});
    ~TaskRegistry();
    TaskRegistry(const TaskRegistry &) = delete;
    TaskRegistry &operator=(const TaskRegistry &) = delete;
    TaskHandle add(std::string title, float version, std::unique_ptr<Task> task);
    bool remove(TaskHandle handle, TaskRetirement reason = TaskRetirement::Requested);
    void changePriority(TaskHandle handle, TaskPriorityChange change);
    std::vector<TaskRecord> snapshot() const;
    std::optional<TaskRecord> record(TaskHandle handle) const;
    bool contains(TaskHandle handle) const { return bool(find(handle)); }
    TaskHandle first(std::string_view title) const;
    void select(TaskHandle handle);
    TaskHandle selected() const { return _selected; }
    void deselect() noexcept;
    // A completed target may let its task pick itself up again. Explicit
    // selection or dropping an already empty selection cancels that eligibility.
    void completeTarget(TaskHandle handle);
    bool isLastTarget(TaskHandle handle);
    // Samples a monotonic uint32 clock before policy evaluation and again after
    // one due dispatch, including an empty list. No per-task clocks or catch-up.
    void update(std::int32_t cpuSpeed, unsigned gameSpeed, const TaskClock &clock,
                const TaskTickCompletion &afterTick = {});
    bool active();
    void cancel() noexcept;

private:
    friend class GameSession;
    TaskRegistry(const ContentSet &content, const std::array<std::string, 4> &targets,
                 ScriptCancellation cancellation);
    struct Entry {
        TaskRecord record;
        std::unique_ptr<Task> task;
        bool rememberTarget = false, clearOnRetire = false, visited = false;
    };
    struct CycleDispatch {
        const TaskTickCompletion &afterTick;
        std::int32_t budget;
        unsigned gameSpeed;
        std::size_t index = 0, visits = 0;
        bool finished = false;
        std::exception_ptr failure{};
    };
    std::shared_ptr<Entry> find(TaskHandle handle) const;
    bool removeTogether(TaskHandle first, TaskHandle second, TaskRetirement reason);
    void retire(const Entry &entry, TaskRetirement reason) noexcept;
    std::vector<TaskCpuState> inputs() const;
    void publish(std::span<const TaskCpuState> states) noexcept;
    void requireActive();
    bool chooseSelection(std::string_view event, std::string_view title, float version);
    void observe(std::uint32_t now) noexcept;
    std::size_t nextTask(std::size_t previousIndex);
    std::size_t dispatchNext(CycleDispatch &cycle);
    template <class F> auto evaluate(F operation) {
        try { return operation(); }
        catch (...) { if (!_policy.checkActive()) _failed = true; throw; }
    }
    TaskCpuPolicy _policy;
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _traversal, _selectionPolicy, _cycleFlow;
    CycleDispatch *_dispatch = nullptr;
    // A dispatch retains its current entry across self-removal/reset. Task
    // payloads still have unique ownership inside each entry.
    std::vector<std::shared_ptr<Entry>> _entries;
    std::uint64_t _owner, _next = 1;
    TaskHandle _selected, _completedTarget;
    std::uint32_t _lastSample = 0, _elapsed = 0;
    bool _sampled = false, _updating = false, _stopped = false, _failed = false;
};
} // namespace HackerElite
