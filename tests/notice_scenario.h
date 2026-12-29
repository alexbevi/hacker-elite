// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "desktop_input.h"
#include "resources/detail.h"

namespace HackerElite::Test {
inline void noticeScenario(SDL_Renderer &renderer, Desktop &desktop, const CatalogLoginData &shared,
                           const GameSession &session, const std::filesystem::path &root, std::uint32_t now,
                           const std::string &scenario) {
    using namespace Scenario;
    DesktopInput input{&renderer, SDL_GetRenderWindow(&renderer), &desktop, now, {}};
    auto host = input.bindings(shared.assets->theme, root, "notice");
    Snapshots<std::vector<std::uint8_t>> records;
    host.push_back({"record", {}, Integer, [&](Args) {
        return records.capture(encodeSessionRecord(*session.state(), *shared.content));
    }});
    host.push_back({"connected", {}, Boolean, [&](Args) { return session.state()->connected; }});
    host.push_back({"running", {}, Boolean, [&](Args) { return session.state()->speed != 0; }});
    host.push_back({"animating", {}, Boolean, [&](Args) { return desktop.animating(); }});
    host.push_back({"silent", {}, Boolean, [&](Args) { return desktop.takeSoundCommands().empty(); }});
    host.push_back({"add_control", {String}, Nil, [&](Args a) -> ScriptValue {
        desktop.buttons().add(text(a[0]), {1, 700, 5, 5});
        return {};
    }});
    const auto bytes = Detail::readFile(root / "disconnected.lua", maxScriptSourceBytes);
    ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "disconnect notice", std::move(host));
    const std::array<ScriptValue, 1> args{scenario};
    std::get<std::monostate>(suite.invoke("run", args));
}
}
