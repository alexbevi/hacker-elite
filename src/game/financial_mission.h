// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/mission_claim.h"
#include "game/session_state.h"
#include <functional>

namespace HackerElite {
inline constexpr std::string_view financialMissionTarget = "hacker-elite:missions.financial-query";
enum class FinancialMissionOutcome { Unmatched, Inaccurate, Completed, Rejected, Unsupported, NotResponsible };
struct FinancialMissionValues {
    std::int32_t balance = 0, loan = 0;
    bool operator==(const FinancialMissionValues &) const = default;
};

using FinancialMissionAccountSource =
    std::function<std::optional<FinancialMissionValues>(const FinancialAccountReference &)>;

// The source is called only by account observers during evaluation.
// This query publishes no payment, account change, response or assignment removal.
FinancialMissionOutcome evaluateFinancialMission(const ContentSet &content, const SessionMission &mission,
                                                 const SessionDraft &mail, const MissionClaim &claim,
                                                 const FinancialMissionAccountSource &accountSource,
                                                 ScriptCancellation cancellation = {});
} // namespace HackerElite
