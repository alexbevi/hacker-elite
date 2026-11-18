// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view actorRatingsTarget = "org.hackerelite.base:world.actor-ratings";
enum class ActorRatingKind { Person, Agent, Mailbox };
struct ActorRatingCreation {
    ActorRatingKind kind;
    std::int32_t rank = 0;
    SessionRatings prior{};
};
// Creation observes a new actor's constructor facts. Agent creation includes the
// preceding Person constructor and the selected requested rank.
SessionRatings createActorRatings(const ContentSet &content, const ActorRatingCreation &creation,
                                 ScriptCancellation cancellation = {});
// Only missing fields in a known canonical cohort may be prepared. Complete
// actors skip activation; no Player field, RNG, identity or other domain changes.
SessionState prepareActorRatingHistory(const ContentSet &content, const SessionState &state,
                                      ScriptCancellation cancellation = {});
} // namespace HackerElite
