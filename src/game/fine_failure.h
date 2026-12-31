// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
std::string selectLegacyFineFollowup(const ContentSet &content, const ScriptCancellation &cancellation);
// Prepares legal requests only. The parent owns due checks, assignment removal,
// explicit failure effects and complete-world publication.
SessionState prepareUnpaidFine(const ContentSet &content, const SessionState &state,
    const SessionActorReference &actor, std::int32_t amount, std::string_view target, ScriptCancellation cancellation = {});
// The world has no attached schedule while its caller owns a detached due batch.
WorldSchedule prepareUnpaidFineRequests(const ContentSet &content, const SessionState &world,
    const WorldSchedule &schedule, const SessionActorReference &actor, std::int32_t amount,
    std::string_view target, ScriptCancellation cancellation = {});
}
