// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
struct ObituaryFacts {
    std::string handle;
    std::uint32_t date;
    SessionText reason;
    // The resolved person's linked-account total, not just the primary account.
    std::int32_t balance, uplink, neuromancer, specialMissions, livesRuined,
        systemsDestroyed, highSecurityHacks, uplinkScore, gatewayValue;
    bool demo, warez;
    bool operator==(const ObituaryFacts &) const = default;
};
// Requires captured facts, including the raw special-mission mask and gateway
// definition value. Returns a private result without publishing terminal state.
SessionObituary prepareObituary(const ContentSet &content, const ObituaryFacts &facts,
                               ScriptCancellation cancellation = {});
// Captures current canonical facts for an explicit ordinary game-over request.
// Missing history rejects. Publication and live terminal presentation are separate.
SessionObituary captureObituary(const ContentSet &content, const SessionState &state,
                               SessionText reason, ScriptCancellation cancellation = {});
} // namespace HackerElite
