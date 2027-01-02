// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "content/content_set.h"
#include <map>
#include <set>

namespace HackerElite {
struct WorldEvent;
class AssignmentDeadline {
public:
    void bind(std::vector<ScriptHostFunction> &actions, const ContentSet &content, SessionState &candidate,
              const WorldEvent &event, const ResolvedBehavior &handler, std::vector<std::uint32_t> &expired,
              ScriptCancellation cancellation);

private:
    std::optional<bool> _approved;
};

inline constexpr std::string_view missionExpiryTarget = "hacker-elite:missions.expire";
struct MissionExpiryResult {
    SessionState state;
    bool logsChanged = false;
};
class MissionExpiryPlan {
public:
    bool pruneLogs(SessionState &state);
    void pruneNews(SessionState &state);
    void removeOffers(SessionState &state);
    bool finished() const { return _logsPruned && _newsPruned && _offersRemoved; }

private:
    friend class MissionExpiry;
    MissionExpiryPlan() = default;

    std::set<std::uint32_t> _removals;
    std::map<std::string, std::int64_t, std::less<>> _logCutoffs;
    std::size_t _newsCount = 0;
    std::set<std::size_t> _newsRemovals;
    bool _logsPruned = false;
    bool _newsPruned = false;
    bool _offersRemoved = false;
};

// Content outlives this owner. Commands use fresh VMs and stage world changes;
// cancellation/provider failure retires the owner until the next session.
class MissionExpiry {
  public:
    explicit MissionExpiry(const ContentSet &content, ScriptCancellation cancellation = {});
    MissionExpiry(const MissionExpiry &) = delete;
    MissionExpiry &operator=(const MissionExpiry &) = delete;
    MissionExpiryPlan prepare(const SessionState &state, std::string_view target = missionExpiryTarget);
    bool bindEvent(std::vector<ScriptHostFunction> &actions, std::optional<MissionExpiryPlan> &plan,
                   SessionState &candidate, const WorldEvent &event, const ResolvedBehavior &handler,
                   bool effectRegistered, bool &logsChanged);
    void bindLegacyEvent(std::vector<ScriptHostFunction> &actions, std::optional<MissionExpiryPlan> &plan,
                         SessionState &candidate, bool &logsChanged, std::optional<std::string> &provider,
                         std::optional<std::uint32_t> originalDate);
    void bindLegacyEffects(std::vector<ScriptHostFunction> &actions, std::optional<MissionExpiryPlan> &plan,
                           SessionState &candidate, bool &logsChanged, std::optional<std::string> &provider);
    MissionExpiryResult expire(const SessionState &state);
    std::uint32_t nextDeadline(std::uint32_t date, bool initial = false,
                               std::string_view target = missionExpiryTarget);
    bool checkActive();
    void cancel() noexcept { _failed = true; }
  private:
    std::string_view legacyProvider(std::optional<std::string> &provider);
    void prepareEvent(std::optional<MissionExpiryPlan> &plan, SessionState &candidate, std::string_view target);
    void settleEvent(std::optional<MissionExpiryPlan> &plan, SessionState &candidate,
                     bool &logsChanged, std::string_view target);
    void bindEffects(std::vector<ScriptHostFunction> &actions, std::optional<MissionExpiryPlan> &plan,
                     SessionState &candidate, bool &logsChanged, bool scriptedOrder);
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    bool _failed = false;
};
} // namespace HackerElite
