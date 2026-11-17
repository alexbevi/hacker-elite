// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <functional>

namespace HackerElite {
inline constexpr std::string_view initializedComputersTarget = "org.hackerelite.base:world.initialized-computers";
// Borrowed synchronous resource reader. Lua chooses keys within mounted data/.
using InitializedComputerSource = std::function<std::vector<std::uint8_t>(std::string_view)>;
SessionState prepareInitializedComputers(const ContentSet &content, const SessionState &state,
                                        const InitializedComputerSource &source, bool newWorld,
                                        ScriptCancellation cancellation = {});
SessionState prepareAdministrationCypher(const ContentSet &content, const SessionState &state,
                                         ScriptCancellation cancellation = {});
SessionState preparePasswordChallenges(const ContentSet &content, const SessionState &state,
                                        const InitializedComputerSource &source, ScriptCancellation cancellation = {});
} // namespace HackerElite
