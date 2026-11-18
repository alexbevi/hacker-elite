// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/fine_generation.h"

namespace HackerElite {
inline constexpr std::string_view fineAssignmentTarget = "org.hackerelite.base:missions.fine-assignment";
// Prepare a Player assignment, identity/RNG and selected optional upfront payment.
// The caller owns checked publication; this does not start a daily due phase.
SessionState prepareFineAssignment(const ContentSet &content, const SessionState &state,
    const FineGenerationRequest &request, ScriptCancellation cancellation = {});
}
