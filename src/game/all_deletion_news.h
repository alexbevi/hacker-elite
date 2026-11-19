// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view allDeletionNewsTarget = "org.hackerelite.base:world.all-deletion-news";
struct AllDeletionNewsInput {
    std::uint32_t date;
    std::string address, company, category;
    std::int32_t recentHacks;
};
// Returns one owned news item without publishing or drawing RNG.
SessionNews prepareAllDeletionNews(const ContentSet &content, const AllDeletionNewsInput &input,
    ScriptCancellation cancellation = {});
} // namespace HackerElite
