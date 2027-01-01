// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <functional>
#include <memory>

namespace HackerElite {
enum class IpLookupPhase { Input, Pending, Result };
struct IpLookupState {
    IpLookupPhase phase = IpLookupPhase::Input;
    std::int64_t resultSecond = 0;
    bool operator==(const IpLookupState &) const = default;
};
enum class IpLookupOutcome { Reset, Missing, Located, Reported };
struct IpLookupChange {
    IpLookupOutcome outcome;
    std::optional<SessionText> name;
};
class IpLookupPresentationCommit {
  public:
    virtual ~IpLookupPresentationCommit() = default;
    virtual bool current() const noexcept = 0;
    virtual void publish() noexcept = 0;
};
class IpLookupPresentation {
  public:
    virtual ~IpLookupPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::string text() const = 0;
    virtual std::unique_ptr<IpLookupPresentationCommit> prepare(const IpLookupChange &change) = 0;
    // Preflight affected Links before invoking the checked publisher once.
    virtual void publishWorld(const SessionState &preview, const std::function<void()> &publish) = 0;
};
} // namespace HackerElite
