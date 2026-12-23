// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "desktop_input.h"
#include "resources/detail.h"

namespace HackerElite::Test {
inline void recordScenario(Scenario::DesktopInput &input, const CatalogLoginData &shared, GameSession &game,
                           const std::filesystem::path &root, const std::string &scenario,
                           std::vector<ScriptHostFunction> bindings = {}) {
    using namespace Scenario;
    const auto &state = *game.state();
    const auto address = state.route.back();
    const auto computer = [&]() -> const SessionComputer & { return *state.findComputer(address); };
    const auto logs = [&]() -> const auto & { return computer().logs.value().entries(); };
    require(game.remotePrincipal(), "Records require a principal");
    const auto principal = *game.remotePrincipal();
    const auto original = computer().records;
    Snapshots<std::vector<std::uint8_t>> records;
    auto host = input.bindings(shared.assets->theme, root, "ledger");
    host.insert(host.end(), bindings.begin(), bindings.end());
    host.insert(host.end(), {
        {"record", {}, Integer, [&](Args) { return records.capture(encodeSessionRecord(state, *shared.content)); }},
        {"same_records", {}, Boolean, [&](Args) { return computer().records == original; }},
        {"same_grant", {}, Boolean, [&](Args) {
            return game.remotePrincipal() && *game.remotePrincipal() == principal;
        }},
        {"log_count", {}, Integer, [&](Args) -> std::int64_t { return logs().size(); }},
        {"paired", {String}, Boolean, [&](Args a) {
            if (logs().empty()) return false;
            const auto &pair = logs().back();
            return pair.visible && pair.visible == pair.original && pair.visible->type == 1 &&
                   pair.visible->suspicious == 0 && pair.visible->source == state.route.front() &&
                   pair.visible->owner == "PLAYER" && pair.visible->data[0] == text(a[0]) &&
                   !pair.visible->data[1] && !pair.visible->data[2];
        }},
        {"permitted", {String}, Boolean, [&](Args a) {
            return game.permitsRemote(remoteOperation(text(a[0])).value());
        }},
        {"message", {}, String, [&](Args) { return std::string(input.desktop->messages().text()); }},
        {"name", {Integer}, String, [&](Args a) {
            const auto *name = computer().records.entries().at(number(a[0])).field("Name");
            require(name, "Missing record name");
            return *name;
        }},
        {"account", {String}, String, [&](Args a) -> std::string {
            const auto *record = computer().records.first("Name", text(a[0]));
            return record && record->field("Account Number") ? *record->field("Account Number") : "";
        }},
    });
    const auto script = Detail::readFile(root / "host_records.lua", maxScriptSourceBytes);
    ScriptProgram suite(std::string(script.begin(), script.end()), "host records", std::move(host), {.hostCalls = 2048});
    const std::array<ScriptValue, 2> args{scenario, address};
    std::get<std::monostate>(suite.invoke("run", args));
    input.desktop->takeSoundCommands();
}
} // namespace HackerElite::Test
