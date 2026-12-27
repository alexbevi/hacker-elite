// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_set.h"
#include "game/game_date.h"
#include "game/session_random.h"
#include <functional>

namespace HackerElite {

struct SessionStartDate {
    GameDate date;
    SessionRandom random;
    std::string provider;
};

// Prepare from a copy of the current generator. The caller publishes both returned
// values only with its complete candidate; provider failure cannot advance live RNG.
SessionStartDate chooseSessionStartDate(const ContentSet &content, SessionRandom random,
                                      ScriptCancellation cancellation = {});

struct SessionState;
struct OpeningWorldFacts {
    GameDate date;
    std::int32_t playerRank;
};
bool usesWorldWarmup(const ContentSet &content, ScriptCancellation cancellation = {});
OpeningWorldFacts openingWorldFacts(const ContentSet &content, ScriptCancellation cancellation);
void runWorldWarmup(const ContentSet &content, SessionState &state,
                    const std::function<void()> &update,
                    const std::function<void(bool)> &starter,
                    ScriptCancellation cancellation);

} // namespace HackerElite
