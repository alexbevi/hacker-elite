// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/security_disable.h"
#include "game/session_state.h"
#include <functional>

namespace HackerElite {
enum class SecurityDisablePhase { Idle, Analyze, Disable, Failed, Success };
struct SecurityDisableState {
    SecurityDisablePhase phase = SecurityDisablePhase::Idle;
    std::int32_t required = 0, completed = 0;
    bool operator==(const SecurityDisableState &) const = default;
};
struct SecurityDisableChange {
    SecurityDisableState before, after;
    std::optional<SecurityDisableWork> work;
    bool retired = false;
};
class SecurityDisableCommit {
  public:
    virtual ~SecurityDisableCommit() = default;
    virtual void publish() noexcept = 0;
};
class SecurityDisablePresentation {
  public:
    virtual ~SecurityDisablePresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<SecurityDisableCommit> prepare(const SecurityDisableChange &change) = 0;
    // Preflight affected views, then publish once. No throwing work follows it.
    virtual void publishWorld(const SessionState &preview, const std::function<void()> &publish) = 0;
};
} // namespace HackerElite
