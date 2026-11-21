// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include <array>
#include <cstdint>
#include <span>
#include <string>

namespace HackerElite {
// Ordered news metadata for completion queries, without display text or dates.
struct MissionNews {
    std::int32_t type;
    std::string target;
    std::string related{};
};

enum class MissionNewsOutcome { Completed, Partial, AwaitingNews, Unsupported, WrongCrime, CompletedDestruction };
inline constexpr std::array missionNewsOutcomeNames{"completed", "partial", "awaiting-news", "unsupported", "wrong-crime",
                                                    "completed-destruction"};
inline constexpr std::string_view removeUserMissionTarget = "org.hackerelite.base:missions.remove-user";
inline constexpr std::string_view frameUserMissionTarget = "org.hackerelite.base:missions.frame-user";
enum class FrameUserCrime;

MissionNewsOutcome evaluateRemoveUserMission(const ContentSet &content, std::string_view person,
    std::span<const MissionNews> news, ScriptCancellation cancellation = {});
MissionNewsOutcome evaluateFrameUserMission(const ContentSet &content, std::string_view person, FrameUserCrime crime,
    std::string_view address, std::span<const MissionNews> news, ScriptCancellation cancellation = {});
} // namespace HackerElite
