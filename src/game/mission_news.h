// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <string>

namespace HackerElite {
// Ordered news metadata for completion queries, without display text or dates.
struct MissionNews {
    std::int32_t type;
    std::string target;
};
} // namespace HackerElite
