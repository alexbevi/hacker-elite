// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/session_random.h"
#include <optional>
#include <vector>
#include <string>

namespace HackerElite {
struct AgentDirectoryRow {
    std::string handle;
    std::optional<std::string> name;
    bool encrypted = false;
};

struct SessionState;
class ContentSet;
struct AgentRankingRow {
    std::string handle;
    std::optional<std::int32_t> status;
    std::int32_t rank;
    bool player;
};
struct AgentRankings {
    std::vector<AgentRankingRow> leaders;
    std::optional<AgentRankingRow> outsidePlayer;
    SessionRandomState random;
};
AgentRankings prepareAgentRankings(const ContentSet &content, const SessionState &state);

inline constexpr char agentDirectoryProgram[] = "Uplink_Agent_List";
} // namespace HackerElite
