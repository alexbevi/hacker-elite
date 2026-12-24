// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "desktop_input.h"
#include "resources/detail.h"

namespace HackerElite::Test {
class InspectionScenario {
public:
    InspectionScenario(SDL_Renderer &renderer, SDL_Window &window, const std::filesystem::path &root,
                       std::string filename)
        : _renderer(renderer), _window(window), _root(root), _filename(std::move(filename)) {
        const auto script = Detail::readFile(root / _filename, maxScriptSourceBytes);
        _source.assign(script.begin(), script.end());
    }

    std::uint32_t operator()(const std::string &name, Desktop &desktop, const CatalogLoginData &shared,
                             std::uint32_t now, std::vector<ScriptHostFunction> extra = {}) const {
        using enum ScriptKind;
        using Scenario::Args;
        Scenario::DesktopInput input{&_renderer, &_window, &desktop, now, {}};
        auto host = input.bindings(shared.assets->theme, _root, {});
        host.push_back({"current", {}, String, [&](Args) {
            const auto control = desktop.buttons().getCurrentButton();
            return control ? control->id() : std::string{};
        }});
        host.push_back({"move", {String}, Nil, [&](Args a) -> ScriptValue {
            const auto area = input.button(Scenario::text(a[0]))->bounds;
            input.point(area.x + 1.f, area.y + 1.f, false);
            return {};
        }});
        host.push_back({"release_at", {Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
            input.point(Scenario::number(a[0]), Scenario::number(a[1]), true);
            return {};
        }});
        host.push_back({"show_modal", {}, Nil, [&](Args) -> ScriptValue {
            const auto &catalogs = shared.content->catalogs();
            Scenario::require(desktop.messages().show(catalogs.lookup("en", "hacker-elite:ui.action.failed.title"),
                                                      catalogs.lookup("en", "hacker-elite:ui.action.failed.body"), now),
                              "Cannot prepare modal interruption");
            return {};
        }});
        host.push_back({"silent", {}, Boolean, [&](Args) { return desktop.takeSoundCommands().empty(); }});
        host.push_back({"pressed", {String}, Boolean, [&](Args args) {
            return desktop.buttons().state(input.button(Scenario::text(args[0]))) == ButtonState::Pressed;
        }});
        host.push_back({"expect_close", {Integer}, Nil, [&](Args args) -> ScriptValue {
            const auto cues = desktop.takeSoundCommands();
            const auto *cue = cues.size() == 1 ? std::get_if<PlaySound>(&cues[0]) : nullptr;
            Scenario::require(cue && cue->resource == "sounds/close.wav" && cue->gain == Scenario::number(args[0]) / 100.f,
                              "Expected a single close cue at the selected gain");
            return {};
        }});
        host.insert(host.end(), extra.begin(), extra.end());
        ScriptProgram suite(_source, _filename, std::move(host));
        std::get<std::monostate>(suite.invoke(name));
        return now;
    }

private:
    SDL_Renderer &_renderer;
    SDL_Window &_window;
    const std::filesystem::path &_root;
    std::string _filename, _source;
};
} // namespace HackerElite::Test
