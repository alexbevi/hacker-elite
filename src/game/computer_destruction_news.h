// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"
#include <utility>

namespace HackerElite {
inline constexpr std::string_view computerDestructionNewsTarget = "org.hackerelite.base:world.computer-destruction-news";
class ComputerDestructionNewsError : public ScriptError {
  public:
    ComputerDestructionNewsError(ScriptFailure reason, std::string phase, std::string provider)
        : ScriptError(reason, "Computer destruction news failed: " + phase + " provider=" + provider),
          phase(std::move(phase)), provider(std::move(provider)) {}
    const std::string phase, provider;
};
struct ComputerDestructionNewsInput {
    std::uint32_t date;
    SessionRandomState randomSeed;
    std::string address, company, computer;
    bool filesDeleted;
};
struct ComputerDestructionNewsResult {
    SessionNews news;
    SessionRandomState randomSeed;
};
// The selected rule draws from a private RNG and returns owned text recipes.
ComputerDestructionNewsResult prepareComputerDestructionNews(const ContentSet &content,
    const ComputerDestructionNewsInput &input, ScriptCancellation cancellation = {});
} // namespace HackerElite
