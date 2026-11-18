// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view actorWorldTarget = "org.hackerelite.base:world.actors";
// Current gameplay has no non-Player connection trace executor.
void validateActorConnectionsGameplay(const SessionState &state);
struct ActorWorldContext { bool newMailboxes = false; };
// Unknown owner domains stay unknown; preparation preserves known order and facts.
SessionState prepareActorWorld(const ContentSet &content, const SessionState &state,
                              ScriptCancellation cancellation = {}, ActorWorldContext context = {});
}
