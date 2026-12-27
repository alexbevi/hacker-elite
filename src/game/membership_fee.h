// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view membershipFeeTarget = "hacker-elite:world.membership-fee";
bool membershipFeeFactsKnown(const SessionState &state);
std::uint32_t membershipFeeDeadline(const ContentSet &content, std::uint32_t date, bool initial,
                                   ScriptCancellation cancellation = {});
// The world update owns the candidate and discards it on failure.
void collectMembershipFee(const ContentSet &content, SessionState &candidate,
                          ScriptCancellation cancellation = {});
}
