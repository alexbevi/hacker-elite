// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "desktop_input.h"
#include "resources/detail.h"

namespace HackerElite::Test {
inline void linksScenario(Scenario::DesktopInput &input, const CatalogLoginData &shared, GameSession &game,
                          const std::filesystem::path &root, const std::string &scenario, const std::string &address) {
    using namespace Scenario;
    const auto &state = *game.state();
    const auto route = state.route;
    std::optional<RemotePrincipal> principal;
    if (game.remotePrincipal()) principal = *game.remotePrincipal();
    Snapshots<std::vector<std::uint8_t>> records;
    Snapshots<std::vector<std::string>> links;
    Snapshots<SessionRandomState> seeds;
    auto host = input.bindings(shared.assets->theme, root, "atlas");
    host.insert(host.end(), {
        {"record", {}, Integer, [&](Args) { return records.capture(encodeSessionRecord(state, *shared.content)); }},
        {"links", {}, Integer, [&](Args) { return links.capture(state.links); }},
        {"seed", {}, Integer, [&](Args) { return seeds.capture(state.randomSeed); }},
        {"target_display", {}, Integer, [&](Args) -> std::int64_t { return state.findHost(address)->display; }},
        {"stored", {}, Boolean, [&](Args) {
            return !state.links.empty() && state.links.front() == address && state.findHost(address)->display == 1;
        }},
        {"same_session", {}, Boolean, [&](Args) {
            auto *grant = game.remotePrincipal();
            return state.connected && state.route == route && (principal ? grant && *grant == *principal : !grant);
        }},
        {"direct", {}, Boolean, [&](Args) {
            return state.connected && !game.remotePrincipal() && state.route == std::vector<std::string>{"127.0.0.1", address};
        }},
    });
    const auto bytes = Detail::readFile(root / "remote_links.lua", maxScriptSourceBytes);
    ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "remote links", std::move(host), {.hostCalls = 4096});
    const std::array<ScriptValue, 3> args{scenario, route.back(), address};
    std::get<std::monostate>(suite.invoke("run", args));
}
} // namespace HackerElite::Test
