// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <nlohmann/json.hpp>

namespace HackerElite::Test {
inline void stripContactFacts(nlohmann::json &body) {
    auto &state = body["state"];
    state.erase("player_convictions");
    for (auto &mission : state["missions"]) mission.erase("contact_terms");
    if (state.contains("mission_board") && state["mission_board"].is_object())
        for (auto &offer : state["mission_board"]["offers"]) offer["mission"].erase("contact_terms");
}
} // namespace HackerElite::Test
