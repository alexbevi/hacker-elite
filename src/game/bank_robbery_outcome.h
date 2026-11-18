// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/bank_robbery.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view bankRobberyOutcomeTarget = "org.hackerelite.base:bank.robbery-outcome";
struct BankRobberyResolution {
    SessionState state;
    BankRobberyOutcome outcome;
};
// Private event effects. Queue consumption, checked publication and terminal
// presentation belong to the caller; unsupported results preserve all state.
BankRobberyResolution prepareBankRobberyOutcome(const ContentSet &content, const SessionState &state,
    const BankRobberyEventData &event, ScriptCancellation cancellation = {});
}
