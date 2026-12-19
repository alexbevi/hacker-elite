// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view fineExpiryTarget = "org.hackerelite.base:missions.fine-expiry";
// Null result explicitly disables the missing phase.
std::optional<std::uint32_t> fineExpiryInitialDeadline(const ContentSet &content, std::uint32_t now,
    bool newWorld, ScriptCancellation cancellation = {});
// Private due-list transaction. The caller owns dispatch and checked publication.
SessionState prepareFineExpiry(const ContentSet &content, const SessionState &state,
    ScriptCancellation cancellation = {});
// The caller discards both private candidates on failure and validates the complete world after reattaching the schedule.
void stageFineExpiry(const ContentSet &content, SessionState &world, WorldSchedule &schedule,
    ScriptCancellation cancellation = {});
std::uint32_t fineExpiryDeadline(const ContentSet &content, std::uint32_t previous, bool initial,
    ScriptCancellation cancellation = {});
}
