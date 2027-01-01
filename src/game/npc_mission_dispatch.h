// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "engine/pack_rule.h"
#include "game/session_state.h"
#include "game/company_world.h"
#include <functional>
#include <optional>
#include <span>

namespace HackerElite {
inline constexpr std::string_view npcMissionDispatchTarget = "hacker-elite:missions.npc-dispatch";

struct NpcInvestigator {
    std::string name;
    bool targetable;
    std::optional<std::int32_t> rating;
    std::optional<std::int32_t> status;
    bool mailbox = false;
};
struct NpcMissionOffer {
    std::uint32_t id, date, type, difficulty;
    std::int32_t minimumRating;
    std::string hacker;
    bool priority;
};
struct NpcInvestigatorChoice {
    // Captured actor-cohort index, or -1 to request an agent factory.
    std::int32_t person;
    SessionRandomState randomSeed;
    bool operator==(const NpcInvestigatorChoice &) const = default;
};
struct NpcMissionChoice {
    // Zero means that the selected rule did not request assignment.
    std::uint32_t mission, attemptDate;
    SessionRandomState randomSeed;
    bool operator==(const NpcMissionChoice &) const = default;
};
// Invoked at the selected assignment boundary, before subsequent delay draws.
// The callback owns a private world and returns its resulting RNG state.
using NpcMissionAssignment = std::function<SessionRandomState(std::uint32_t, SessionRandomState)>;
// Inputs and callbacks are borrowed only during synchronous preparation.
class NpcMissionDispatchRule {
  public:
    explicit NpcMissionDispatchRule(const ContentSet &content, ScriptCancellation cancellation = {},
                                    std::string_view target = npcMissionDispatchTarget);
    NpcMissionDispatchRule(const NpcMissionDispatchRule &) = delete;
    NpcMissionDispatchRule &operator=(const NpcMissionDispatchRule &) = delete;
    SessionNpcWorld initialize(const SessionPopulation &population);
    NpcInvestigatorChoice chooseAgent(std::span<const NpcInvestigator> people, SessionRandomState seed);
    NpcMissionChoice chooseMission(std::span<const NpcMissionOffer> offers, std::string_view investigator,
        std::int32_t rating, std::uint32_t now, std::uint32_t notificationDate, SessionRandomState seed,
        const NpcMissionAssignment &assign = {});
    std::uint32_t nextDeadline(std::uint32_t date, bool initial = false);
    bool checkActive();
    void cancel() noexcept { _failed = true; }
    const std::string &provider() const { return _provider; }
  private:
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    std::string _target, _provider;
    bool _failed = false;
};
// Missing population remains unknown. Known NPC facts skip selected preparation.
SessionState prepareNpcWorld(const ContentSet &content, const SessionState &state,
                             ScriptCancellation cancellation = {}, bool opening = false);

struct NpcDispatchObservation {
    PersonId investigator = 0;
    std::uint32_t mission = 0, attemptDate = 0, nextDate = 0, scheduledDate = 0;
    std::uint64_t eventSequence = 0;
    std::size_t cohort = 0, offers = 0, linksAdded = 0, codesChanged = 0;
    bool created = false;
    std::optional<std::int32_t> advance;
    std::string provider, assignment, factory;
};
// Operates on a private world owned by the calling transaction.
void prepareNpcInvestigator(const ContentSet &content, SessionState &candidate, const CompanyWorldSource &source,
                            NpcDispatchObservation &observed, ScriptCancellation cancellation = {},
                            std::string_view target = npcMissionDispatchTarget);
NpcDispatchObservation stageNpcMissionDispatch(const ContentSet &content, SessionState &candidate,
    const WorldSchedule &schedule, std::uint32_t notificationDate, const CompanyWorldSource &source,
    ScriptCancellation cancellation, std::string_view target = npcMissionDispatchTarget);
struct NpcAttemptRequest {
    PackBehaviorId event;
    PersonId investigator;
    std::uint32_t mission, deadline;
};
void queueNpcAttempt(const ContentSet &content, const SessionState &candidate, WorldSchedule &schedule,
                     NpcAttemptRequest request, const ScriptCancellation &cancellation);
void queueNpcDispatchAttempt(const ContentSet &content, const SessionState &candidate, WorldSchedule &schedule,
                             const NpcDispatchObservation &observation, const ScriptCancellation &cancellation,
                             PackBehaviorId event = {basePackId, npcAttemptEventName});

struct NpcMissionDispatchCandidate {
    SessionState state;
    WorldSchedule schedule;
    NpcDispatchObservation observation;
};
// The candidate includes any named attempt. The event handler chooses the next dispatch date.
NpcMissionDispatchCandidate prepareNpcMissionDispatch(const ContentSet &content, const SessionState &state,
    const WorldSchedule &schedule, std::uint32_t notificationDate, const CompanyWorldSource &source = {},
    ScriptCancellation cancellation = {});
} // namespace HackerElite
