// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include <optional>

namespace HackerElite {
struct SessionState;
struct WorldSchedule;
// One transient clock/provider instance per prepared session. Content outlives it.
// The millisecond boundary and Lua locals are not persisted.
class SessionClock {
public:
    explicit SessionClock(const ContentSet &content, ScriptCancellation cancellation = {});
    SessionClock(const SessionClock &) = delete;
    SessionClock &operator=(const SessionClock &) = delete;
    // Apply at most one selected step. A positive result consumes now, including
    // at the date limit. Failure preserves date and permanently stops this clock.
    void update(std::uint32_t &date, unsigned speed, std::uint32_t now);
    void update(SessionState &state, std::uint32_t now);
    void rebase(std::uint32_t now) { _lastUpdate = now; }
    bool failed() const { return _failed; }
    const std::string &provider() const { return _instance->provider(); }

private:
    struct Step { std::uint32_t seconds; bool shiftHead, forceWorld; };
    void advance(std::uint32_t &date, unsigned speed, std::uint32_t now, WorldSchedule *schedule,
                 std::uint32_t *worldNextUpdate, std::optional<std::uint32_t> *interest);
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    std::uint32_t _lastUpdate = 0;
    bool _failed = false;
    bool _invoking = false;
    std::optional<Step> _pending;
};
} // namespace HackerElite
