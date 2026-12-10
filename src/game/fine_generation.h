// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view fineGenerationTarget = "org.hackerelite.base:missions.fine";
struct FineGenerationRequest {
    SessionActorReference payer;
    std::string company;
    std::int32_t amount = 0;
    std::uint32_t dueDate = 0;
    SessionText offence;
};
struct GeneratedFine {
    SessionMission mission;
    SessionRandomState randomSeed;
};
// The parent must publish assignment, nextMissionId and RNG together. This
// factory never grants an offer, changes an account or starts a daily phase.
GeneratedFine generateFine(const ContentSet &content, const SessionState &state,
    const FineGenerationRequest &request, ScriptCancellation cancellation = {});
}
