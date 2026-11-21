// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/log_deleter.h"
#include "game/log_modifier.h"
#include "game/log_undeleter.h"
#include "game/session_log_target.h"
#include <functional>

namespace HackerElite {
struct LogDeleterChange {
    LogDeletionWork before, after;
    LogDeletionOutcome outcome;
    float version;
    std::size_t extent;
    std::optional<LogTargetPosition> target;
    bool pickup = false, retired = false;
    // Borrowed only during the synchronous prepare call.
    std::span<const LogDeletionSample> samples = {};
};
class LogToolPresentationCommit {
  public:
    virtual ~LogToolPresentationCommit() = default;
    virtual void publish() noexcept = 0;
};
using LogDeleterPresentationCommit = LogToolPresentationCommit;
using LogUndeleterPresentationCommit = LogToolPresentationCommit;
class LogDeleterPresentation {
  public:
    virtual ~LogDeleterPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<LogDeleterPresentationCommit> prepare(const LogDeleterChange &change) = 0;
    // Preflight affected pages, then call publish once. No throwing work follows it.
    virtual void publishWorld(const SessionState &preview, const std::function<void()> &publish) = 0;
};
struct LogUndeleterChange {
    LogRecoveryWork before, after;
    LogRecoveryOutcome outcome;
    float version;
    std::size_t extent;
    std::optional<LogTargetPosition> target;
    bool pickup = false, retired = false;
    // Borrowed only during the synchronous prepare call.
    std::span<const LogRecoverySample> samples = {};
};
class LogUndeleterPresentation {
  public:
    virtual ~LogUndeleterPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<LogUndeleterPresentationCommit> prepare(const LogUndeleterChange &change) = 0;
    virtual void publishWorld(const SessionState &preview, const std::function<void()> &publish) = 0;
};
enum class LogModifierPhase { Target, Editing, Working, Finished };
struct LogModifierState {
    LogModifierPhase phase = LogModifierPhase::Target;
    std::optional<LogModificationDraft> draft;
    std::int32_t required = 0, remaining = 0;
};
class LogModifierPresentation {
  public:
    virtual ~LogModifierPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<LogToolPresentationCommit> prepare(const LogModifierState &state,
                                                               std::optional<LogTargetPosition> target) = 0;
    virtual void publishWorld(const SessionState &preview, const std::function<void()> &publish) = 0;
};
class LogToolTargetCommit {
  public:
    virtual ~LogToolTargetCommit() = default;
    virtual bool admitted() const = 0;
    // Validate task/view lifetime before security, then publish the prepared view.
    virtual void commit(const std::function<void()> &publishSecurity) = 0;
};
} // namespace HackerElite
