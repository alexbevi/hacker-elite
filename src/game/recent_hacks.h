// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>

namespace HackerElite {
struct RecentHacks {
    std::int32_t recent = 0, currentPeriod = 0, previousPeriod = 0;
    bool operator==(const RecentHacks &) const = default;
};
} // namespace HackerElite
