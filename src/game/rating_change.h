// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "content/content_set.h"

namespace HackerElite {
inline constexpr std::string_view ratingChangeTarget = "org.hackerelite.base:world.rating-change";
enum class RatingScore { Uplink, Neuromancer };
// Requires complete canonical rating history. Returns a private, complete world
// with the selected values/notices; changes no RNG, money, grants or missions.
SessionState prepareRatingChange(const ContentSet &content, const SessionState &state,
    const SessionActorReference &actor, RatingScore score, std::int32_t delta,
    ScriptCancellation cancellation = {});
}
