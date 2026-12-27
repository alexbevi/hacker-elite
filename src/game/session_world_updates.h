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
enum class WorldUpdateExecution { Inline, Background };

// Owns a single world proposal for the session. All operations are serialized
// by the caller. No caller can publish the underlying command directly.
class SessionWorldUpdates {
public:
    explicit SessionWorldUpdates(GameSession &session, WorldUpdateExecution execution = WorldUpdateExecution::Inline);
    ~SessionWorldUpdates();
    SessionWorldUpdates(const SessionWorldUpdates &) = delete;
    SessionWorldUpdates &operator=(const SessionWorldUpdates &) = delete;

    // Paused updates have no proposal.
    std::optional<WorldUpdateId> propose(std::uint32_t now);
    // Poll a pending worker job or start a tick. The SDL owner keeps rendering
    // and processing input while a detached tick holds the simulation clock.
    std::optional<WorldUpdateId> advance(std::uint32_t now);
    bool backgroundPending() const;
    bool holdingClock() const;
    // Release the clock hold without waiting for the cancelled worker.
    void discard() noexcept;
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
    struct Worker;
    GameSession &_session;
    WorldUpdateExecution _execution;
    std::unique_ptr<Worker> _worker;
    std::optional<Pending> _pending;
};
} // namespace HackerElite
