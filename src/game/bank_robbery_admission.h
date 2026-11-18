// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view bankRobberyAdmissionTarget = "org.hackerelite.base:bank.robbery-admission";
struct BankRobberyAdmission {
    SessionState state;
    bool scheduled = false;
};
// A private pre-settlement candidate. Its caller owns transfer composition and
// checked publication; this grants no live access or settlement authority.
BankRobberyAdmission prepareBankRobberyAdmission(const ContentSet &content, const SessionState &state,
    const SessionActorReference &actor, const BankRobberyRequest &request, ScriptCancellation cancellation = {});
}
