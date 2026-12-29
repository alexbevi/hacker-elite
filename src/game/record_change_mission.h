// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/mission_claim.h"
#include "game/session_state.h"
#include <functional>

namespace HackerElite {
inline constexpr std::string_view recordChangeMissionTarget = "hacker-elite:missions.record-change";
enum class RecordChangeOutcome { Unmatched, Unchanged, Completed, Rejected, Unsupported };

// The source may lend a bank for the duration of the synchronous evaluation.
using RecordChangeBankSource = std::function<const RecordBank *(std::string_view)>;

RecordChangeOutcome evaluateRecordChange(const ContentSet &content, const SessionMission &mission,
                                        const SessionDraft &mail, const MissionClaim &claim,
                                        const RecordChangeBankSource &bankSource, ScriptCancellation cancellation = {});
} // namespace HackerElite
