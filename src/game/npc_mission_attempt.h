// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "game/log_trace.h"
#include "game/security_reset.h"
#include "game/caught_response.h"
#include "game/npc_connection.h"
#include "game/trace_admission.h"
#include "game/bank_transfer.h"

namespace HackerElite {
inline constexpr std::string_view npcMissionAttemptTarget="hacker-elite:missions.npc-attempt";
struct NpcAttemptRules {
    std::string_view attempt = npcMissionAttemptTarget;
    std::string_view queue = "hacker-elite:missions.npc-attempt-queue";
};
enum class NpcAttemptOutcome { Empty, QueueDeclined, Exhausted, Skipped, Caught, Ignored, FilesStolen, FilesDeleted, Retained, FileConsequences, MoneyTransferred, TransferRefused, MoneyConsequences, ComputerStopped };
struct NpcAttemptObservation {
    PersonId investigator;
    std::uint32_t mission = 0, scheduledDate = 0;
    std::uint64_t eventSequence = 0;
    std::string target, provider, admission;
    NpcAttemptOutcome outcome = NpcAttemptOutcome::Empty;
    std::int32_t culprit = -1, slot = -1;
    std::vector<LogTraceAttemptObservation> trace;
    std::string policy, completionProvider, settlementProvider;
    std::optional<BankTransferOutcome> settlement;
    std::optional<bool> runningBefore;
    std::optional<NpcConnectionObservation> connection;
    TraceAdmissionResult completion;
    std::size_t filesRemoved = 0;
    bool completed = false, consumed = false, caught = false;
};
NpcAttemptObservation stageNpcMissionAttempt(const ContentSet &content, SessionState &candidate,
    WorldSchedule &schedule, std::string_view investigator, const SecurityResetSource &source,
    const CaughtPlayerDisconnect &disconnectPlayer, ScriptCancellation cancellation,
    const CompanyWorldSource &worldSource, NpcAttemptRules rules = {});
void completeNpcMissionAttempt(const ContentSet &content, SessionState &candidate, const WorldSchedule &schedule,
                            const NpcAttemptObservation &observation, const ScriptCancellation &cancellation);

struct NpcMissionAttemptCandidate {
    SessionState state;
    WorldSchedule schedule;
    NpcAttemptObservation observation;
};
// The input/result world has no attached schedule; the event owner recombines it.
// Selected dispatch supports trace/ALL-file/bank-transfer/shutdown attempts and native no-op cases.
// Bank changes, caught effects and removal of the selected mission publish together.
NpcMissionAttemptCandidate prepareNpcMissionAttempt(const ContentSet &content, const SessionState &state,
    const WorldSchedule &schedule, std::string_view investigator, const SecurityResetSource &source = {},
    const CaughtPlayerDisconnect &disconnectPlayer = {}, ScriptCancellation cancellation = {},
    const CompanyWorldSource &worldSource = {});
std::string_view npcAttemptOutcomeName(NpcAttemptOutcome outcome) noexcept;
}
