// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "scripts/extended_math.h"

namespace HackerElite {
enum class FileCopierPhase { Source, Downloading, Destination, Stored };
struct FileCopierState {
    FileCopierPhase phase = FileCopierPhase::Source;
    std::int32_t required = 0, completed = 0;
    bool operator==(const FileCopierState &) const = default;
};
struct FileCopierSource {
    bool bound = false, remote = false, available = false;
};
enum class FileCopierTargetKind { Other, Bank, Message };
struct FileCopierTarget {
    FileCopierTargetKind kind = FileCopierTargetKind::Other;
    bool available = false, placementFree = false;
    std::int32_t size = 0;
};
struct FileCopierBandwidth {
    std::int32_t modem, limit;
};
struct FileCopierWork {
    std::int32_t units;
    bool visible, connected;
};
enum class FileCopierAction { None, BindSource, Store, Attach, ClearSource, Retire };
std::string_view fileCopierActionName(FileCopierAction action);
struct FileCopierEvaluation {
    FileCopierState state;
    FileCopierAction action;
};
// Evaluates candidates only. Source/destination identity, metadata cloning and
// publication remain checked C++ operations; this rule cannot write a bank.
class FileCopierRule {
  public:
    explicit FileCopierRule(const ContentSet &content, ScriptCancellation cancellation = {});
    FileCopierRule(const FileCopierRule &) = delete;
    FileCopierRule &operator=(const FileCopierRule &) = delete;
    FileCopierEvaluation target(const FileCopierState &current, FileCopierSource source, FileCopierTarget target,
                                FileCopierBandwidth bandwidth);
    FileCopierEvaluation advance(const FileCopierState &current, FileCopierSource source, FileCopierWork work);
    bool requestsPickup(const FileCopierEvaluation &result, bool visible, bool eligible);
    bool checkActive();

  private:
    enum class Event { Idle, Target, Tick };
    FileCopierEvaluation invoke(const FileCopierState &current);
    void fail() noexcept;
    ScriptCancellation _cancellation;
    ScriptExtendedMath _math;
    std::unique_ptr<BehaviorInstance> _instance, _reselection;
    std::optional<FileCopierEvaluation> _pending;
    FileCopierSource _source;
    FileCopierTarget _target;
    FileCopierBandwidth _bandwidth{1, 1};
    FileCopierWork _work{0, false, false};
    Event _event = Event::Idle;
    bool _selectsPickup = false;
    bool _failed = false;
};
} // namespace HackerElite
