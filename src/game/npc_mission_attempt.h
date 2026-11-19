// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "game/log_trace.h"
#include "game/security_reset.h"
#include "game/caught_response.h"

namespace HackerElite {
enum class NpcAttemptOutcome { Empty, Exhausted, Skipped, Caught };
struct NpcAttemptObservation {
    PersonId investigator;
    std::uint32_t mission = 0, scheduledDate = 0;
    std::uint64_t eventSequence = 0;
    std::string target, provider, admission;
    NpcAttemptOutcome outcome = NpcAttemptOutcome::Empty;
    std::int32_t culprit = -1, slot = -1;
    std::vector<LogTraceAttemptObservation> trace;
};
struct NpcMissionAttemptCandidate {
    SessionState state;
    WorldSchedule schedule;
    NpcAttemptObservation observation;
};
// The input/result world has no attached schedule; the event owner recombines it.
// Supports type 6 and empty queues; other head types reject.
// Captures the named population owner's current queue head. All banks, caught
// effects and head removal remain private until checked world publication.
NpcMissionAttemptCandidate prepareNpcMissionAttempt(const ContentSet &content, const SessionState &state,
    const WorldSchedule &schedule, std::string_view investigator, const SecurityResetSource &source = {},
    const CaughtPlayerDisconnect &disconnectPlayer = {}, ScriptCancellation cancellation = {});
std::string_view npcAttemptOutcomeName(NpcAttemptOutcome outcome) noexcept;
}
