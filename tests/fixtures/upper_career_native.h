// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstdint>
#include <string_view>

namespace HackerElite::Test {

// Uplink rating table, Linux uplink.bin.x86 at 0x0818fac0.
struct UpperCareerRank {
    std::string_view checkpoint;
    std::string_view label;
    std::uint32_t rating;
    std::int32_t minimumScore;
};

inline constexpr std::array upperCareerRanks{
    UpperCareerRank{"mage", "Mage", 12, 400},
    UpperCareerRank{"expert", "Expert", 13, 600},
    UpperCareerRank{"veteran", "Veteren", 14, 1000},
    UpperCareerRank{"techno-mage", "Techno-mage", 15, 1500},
    UpperCareerRank{"terminal", "TERMINAL", 16, 2500},
};

} // namespace HackerElite::Test
