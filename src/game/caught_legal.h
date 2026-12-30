// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view caughtLegalTarget = "hacker-elite:world.caught-legal";
// Prepares only legal requests. The complete caught caller must compose earlier
// consequences before publishing this candidate; this query changes no status.
// The schedule overload requires a world without an attached schedule so an
// event dispatcher can retain its detached due batch until full validation.
WorldSchedule prepareCaughtLegal(const ContentSet &content, const SessionState &state,
    const WorldSchedule &schedule, std::string_view rule, const SessionActorReference &actor, std::string_view computer,
    ScriptCancellation cancellation = {});
SessionState prepareCaughtLegal(const ContentSet &content, const SessionState &state,
    std::string_view rule, const SessionActorReference &actor, std::string_view computer, ScriptCancellation cancellation = {});
}
