// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "desktop_input.h"
#include "resources/detail.h"

namespace HackerElite::Test {
template<class Tour>
void highSecurityChildScenario(Tour &tour, const std::filesystem::path &root, std::string user, std::string code) {
    using namespace Scenario;
    auto &fixture = tour.f;
    auto &game = fixture.session;
    DesktopInput input{&tour.renderer, SDL_GetRenderWindow(&tour.renderer), &tour.desktop, fixture.now, {}};
    auto hosts = input.bindings(fixture.shared->assets->theme, root, "child-routes");
    const auto world = fixture.record();
    const auto level = [&](SecurityChallengeKind kind) {
        return fixture.level(kind);
    };
    hosts.insert(hosts.end(), {
        {"challenge_row", {Boolean}, String, [&](Args args) {
            const auto kind = std::get<bool>(args.front()) ? SecurityChallengeKind::Password : SecurityChallengeKind::Voice;
            const auto *rows = game.highSecurityRequirements(*game.state());
            require(rows, "Missing challenge fixture");
            const auto found = std::ranges::find(*rows, kind, &SessionSecurityChallenge::kind);
            require(found != rows->end(), "Missing child row");
            return "highsecurity_systemtitle " + std::to_string(found - rows->begin());
        }},
        {"unchanged", {}, Boolean, [&](Args) { return fixture.record() == world; }},
        {"authorized", {}, Boolean, [&](Args) { return game.remotePrincipal() != nullptr; }},
        {"password_level", {}, Integer, [&](Args) { return std::int64_t(level(SecurityChallengeKind::Password)); }},
        {"voice_level", {}, Integer, [&](Args) { return std::int64_t(level(SecurityChallengeKind::Voice)); }},
        {"resume_clock", {}, Nil, [&](Args) -> ScriptValue { game.state()->speed = 1; return {}; }},
    });
    const auto bytes = Detail::readFile(root / "high_security_child_routes.lua", maxScriptSourceBytes);
    ScriptProgram script(std::string(bytes.begin(), bytes.end()), "high_security_child_routes.lua", std::move(hosts));
    const std::array<ScriptValue, 2> args{std::move(user), std::move(code)};
    script.invoke("run", args);
}
} // namespace HackerElite::Test
