// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "game/security_reset.h"

namespace HackerElite {
inline constexpr std::string_view caughtResponseTarget = "org.hackerelite.base:world.caught-response";
// Prepare a canonical actor's matching disconnect evidence and reset.
// Matching Player teardown needs the live security/UI owner and rejects here.
// The complete caught parent owns prefix/response/legal order and publication.
SessionState prepareCaughtConnection(const ContentSet &content, const SessionState &state,
    const SessionActorReference &actor, std::string_view computer, ScriptCancellation cancellation = {});
// Prepare warnings, fine assignments and direct code changes after disconnect,
// before legal requests. All changes remain private until the parent publishes.
SessionState prepareCaughtResponse(const ContentSet &content, const SessionState &state,
    const SessionActorReference &actor, std::string_view computer,
    const SecurityResetSource &source = {}, ScriptCancellation cancellation = {});
}
