// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <string_view>

namespace HackerElite {
inline constexpr std::string_view campaignAwardLabelPrefix = "org.hackerelite.base:obituary.award.";
inline constexpr std::array<std::string_view, 16> campaignAwardLabels{
    "backfire", "tracer", "take_me_to_your_leader", "arc_infiltration", "counter_attack", "maiden_flight",
    "darwin", "save_it_for_the_jury", "shiny_hammer", "grand_tour", "mole", "wargames", "reserved12",
    "reserved13", "reserved14", "reserved15"};
} // namespace HackerElite
