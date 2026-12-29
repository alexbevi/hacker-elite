// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "content/content_set.h"

namespace HackerElite {
inline constexpr std::string_view missionContactFactsTarget = "hacker-elite:missions.contact-facts";
// Fill missing durable facts through selected policy. Known values, RNG and all
// other world data are preserved; failure discards the complete candidate.
SessionState prepareMissionContactFacts(const ContentSet &content, SessionState result,
                                       ScriptCancellation cancellation = {},
                                       std::string_view target = missionContactFactsTarget);
} // namespace HackerElite
