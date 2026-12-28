// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/caught_response.h"
#include "scripts/program.h"

namespace HackerElite {
inline constexpr std::string_view npcTraceConsequencesTarget = "hacker-elite:missions.npc-trace-consequences";
inline constexpr std::string_view playerTraceConsequencesTarget = "hacker-elite:missions.player-trace-consequences";
inline constexpr std::string_view activeTraceConsequencesTarget = "hacker-elite:world.active-trace-consequences";

struct CaughtConsequencesRequest {
    std::string_view behavior;
    SessionActorReference actor;
    std::string_view location;
    std::optional<std::int32_t> passiveStatus;
};

struct CaughtConsequencesResult {
    bool applied = false;
    std::string admissionProvider;
};

class CaughtConsequencesError : public ScriptError {
public:
    using ScriptError::ScriptError;
};

CaughtConsequencesResult applyCaughtConsequences(const ContentSet &content, SessionState &candidate,
    const CaughtConsequencesRequest &request, const SecurityResetSource &source,
    const CaughtPlayerDisconnect &disconnectPlayer, const ScriptCancellation &cancellation,
    WorldSchedule *detachedSchedule = nullptr);
}
