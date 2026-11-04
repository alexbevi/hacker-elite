// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include <SDL3/SDL_main.h>
#include <atomic>
#include <cmath>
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
void run(const fs::path &root, const fs::path &data, const fs::path &base) {
    const Sdl sdl;
    IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    Resources resources;
    resources.load(root, ResourceVariant::MacOS);
    Tap tap;
    {
        AudioOutput output;
        ClickSound click(content, resources, output);
        require(click.availability() == ClickAvailability::Ready &&
                    click.selection()->resource == "sounds/mouseclick.wav" && click.selection()->gain == 0.25f,
                "Native click selection changed");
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
        for (const auto *name : {"custom", "silent", "missing", "corrupt"}) {
            const auto custom = ContentSet::load({base, root / name}, &icu);
            ClickSound selected(custom, resources, output);
            require(selected.provider() == "org.example.click:click", "Custom click bypassed selection");
            if (std::string_view(name) == "custom")
                require(selected.selection()->gain == 0.5f && selected.play().has_value(),
                        "Custom click configuration not applied");
            else if (std::string_view(name) == "silent")
                require(selected.availability() == ClickAvailability::Silent && !selected.play(),
                        "Silent click fell back");
            else
                require(selected.availability() == ClickAvailability::Unavailable && !selected.play(),
                        "Unavailable click fell back/reported ready");
            if (std::string_view(name) == "missing") {
                fs::copy_file(root / "sounds/custom.wav", root / "sounds/missing.wav");
                require(!selected.play(), "Unavailable configuration retried resource lookup");
                fs::remove(root / "sounds/missing.wav");
            }
            output.stopEffects();
        }
        const auto retained = output.playEffect("sounds/custom.wav");
        require(retained.has_value(), "Missing retained voice for failed configuration");
        for (const auto *name : {"double", "error", "traversal", "absolute", "nan", "large", "integer", "budget",
                                 "result", "host", "module", "feature", "schema", "signature"}) {
            rejects([&] {
                const auto custom = ContentSet::load({base, root / name}, &icu);
                ClickSound invalid(custom, resources, output);
            });
            require(output.effectActive(*retained), "Failed configuration replaced an active sample");
        }
        auto flag = std::make_shared<std::atomic_bool>(true);
        rejects([&] { ClickSound cancelled(content, resources, output, flag); });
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
        << "Click config, canonical input, owned sample, exact gain product, shared budget and press routing passed\n";
}
void frontend(const fs::path &root, const fs::path &data, const fs::path &base) {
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
    auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
    shared->content = std::make_unique<const ContentSet>(ContentSet::load({base, root / "quiet-help"}, &shared->data));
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
        run(path(argv[1]), path(argv[2]), path(argv[3]));
        frontend(path(argv[1]), path(argv[2]), path(argv[3]));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
