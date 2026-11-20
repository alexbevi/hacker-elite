// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/mission_news.h"
#include <span>

namespace HackerElite {
inline constexpr std::string_view removeComputerMissionTarget = "org.hackerelite.base:missions.remove-computer";
enum class RemoveComputerMissionOutcome { Completed, Partial, AwaitingNews, Unsupported };

// The caller resolves the captured completion address to a canonical computer.
// News is borrowed only for this synchronous, read-only selected query.
RemoveComputerMissionOutcome evaluateRemoveComputerMission(
    const ContentSet &content, std::string_view address, std::span<const MissionNews> news,
    ScriptCancellation cancellation = {});
} // namespace HackerElite
