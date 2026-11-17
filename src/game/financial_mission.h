// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/mission_claim.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view financialMissionTarget = "org.hackerelite.base:missions.financial-query";
enum class FinancialMissionOutcome { Unmatched, Inaccurate, Completed, Rejected, Unsupported, NotResponsible };
struct FinancialMissionValues {
    std::int32_t balance = 0, loan = 0;
    bool operator==(const FinancialMissionValues &) const = default;
};

// Values are captured at delivery, independently of transient customer access.
// This query publishes no payment, account change, response or assignment removal.
FinancialMissionOutcome evaluateFinancialMission(const ContentSet &content, const SessionMission &mission,
                                                 const SessionDraft &mail, const MissionClaim &claim,
                                                 const std::optional<FinancialMissionValues> &account,
                                                 ScriptCancellation cancellation = {});
} // namespace HackerElite
