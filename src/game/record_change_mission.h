// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/mission_claim.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view recordChangeMissionTarget = "org.hackerelite.base:missions.record-change";
enum class RecordChangeOutcome { Unmatched, Unchanged, Completed, Rejected, Unsupported };

// A fresh, read-only query over the captured computer bank. No result publishes
// payment, messages, record edits or assignment removal. The bank is borrowed
// only for this synchronous query.
RecordChangeOutcome evaluateRecordChange(const ContentSet &content, const SessionMission &mission,
                                        const SessionDraft &mail, const MissionClaim &claim,
                                        const std::optional<RecordBank> &bank, ScriptCancellation cancellation = {});
} // namespace HackerElite
