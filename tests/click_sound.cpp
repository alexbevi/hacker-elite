// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <atomic>
#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool b, const char *why) {
    if (!b)
        throw std::runtime_error(why);
}
void check(bool b) {
    if (!b)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected click contract rejection");
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
struct Tap {
    std::atomic<float> expected{0};
    std::atomic<unsigned> matches{0};
    static void SDLCALL observe(void *p, const SDL_AudioSpec *spec, float *samples, int bytes) {
        auto &t = *static_cast<Tap *>(p);
        if (spec->channels != 2)
            return;
        const auto e = t.expected.load();
        for (int i = 0; i < bytes / static_cast<int>(sizeof(float)); ++i)
            if (std::abs(samples[i] - e) < 0.0001f)
                t.matches.fetch_add(1);
    }
    void expect(AudioOutput &output, float value) {
        expected = value;
        matches = 0;
        auto start = SDL_GetTicks();
        do {
            output.update();
            if (matches >= 512)
                return;
            SDL_Delay(2);
        } while (SDL_GetTicks() - start < 4000);
        throw std::runtime_error("Click gain absent in SDL postmix");
    }
};
std::string utf8(const fs::path &p) {
    auto s = p.u8string();
    return {s.begin(), s.end()};
}
void run(const fs::path &root) {
    const Sdl sdl;
    Resources resources;
    resources.load(root, ResourceVariant::MacOS);
    Tap tap;
    {
        AudioOutput output;
        const PlaySound selection{"sounds/mouseclick.wav", 0.25f};
        ClickSound click(resources, output, selection);
        require(click.availability() == ClickAvailability::Ready, "Selected click did not preload");
        check(SDL_SetAudioPostmixCallback(output.deviceId(), Tap::observe, &tap));
        const auto file = root / "sounds/mouseclick.wav", backup = root / "sounds/click.backup";
        fs::rename(file, backup);
        auto first = click.play();
        require(first.has_value(), "Preloaded click reopened resource");
        output.start();
        tap.expect(output, 0.125f);
        output.loadEffect("other", resources.read("sounds/custom.wav"));
        const auto second = output.playEffect("other", 0.5f);
        require(second.has_value(), "Second gain voice missing");
        tap.expect(output, 0.375f);
        output.setEffectGain(0.5f);
        tap.expect(output, 0.1875f);
        require(output.effectActive(*first) && output.effectActive(*second), "Master gain stopped voices");
        output.stopEffect(*second);
        tap.expect(output, 0.0625f);
        for (float gain : {-1.f, 1.1f, std::numeric_limits<float>::quiet_NaN()})
            rejects([&] { output.playEffect("other", gain); });
        require(output.effectActive(*first), "Invalid gain changed active voice");
        fs::rename(backup, file);
        output.pause();
        output.stopEffects();
        output.setEffectGain(1);
        for (std::size_t i = 0; i < effectVoiceCount; ++i)
            require(click.play().has_value(), "Click did not use shared voice budget");
        require(!click.play() && !output.playEffect("other"), "Click created another voice pool");
        output.stopEffects();
        const auto retained = output.playEffect("other");
        require(retained.has_value(), "Missing retained effect for failed preparation");
        const auto music = resources.read("music/bluevalley.uni");
        output.playMusic(music, MusicRepeat::forever, 0);
        const auto original = resources.read("sounds/mouseclick.wav");
        for (const bool missing : {false, true}) {
            if (missing) fs::rename(file, backup);
            else std::ofstream(file, std::ios::binary) << "invalid WAV";
            ClickSound unavailable(resources, output, selection);
            require(unavailable.availability() == ClickAvailability::Unavailable && !unavailable.play(),
                    "Failed sample preparation reported ready or used an old cached sample");
            if (missing) fs::rename(backup, file);
            else {
                std::ofstream restore(file, std::ios::binary);
                restore.write(reinterpret_cast<const char *>(original.data()), static_cast<std::streamsize>(original.size()));
            }
            require(!unavailable.play() && output.effectActive(*retained) && !output.musicFinished(),
                    "Unavailable click retried or affected unrelated playback");
        }
        auto flag = std::make_shared<std::atomic_bool>(true);
        const auto activeClick = click.play();
        require(bool(activeClick), "Missing retained click for cancelled preparation");
        rejects([&] { ClickSound cancelled(resources, output, selection, flag); });
        require(output.effectActive(*activeClick) && output.effectActive(*retained) && !output.musicFinished(),
                "Cancelled preparation changed active playback");
        {
            ClickSound retry(resources, output, selection);
            require(retry.availability() == ClickAvailability::Ready && retry.play().has_value(),
                    "Fresh owner did not retry a repaired sample");
        }
        require(output.effectActive(*retained) && !output.musicFinished(),
                "Click retirement affected unrelated playback");

    }
    ButtonManager buttons;
    auto b = buttons.add("active", {0, 0, 20, 20});
    unsigned calls = 0;
    buttons.setPressFeedback([&] {
        require(buttons.state(b) == ButtonState::Pressed, "Feedback ran before pressed state");
        ++calls;
    });
    buttons.pointer(PointerAction::Down, 1, 1);
    buttons.pointer(PointerAction::Down, 1, 1);
    require(calls == 2, "Repeated press suppressed sound");
    buttons.pointer(PointerAction::Move, 1, 1);
    buttons.pointer(PointerAction::Up, 1, 1);
    buttons.activate("active");
    buttons.highlight(b);
    require(calls == 2, "Hover/release/activation requested click");
    buttons.remove(b);
    buttons.press(b);
    require(calls == 2, "Stale control requested click");
    buttons.clear();
    b = buttons.add("next", {0, 0, 20, 20});
    buttons.press(b);
    require(calls == 3, "clear discarded feedback configuration");
    std::cout
        << "C++ click preload, exact gain product, shared budget, resource failures, preparation and press routing passed\n";
}
void frontend(const fs::path &root, const fs::path &data, const fs::path &base, std::string_view overlay) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Clicks", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    std::vector<std::string> args{"test",     "--login",  "macos",      utf8(root),
                                  utf8(data), utf8(base), "--profiles", utf8(root / "active")};
    std::vector<char *> argv;
    for (auto &s : args)
        argv.push_back(s.data());
    auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
    std::vector<fs::path> packs{base, root / "quiet-help"};
    if (!overlay.empty())
        packs.push_back(root / overlay);
    if (overlay == "reload-press-feedback") shared->developmentPacks = packs;
    shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
    Tap tap;
    Frontend f(*window, *renderer, *shared, 0);
    f.audioOutput().pause();
    f.audioOutput().setMusicGain(0);
    const auto event = [&](Uint32 kind, const ButtonManager &controls, const char *id) {
        auto b = controls.get(id);
        require(bool(b), "Missing click target");
        SDL_Event e{};
        e.type = kind;
        e.button.windowID = SDL_GetWindowID(window.get());
        e.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                            &e.button.y));
        f.event(e, 100);
    };
    const auto voices = [&](unsigned expected) {
        unsigned spare = 0;
        while (f.audioOutput().playEffect("sounds/mouseclick.wav"))
            ++spare;
        if (spare != effectVoiceCount - expected)
            throw std::runtime_error("Expected " + std::to_string(expected) + " click voices, observed " +
                                     std::to_string(effectVoiceCount - spare));
        f.audioOutput().stopEffects();
    };
    if (overlay == "reload-press-feedback") {
        auto &output = f.audioOutput();
        check(SDL_SetAudioPostmixCallback(output.deviceId(), Tap::observe, &tap));
        output.setEffectGain(1);
        output.start();
        const auto bytes = Detail::readFile(root / "press_feedback.lua", 65536);
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "press_feedback.lua", {
            {"edit", {String}, Nil, [&](Args args) -> ScriptValue {
                std::ofstream script(root / overlay / "layout.lua");
                require(bool(script << std::get<std::string>(args[0])), "Could not edit cue fixture");
                return {};
            }},
            {"key", {String}, Nil, [&](Args args) -> ScriptValue {
                SDL_Event key{};
                key.type = SDL_EVENT_KEY_DOWN;
                key.key.windowID = SDL_GetWindowID(window.get());
                key.key.key = SDL_GetKeyFromName(std::get<std::string>(args[0]).c_str());
                f.event(key, 101);
                return {};
            }},
            {"dialog", {}, Boolean, [&](Args) { return f.login()->controls.messages.visible(); }},
            {"close_dialog", {}, Nil, [&](Args) -> ScriptValue {
                event(SDL_EVENT_MOUSE_BUTTON_UP, f.login()->controls.buttons, "msgbox_close");
                return {};
            }},
            {"text_active", {}, Boolean, [&](Args) { return SDL_TextInputActive(window.get()); }},
            {"expect_gain", {Integer}, Nil, [&](Args args) -> ScriptValue {
                event(SDL_EVENT_MOUSE_BUTTON_DOWN, f.login()->controls.buttons, "newgame");
                tap.expect(output, static_cast<float>(std::get<std::int64_t>(args[0])) / 1000.f);
                output.stopEffects();
                return {};
            }},
            {"expect_silent", {}, Nil, [&](Args) -> ScriptValue {
                output.pause();
                event(SDL_EVENT_MOUSE_BUTTON_DOWN, f.login()->controls.buttons, "newgame");
                voices(0);
                return {};
            }},
        });
        std::get<std::monostate>(suite.invoke("reload"));
        return;
    }
    if (!overlay.empty()) {
        const bool invalid = overlay == "invalid-press-feedback";
        require(f.failed() == invalid && f.login(), "Press cue selection affected frontend availability");
        require(!f.audioOutput().playEffect("sounds/mouseclick.wav"), "Replacement preloaded the default click");
        event(SDL_EVENT_MOUSE_BUTTON_DOWN, f.login()->controls.buttons, "newgame");
        if (overlay == "custom-press-feedback") {
            check(SDL_SetAudioPostmixCallback(f.audioOutput().deviceId(), Tap::observe, &tap));
            f.audioOutput().setEffectGain(1);
            f.audioOutput().start();
            tap.expect(f.audioOutput(), 0.4f);
        } else {
            require(!f.audioOutput().playEffect("sounds/custom.wav"), "A silent or rejected cue was preloaded");
        }
        return;
    }
    event(SDL_EVENT_MOUSE_BUTTON_DOWN, f.login()->controls.buttons, "newgame");
    event(SDL_EVENT_MOUSE_BUTTON_DOWN, f.login()->controls.buttons, "newgame");
    voices(2);
    event(SDL_EVENT_MOUSE_BUTTON_DOWN, f.login()->controls.buttons, "texthelp");
    voices(0);
    event(SDL_EVENT_MOUSE_BUTTON_DOWN, f.login()->controls.buttons, "newgame");
    event(SDL_EVENT_MOUSE_BUTTON_UP, f.login()->controls.buttons, "newgame");
    require(f.loading() != nullptr, "New User did not transition");
    voices(1);
    event(SDL_EVENT_MOUSE_BUTTON_DOWN, f.loading()->buttons, "onboarding_return");
    event(SDL_EVENT_MOUSE_BUTTON_UP, f.loading()->buttons, "onboarding_return");
    require(f.login() != nullptr, "Return did not transition");
    voices(1);
    auto old = f.login()->controls.buttons.get("newgame");
    f.requestClose(101);
    f.login()->controls.buttons.press(old);
    voices(0);
    std::cout << "Frontend click routing, passive controls, repeat, screen replacement and close cancellation passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 4)
            return 2;
        const auto path = [](const char *p) {
            std::string_view s(p);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]));
        for (const std::string_view pack : {"", "custom-press-feedback", "silent-press-feedback",
                                            "invalid-press-feedback", "reload-press-feedback"})
            frontend(path(argv[1]), path(argv[2]), path(argv[3]), pack);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
