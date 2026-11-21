// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include <cstdint>
#include <span>
#include <string>

namespace HackerElite {
// Ordered news metadata for completion queries, without display text or dates.
struct MissionNews {
    std::int32_t type;
    std::string target;
};

enum class MissionNewsOutcome { Completed, Partial, AwaitingNews, Unsupported };
inline constexpr std::string_view removeUserMissionTarget = "org.hackerelite.base:missions.remove-user";

MissionNewsOutcome evaluateRemoveUserMission(const ContentSet &content, std::string_view person,
    std::span<const MissionNews> news, ScriptCancellation cancellation = {});
} // namespace HackerElite
