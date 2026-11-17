// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <string_view>

namespace HackerElite::RatingLabels {
inline constexpr std::array<std::string_view, 17> uplinkLabels{
    "rating.uplink.unregistered", "rating.uplink.registered",   "rating.uplink.beginner",
    "rating.uplink.novice",       "rating.uplink.confident",    "rating.uplink.intermediate",
    "rating.uplink.skilled",      "rating.uplink.experienced",  "rating.uplink.knowledgeable",
    "rating.uplink.uber_skilled", "rating.uplink.professional", "rating.uplink.elite",
    "rating.uplink.mage",         "rating.uplink.expert",       "rating.uplink.veteran",
    "rating.uplink.techno_mage",  "rating.uplink.terminal"};
inline constexpr std::array<std::string_view, 11> neuromancerLabels{
    "rating.neuromancer.morally_bankrupt", "rating.neuromancer.sociopathic",   "rating.neuromancer.indiscriminate",
    "rating.neuromancer.notorious",        "rating.neuromancer.untrustworthy", "rating.neuromancer.neutral",
    "rating.neuromancer.aggressive",       "rating.neuromancer.single_minded", "rating.neuromancer.activist",
    "rating.neuromancer.anarchic",         "rating.neuromancer.revolutionary"};
} // namespace HackerElite::RatingLabels
