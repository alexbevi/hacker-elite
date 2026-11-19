// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"
#include <utility>

namespace HackerElite {
inline constexpr std::string_view allDeletionNewsTarget = "org.hackerelite.base:world.all-deletion-news";
class AllDeletionNewsError : public ScriptError {
  public:
    AllDeletionNewsError(ScriptFailure reason,std::string phase,std::string provider)
        :ScriptError(reason,"ALL deletion news failed: "+phase+" provider="+provider),
         phase(std::move(phase)),provider(std::move(provider)) {}
    const std::string phase,provider;
};
struct AllDeletionNewsInput {
    std::uint32_t date;
    std::string address, company, category;
    std::int32_t recentHacks;
};
// Returns one owned news item without publishing or drawing RNG.
SessionNews prepareAllDeletionNews(const ContentSet &content, const AllDeletionNewsInput &input,
    ScriptCancellation cancellation = {});
} // namespace HackerElite
