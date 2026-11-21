// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
bool membershipFeeFactsKnown(const SessionState &state);
std::uint32_t membershipFeeDeadline(const ContentSet &content, std::uint32_t date, bool initial,
                                   ScriptCancellation cancellation = {});
SessionState prepareMembershipFee(const ContentSet &content, const SessionState &state,
                                  ScriptCancellation cancellation = {});
}
