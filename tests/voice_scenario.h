// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "desktop_input.h"
#include "resources/detail.h"

namespace HackerElite::Test {
template<class Tour>
void voiceScenario(Tour &tour, const std::filesystem::path &root, std::string site,
                   std::function<void(unsigned)> hop = {}) {
    using namespace Scenario;
    auto &fixture = tour.f;
    auto &game = fixture.session;
    DesktopInput input{&tour.renderer, SDL_GetRenderWindow(&tour.renderer), &tour.desktop, fixture.now, {}};
    auto host = input.bindings(fixture.shared->assets->theme, root, site == "bank" && fixture.custom ? "waveform" : "");
    Snapshots<std::vector<std::uint8_t>> records;
    TaskHandle task{};
    const auto analyser = [&]() -> const VoiceAnalyserState & {
        const auto *state = game.voiceAnalyser(task);
        require(state, "Missing analyser task");
        return *state;
    };
    host.insert(host.end(), {
        {"click", {String}, Nil, [&](Args a) -> ScriptValue {
            tour.click(text(a[0]));
            return {};
        }},
        {"frames", {Integer}, Nil, [&](Args a) -> ScriptValue {
            const auto count = number(a[0]);
            require(count > 0 && count <= 100, "Invalid frame count");
            tour.frames(count);
            return {};
        }},
        {"speed", {Integer}, Nil, [&](Args a) -> ScriptValue {
            game.state()->speed = number(a[0]);
            return {};
        }},
        {"launch", {String, Integer}, Integer, [&](Args a) -> std::int64_t {
            task = tour.launch(text(a[0]), number(a[1]));
            return task.instance;
        }},
        {"memory_slot", {String}, Integer, [&](Args a) -> std::int64_t {
            const auto &bank = game.state()->gateway.files;
            for (std::size_t i = 0; i < bank.entries().size(); ++i)
                if (bank.entries()[i] && bank.entries()[i]->data.title == text(a[0])) return bank.memoryIndex(i);
            return -1;
        }},
        {"ready", {}, Boolean, [&](Args) { return analyser().phase == VoiceAnalyserPhase::Ready; }},
        {"playing", {}, Boolean, [&](Args) { return analyser().phase == VoiceAnalyserPhase::Playing; }},
        {"played", {}, Boolean, [&](Args) { return analyser().caption == VoiceAnalyserCaption::Played; }},
        {"deadline", {}, Number, [&](Args) { return analyser().deadline; }},
        {"wait_frame", {}, Nil, [&](Args) -> ScriptValue {
            SDL_Delay(10);
            tour.frame();
            return {};
        }},
        {"hop", {Integer}, Nil, [&](Args a) -> ScriptValue {
            hop(number(a[0]));
            return {};
        }},
        {"record", {}, Integer, [&](Args) { return records.capture(fixture.record()); }},
        {"authorized", {}, Boolean, [&](Args) { return bool(game.remotePrincipal()); }},
        {"challenge", {}, Nil, [&](Args) -> ScriptValue {
            tour.row(SecurityChallengeKind::Voice);
            return {};
        }},
        {"level", {}, Integer, [&](Args) -> std::int64_t { return fixture.level(SecurityChallengeKind::Voice); }},
    });
    const auto bytes = Detail::readFile(root / "voice.lua", maxScriptSourceBytes);
    ScriptProgram script(std::string(bytes.begin(), bytes.end()), "voice", std::move(host), {.hostCalls = 4096});
    const std::array<ScriptValue, 3> args{site, fixture.custom, bool(hop)};
    std::get<std::monostate>(script.invoke("run", args));
}
} // namespace HackerElite::Test
