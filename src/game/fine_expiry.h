// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view fineExpiryTarget = "hacker-elite:missions.fine-expiry";
// Null result explicitly disables the missing phase.
std::optional<std::uint32_t> fineExpiryInitialDeadline(const ContentSet &content, std::uint32_t now,
    bool newWorld, ScriptCancellation cancellation = {});
// Private due-list transaction. The caller owns dispatch and checked publication.
SessionState prepareFineExpiry(const ContentSet &content, const SessionState &state,
    ScriptCancellation cancellation = {});
// The caller discards both private candidates on failure and validates the complete world after reattaching the schedule.
void stageFineExpiry(const ContentSet &content, SessionState &world, WorldSchedule &schedule,
    ScriptCancellation cancellation = {});
class FineExpiryPlan {
public:
    FineExpiryPlan(const ContentSet &content, const SessionState &world, std::string_view target,
                   ScriptCancellation cancellation);
    const std::string &provider() const { return _provider; }
    std::size_t size() const { return _requests.size(); }
    bool finished() const { return _next == _requests.size(); }
    void scheduleNext(const ContentSet &content, const SessionState &world, WorldSchedule &queue,
                      std::string_view target, ScriptCancellation cancellation);
    std::uint32_t removeNext(SessionState &world);

private:
    struct Request {
        std::uint32_t id;
        std::int32_t amount;
        std::uint32_t dueDate;
    };
    std::size_t locateNext(const SessionState &world) const;
    std::vector<Request> _requests;
    std::string _provider;
    std::size_t _next = 0;
    bool _scheduled = false;
};

class FineExpiryEffects {
public:
    FineExpiryEffects(const ContentSet &content, SessionState &world, WorldSchedule &queue,
                      ScriptCancellation cancellation);
    void bind(std::vector<ScriptHostFunction> &hosts, std::string_view owner, const ResolvedBehavior &handler,
              bool namedExpiry, bool namedFollowup);
    void finish() const;
    const std::vector<std::uint32_t> &removed() const { return _removed; }
    std::size_t requestCount() const { return _requestCount; }
    const std::string &provider() const { return _plan.value().provider(); }
    bool applied = false;

private:
    const ContentSet &_content;
    SessionState &_world;
    WorldSchedule &_queue;
    ScriptCancellation _cancellation;
    std::optional<FineExpiryPlan> _plan;
    std::vector<std::uint32_t> _removed;
    std::size_t _requestCount = 0;
};

std::uint32_t fineExpiryDeadline(const ContentSet &content, std::uint32_t previous, bool initial,
    ScriptCancellation cancellation = {});
}
