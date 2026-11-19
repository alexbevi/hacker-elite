// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "content/content_set.h"

namespace HackerElite {
inline constexpr std::string_view caughtImmediateTarget = "org.hackerelite.base:world.caught-immediate";
// The trace completion caller captures known status; this query changes no state.
bool traceCaughtAllowed(const ContentSet &content, std::int32_t status, ScriptCancellation cancellation = {});
// Prepare the native prefix before action bits: recent hacks, existing criminal
// history, Uplink and Neuromancer. No connection/code/fine/legal effect is implied.
SessionState prepareCaughtImmediate(const ContentSet &content, const SessionState &state,
    const SessionActorReference &actor, std::string_view computer, ScriptCancellation cancellation = {});
}
