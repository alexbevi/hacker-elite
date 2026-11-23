// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <optional>
#include <string>

namespace HackerElite {
struct AgentDirectoryRow {
    std::string handle;
    std::optional<std::string> name;
    bool encrypted = false;
};

inline constexpr char agentDirectoryProgram[] = "Uplink_Agent_List";
} // namespace HackerElite
