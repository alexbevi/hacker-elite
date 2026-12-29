// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "desktop_input.h"

namespace HackerElite::Test::Scenario {
inline void bindLan(std::vector<ScriptHostFunction> &host, GameSession &game) {
    host.insert(host.end(), {
        {"permits", {String}, Boolean, [&](Args a) {
            return game.permitsRemote(remoteOperation(text(a[0])).value());
        }},
        {"pursuit", {}, String, [&](Args) {
            switch (game.lanPursuit().phase) {
            case LanPursuitPhase::Dormant: return "dormant";
            case LanPursuitPhase::Alert: return "alert";
            case LanPursuitPhase::Following: return "following";
            case LanPursuitPhase::Caught: return "caught";
            }
            throw std::logic_error("Invalid pursuit phase");
        }},
        {"lan_path", {}, String, [&](Args) {
            std::string result;
            for (auto id : game.lanPath()) {
                if (!result.empty()) result += ",";
                result += std::to_string(id);
            }
            return result;
        }},
        {"lan_node", {}, Integer, [&](Args) -> std::int64_t {
            const auto *node = game.currentLanNode();
            return node ? std::int64_t(node->id) : -1;
        }},
    });
}
} // namespace HackerElite::Test::Scenario
