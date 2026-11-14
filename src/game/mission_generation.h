// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "content/content_set.h"

namespace HackerElite {
inline constexpr std::string_view missionGenerationTarget = "org.hackerelite.base:missions.generate";
// Opening a newly created world calls this once, after company/board preparation.
// Restoring an existing world never replays its initial population.
SessionState prepareInitialMissionOffers(const ContentSet &content, const SessionState &state,
                                        ScriptCancellation cancellation = {});
} // namespace HackerElite
