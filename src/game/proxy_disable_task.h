// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/security_disable.h"
#include "game/session_state.h"
#include <functional>

namespace HackerElite {
enum class ProxyDisablePhase { Idle, Analyze, Disable, Failed, Success };
struct ProxyDisableState {
    ProxyDisablePhase phase = ProxyDisablePhase::Idle;
    std::int32_t required = 0, completed = 0;
    bool operator==(const ProxyDisableState &) const = default;
};
struct ProxyDisableChange {
    ProxyDisableState before, after;
    std::optional<SecurityDisableWork> work;
    bool retired = false;
};
class ProxyDisableCommit {
  public:
    virtual ~ProxyDisableCommit() = default;
    virtual void publish() noexcept = 0;
};
class ProxyDisablePresentation {
  public:
    virtual ~ProxyDisablePresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<ProxyDisableCommit> prepare(const ProxyDisableChange &change) = 0;
    // Preflight affected views, then publish once. No throwing work follows it.
    virtual void publishWorld(const SessionState &preview, const std::function<void()> &publish) = 0;
};
} // namespace HackerElite
