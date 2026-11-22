// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_world_updates.h"
#include "game/game_session.h"
#include <atomic>
#include <utility>

namespace HackerElite {
namespace {
// A replaced Desktop can produce proposals for the same session revision.
std::uint64_t nextSequence() {
    static std::atomic<std::uint64_t> next{1};
    auto sequence = next.load(std::memory_order_relaxed);
    do {
        if (sequence == UINT64_MAX)
            throw std::overflow_error("World update sequence exhausted");
    } while (!next.compare_exchange_weak(sequence, sequence + 1, std::memory_order_relaxed));
    return sequence;
}
} // namespace

bool SessionWorldUpdates::current(WorldUpdateId id) const {
    return _session.state() && id.revision == _session.revision();
}

std::optional<WorldUpdateId> SessionWorldUpdates::propose(std::uint32_t now) {
    if (_pending && current(_pending->id))
        throw std::logic_error("A world update is already awaiting a reply");
    _pending.reset();

    auto command = prepareSessionCommand(_session, UpdateSessionWorld{now});
    if (!command.pending())
        return {};
    const WorldUpdateId id{_session.revision(), nextSequence()};
    _pending.emplace(Pending{id, std::move(command)});
    return id;
}

const SessionSecurityChange &SessionWorldUpdates::preview(WorldUpdateId id) const {
    if (!_pending || _pending->id != id || !current(id))
        throw std::logic_error("World update preview is stale or unavailable");
    return *_pending->command.world();
}

std::optional<SessionWorldUpdates::Pending> SessionWorldUpdates::take(WorldUpdateId id) {
    if (!_pending || _pending->id != id)
        return {};
    auto pending = std::exchange(_pending, std::nullopt);
    return current(id) ? std::move(pending) : std::nullopt;
}

bool SessionWorldUpdates::reply(WorldUpdateId id, WorldUpdateDecision decision) {
    auto pending = take(id);
    if (!pending)
        return false;
    if (decision == WorldUpdateDecision::Accept)
        pending->command.commit(_session);
    return true;
}

SessionPublication SessionWorldUpdates::acceptTerminal(WorldUpdateId id, const SessionStorage &storage,
                                                       const ContentSet &content) {
    auto pending = take(id);
    if (!pending)
        throw std::logic_error("Terminal world update proposal is stale or unavailable");
    return pending->command.completeTerminal(_session, storage, content);
}
} // namespace HackerElite
