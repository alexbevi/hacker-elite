// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/log_deleter.h"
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
class LogDeleterPresentationCommit {
  public:
    virtual ~LogDeleterPresentationCommit() = default;
    virtual void publish() noexcept = 0;
};
class LogDeleterPresentation {
  public:
    virtual ~LogDeleterPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<LogDeleterPresentationCommit> prepare(const LogDeleterChange &change) = 0;
    // Preflight affected pages, then call publish once. No throwing work follows it.
    virtual void publishWorld(const SessionState &preview, const std::function<void()> &publish) = 0;
};
class LogDeleterTargetCommit {
  public:
    virtual ~LogDeleterTargetCommit() = default;
    virtual LogDeletionOutcome outcome() const = 0;
    // Validate task/view lifetime before the session publishes its security
    // candidate, then publish the prepared task/view without further failure.
    virtual void commit(const std::function<void()> &publishSecurity) = 0;
};
} // namespace HackerElite
