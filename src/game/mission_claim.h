// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <string>

namespace HackerElite {
// Capture alongside the composed body. Reformatting this text during delivery
// would invalidate a reply written before a locale or catalog change.
struct MissionClaim {
    std::uint32_t mission = 0;
    std::string description;
    bool operator==(const MissionClaim &) const = default;
};
} // namespace HackerElite
