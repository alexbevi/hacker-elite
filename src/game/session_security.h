// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "game/world_security.h"
#include <map>

namespace HackerElite {
class GameSession;
struct SessionSecuritySnapshot {
    SecurityState progress;
    std::int32_t remaining;
};
class SessionSecurity {
  public:
    SessionSecurity(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation);
    ~SessionSecurity();
    void cancel() noexcept;

  private:
    friend class GameSession;
    friend class SessionSecurityChange;
    void connectionChanged() noexcept;
    struct Connection;
    WorldSecurity _rule;
    std::string _bank;
    std::map<std::string, std::optional<SecurityComputer>, std::less<>> _computers;
    std::unique_ptr<Connection> _connection;
    std::uint64_t _epoch = 0;
    std::uint32_t _nextUpdate = 0;
};
// Owns the before/after snapshots used by presentation preflight. The GameSession
// outlives this command. A move consumes it; commit rechecks its captured inputs.
class SessionSecurityChange {
  public:
    SessionSecurityChange(SessionSecurityChange &&) noexcept;
    SessionSecurityChange &operator=(SessionSecurityChange &&) noexcept;
    ~SessionSecurityChange();
    SessionSecurityChange(const SessionSecurityChange &) = delete;
    SessionSecurityChange &operator=(const SessionSecurityChange &) = delete;
    const SessionState &state() const;
    bool caught() const;
    SecurityCaughtOutcome outcome() const;
    const std::vector<std::int32_t> &accounts() const;

  private:
    friend class GameSession;
    struct Data;
    explicit SessionSecurityChange(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};
} // namespace HackerElite
