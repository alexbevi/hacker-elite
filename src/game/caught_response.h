// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "game/security_reset.h"

namespace HackerElite {
inline constexpr std::string_view caughtResponseTarget = "org.hackerelite.base:world.caught-response";
// Prepare warning delivery and direct code changes after disconnect, before legal
// requests. Unsupported fine requests discard the complete private candidate.
SessionState prepareCaughtResponse(const ContentSet &content, const SessionState &state,
    const SessionActorReference &actor, std::string_view computer,
    const SecurityResetSource &source = {}, ScriptCancellation cancellation = {});
}
