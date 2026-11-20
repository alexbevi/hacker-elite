// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <memory>
#include <stdexcept>
#include <utility>

namespace HackerElite {
class GameSession;
// Session outlives this value. Publication checks the complete captured world
// and connection before swapping prepared links and revealing the target.
class SessionLinkDiscovery {
public:
    SessionLinkDiscovery(const SessionLinkDiscovery &) = delete;
    SessionLinkDiscovery &operator=(const SessionLinkDiscovery &) = delete;
    SessionLinkDiscovery(SessionLinkDiscovery &&other) noexcept
        : _owner(std::exchange(other._owner, nullptr)), _revision(other._revision), _epoch(other._epoch),
          _before(std::move(other._before)), _after(std::move(other._after)), _address(std::move(other._address)) {}
    const SessionState &state() const {
        if (!_owner) throw std::logic_error("Consumed link discovery preparation");
        return *_after;
    }
private:
    friend class GameSession;
    SessionLinkDiscovery(const GameSession *owner, std::uint64_t revision, std::uint64_t epoch,
        std::unique_ptr<SessionState> before, std::unique_ptr<SessionState> after, std::optional<std::string> address)
        : _owner(owner), _revision(revision), _epoch(epoch), _before(std::move(before)),
          _after(std::move(after)), _address(std::move(address)) {}
    const GameSession *_owner;
    std::uint64_t _revision, _epoch;
    std::unique_ptr<SessionState> _before, _after;
    std::optional<std::string> _address;
};
} // namespace HackerElite
