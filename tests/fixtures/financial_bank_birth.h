// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/world_point.h"
#include <array>
#include <cstdint>
#include <string_view>

namespace HackerElite::Test {

struct FinancialBankBirth {
    unsigned missionType, rank;
    std::uint32_t seed;
    WorldPoint location;
    std::string_view address, password;
    int previousNumber;
    std::uint32_t registeredCursor, cutoffCursor;
};

inline constexpr std::array financialBankBirths{
    FinancialBankBirth{3, 1, 2, {529, 263}, "460.13.257.601", "gasma", 689551, 646284097, 708578652},
    FinancialBankBirth{7, 10, 6, {302, 208}, "185.196.352.658", "yhmmas", 614790, 199370389, 1386316103},
};

} // namespace HackerElite::Test
