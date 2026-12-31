// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <string_view>

namespace HackerElite::TaskInputPreparation {
inline constexpr std::string_view decypherPanels = "decypher-panels";
inline constexpr std::string_view voiceAnalysers = "voice-analysers";
inline constexpr std::string_view fileTools = "file-tools";
inline constexpr std::array phases{decypherPanels, voiceAnalysers, fileTools};
}
