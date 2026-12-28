// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view bankRobberyAdmissionTarget = "hacker-elite:bank.robbery-admission";
void queueBankRobberyAttempt(WorldSchedule &schedule, std::uint32_t date, const BankRobberyEventData &data);

// An optional private queue candidate. Its caller owns transfer composition and
// checked publication; this grants no live access or settlement authority.
std::optional<WorldSchedule> prepareBankRobberyAdmission(const ContentSet &content, const SessionState &state,
    const SessionActorReference &actor, const BankTransferSubmission &request, ScriptCancellation cancellation = {});
}
