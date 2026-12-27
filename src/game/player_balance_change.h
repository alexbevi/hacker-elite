// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view playerBalanceChangeTarget = "hacker-elite:player.balance-change";
// Apply to an unpublished candidate that the caller discards on failure.
void applyPlayerBalanceChange(const ContentSet &content, SessionState &candidate,
    std::int32_t amount, const SessionText &description, ScriptCancellation cancellation = {});
// Apply a caller-selected change to the current account, then selected overdraft
// consequences. The returned world owns the receipt, fine/ID and RNG together;
// the caller must preflight and publish it under its authority/world guard.
SessionState preparePlayerBalanceChange(const ContentSet &content, const SessionState &state,
    std::int32_t amount, const SessionText &description, ScriptCancellation cancellation = {});
}
