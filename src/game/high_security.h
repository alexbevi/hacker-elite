// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/world_authentication.h"

namespace HackerElite {
struct SecuritySystemState;
std::string_view securityChallengeName(SecurityChallengeKind kind);
struct HighSecurityReview {
    std::vector<SessionSecurityChallenge> challenges;
    unsigned traceRequests = 0;
};
struct HighSecurityFinish {
    std::vector<SessionSecurityChallenge> challenges;
    std::optional<RemotePrincipal> principal;
};
enum class HighSecurityFamily { Criminal, Bank };
// Captured bank roles with known parent requirements, including a custom empty list.
bool hasBankAdministration(const SessionState &state, std::string_view address);
struct HighSecuritySetup {
    std::vector<SessionSecurityChallenge> challenges;
    std::optional<std::int32_t> cypherDifficulty;
};
// Fresh selected queries return owned candidates. They neither grant live access
// nor mutate a computer, score, connection or UI.
HighSecuritySetup initializeHighSecurity(const ContentSet &content, HighSecurityFamily family,
                                         std::optional<std::int32_t> cypherDifficulty,
                                         ScriptCancellation cancellation = {});
// Prepare missing criminal and captured-bank configuration. Known requirements
// and cypher setup, other computers, score, time and RNG remain unchanged.
SessionState prepareHighSecurityFacts(const ContentSet &content, const SessionState &state,
                                     ScriptCancellation cancellation = {});
HighSecurityReview reviewHighSecurity(const ContentSet &content, std::span<const SessionSecurityChallenge> challenges,
                                     std::optional<SecurityChallengeKind> returnedChild, std::int32_t security,
                                     std::span<const SecuritySystemState> systems, ScriptCancellation cancellation = {});
HighSecurityFinish finishHighSecurity(const ContentSet &content, std::span<const SessionSecurityChallenge> challenges,
                                     ScriptCancellation cancellation = {});
// A rule-owned per-requirement fact. C++ presents it without choosing thresholds.
bool highSecuritySatisfied(const ContentSet &content, SecurityChallengeKind kind, std::int32_t security,
                           ScriptCancellation cancellation = {});
} // namespace HackerElite
