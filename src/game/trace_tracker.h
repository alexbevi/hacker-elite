// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/task_registry.h"
#include <array>

namespace HackerElite {
class BehaviorInstance;
class ContentSet;
inline constexpr std::array<std::string_view, 9> traceTrackerPhases{
    "title", "traced", "none", "begun", "progress", "imminent", "percentage", "seconds", "estimate"};
enum class TraceTrackerCaption { Title, Traced, None, Begun, Progress, Imminent, Percentage, Seconds, Estimate };
struct TraceTrackerObservation {
    bool active = false;
    std::int32_t cursor = 0, size = 0, remaining = 0;
    bool operator==(const TraceTrackerObservation &) const = default;
};
struct TraceTrackerUpdate;
// Presentation timing only. This value never starts or advances a connection trace.
class TraceTrackerState {
  public:
    TraceTrackerCaption caption = TraceTrackerCaption::Title;
    std::int32_t value = 0, estimate = 0;
    bool audio = true;
    void recreate() noexcept {
        caption = TraceTrackerCaption::Title;
        value = estimate = 0;
    }
    float highlight(const TaskClock &clock, bool active) const;

  private:
    std::int64_t read(const TaskClock &clock);
    friend class TraceTrackerRule;
    std::int32_t _previous = -1, _interval = -1;
    std::int64_t _prediction = -1, _nextBeep = -1, _lastCaption = 0, _time = 0;
    std::uint32_t _sample = 0;
    bool _sampled = false;
};
struct TraceTrackerUpdate {
    TraceTrackerState state;
    bool beep;
};
class TraceTrackerRule {
  public:
    explicit TraceTrackerRule(const ContentSet &content);
    ~TraceTrackerRule();
    TraceTrackerUpdate observe(const TraceTrackerState &accepted, const TraceTrackerObservation &input,
                               float version, const TaskClock &clock);

  private:
    struct Sample;
    Sample &sample();
    Sample *_sample = nullptr;
    std::unique_ptr<BehaviorInstance> _rule;
};
class TraceTrackerCommit {
  public:
    virtual ~TraceTrackerCommit() = default;
    virtual void publish() noexcept = 0;
};
class TraceTrackerPresentation {
  public:
    virtual ~TraceTrackerPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<TraceTrackerCommit> prepare(const TraceTrackerUpdate &update) = 0;
};
} // namespace HackerElite
