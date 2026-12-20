// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <set>
#include <string>
#include <string_view>

namespace HackerElite {

inline constexpr auto missionGenerationFeatures = std::to_array<std::string_view>({
    "mission-generation-v15", "mission-generation-v16", "mission-generation-v17",
    "mission-generation-v18", "mission-generation-v19", "mission-generation-v20",
    "mission-generation-v21", "mission-generation-v22", "mission-generation-v23",
    "mission-generation-v24", "mission-generation-v25",
});
inline constexpr unsigned firstMissionGenerationVersion = 15;

inline unsigned missionGenerationVersion(const std::set<std::string> &requirements) {
    for (auto index = missionGenerationFeatures.size(); index > 0; --index)
        if (requirements.contains(std::string(missionGenerationFeatures[index - 1])))
            return firstMissionGenerationVersion + static_cast<unsigned>(index - 1);
    return 0;
}

} // namespace HackerElite
