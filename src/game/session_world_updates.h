// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/session_command.h"

namespace HackerElite {
struct WorldUpdateId {
    std::uint64_t revision;
    std::uint64_t sequence;
    bool operator==(const WorldUpdateId &) const = default;
};

enum class WorldUpdateDecision { Accept, Reject };

// Owns a single world proposal for the session. All operations are serialized
// by the caller. No caller can publish the underlying command directly.
class SessionWorldUpdates {
public:
    explicit SessionWorldUpdates(GameSession &session) : _session(session) {}
    SessionWorldUpdates(const SessionWorldUpdates &) = delete;
    SessionWorldUpdates &operator=(const SessionWorldUpdates &) = delete;

    // Paused updates have no proposal.
    std::optional<WorldUpdateId> propose(std::uint32_t now);
    // Borrowed on the owner thread until the proposal is answered or retired.
    const SessionSecurityChange &preview(WorldUpdateId id) const;
    // A stale or duplicate reply has no effect, including on a newer proposal.
    bool reply(WorldUpdateId id, WorldUpdateDecision decision);
    SessionPublication acceptTerminal(WorldUpdateId id, const SessionStorage &storage, const ContentSet &content);

private:
    struct Pending {
        WorldUpdateId id;
        PreparedSessionCommand command;
    };
    bool current(WorldUpdateId id) const;
    std::optional<Pending> take(WorldUpdateId id);
    GameSession &_session;
    std::optional<Pending> _pending;
};
} // namespace HackerElite
