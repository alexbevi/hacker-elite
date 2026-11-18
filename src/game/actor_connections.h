// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view actorConnectionsTarget = "org.hackerelite.base:world.actor-connections";
enum class ActorConnectionKind { Person, Agent, Mailbox };
// Borrowed world/host observations last until this fresh query closes. Creation
// runs after the parent has declared the actor's final kind and local host.
SessionActorConnection createActorConnection(const ContentSet &content, const SessionState &world,
    ActorConnectionKind kind, std::optional<std::string_view> localHost, ScriptCancellation cancellation = {});
// Unknown history alone reaches the selected rule. Known raw observations and
// the Player's separate connection owners remain unchanged.
SessionState prepareActorConnectionHistory(const ContentSet &content, const SessionState &state,
    ScriptCancellation cancellation = {});
}
