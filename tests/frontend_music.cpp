// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include <SDL3/SDL_main.h>
#include <atomic>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
void SDLCALL observe(void *user, const SDL_AudioSpec *, float *samples, int size) {
    for (int i = 0; i < size / static_cast<int>(sizeof(float)); ++i)
        if (samples[i] != 0)
            static_cast<std::atomic_bool *>(user)->store(true);
}
void run(const fs::path &root, const fs::path &data, const fs::path &base) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Frontend music", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto shared = [&](std::string_view variant = {}) {
        std::vector<std::string> args{"test",     "--login",  "macos",      utf8(root),
                                      utf8(data), utf8(base), "--profiles", utf8(root / "active")};
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto result = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        std::vector<fs::path> packs{base, root / "quiet-help"};
        if (!variant.empty())
            packs.push_back(root / variant);
        result->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &result->data));
        return result;
    };
    const auto click = [&](Frontend &f, const ButtonManager &buttons, const char *id, std::uint32_t now) {
        const auto b = buttons.get(id);
        require(bool(b), "Missing transition control");
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.windowID = SDL_GetWindowID(window.get());
        e.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                            &e.button.y));
        f.event(e, now);
    };
    auto common = shared();
    std::atomic_bool heard = false;
    {
        Frontend f(*window, *renderer, *common, 0);
        require(f.menuMusic().selection() && f.menuMusic().selection()->resource == "music/bluevalley.uni" &&
                    !f.audioOutput().musicFinished(),
                "First draw would precede music setup");
        require(!f.animating() && f.waitTimeout(0) == 16, "Idle music would sleep indefinitely");
        check(SDL_SetAudioPostmixCallback(f.audioOutput().deviceId(), observe, &heard));
        const auto start = SDL_GetTicks();
        do {
            f.update(static_cast<std::uint32_t>(SDL_GetTicks() - start));
            f.draw(0);
            check(SDL_RenderPresent(renderer.get()));
            SDL_Delay(*f.waitTimeout(0));
        } while (SDL_GetTicks() - start < 2400);
        heard = false;
        const auto repeat = SDL_GetTicks();
        do {
            f.update(static_cast<std::uint32_t>(SDL_GetTicks() - start));
            SDL_Delay(16);
        } while (SDL_GetTicks() - repeat < 400);
        require(heard && f.menuMusic().selection()->resource == "music/bluevalley.uni",
                "Frontend idle pump did not retain repeating audio");
        click(f, f.login()->controls.buttons, "newgame", 3000);
        f.update(3001);
        require(f.loading() && f.menuMusic().selection()->resource == "music/bluevalley.uni",
                "New User replaced music owner/selection");
        click(f, f.loading()->buttons, "onboarding_return", 3002);
        f.update(3003);
        require(f.login() && !f.audioOutput().musicFinished(), "Return to login lost music");
        f.requestClose(3004);
        require(f.closeRequested() && !f.menuMusic().active() && f.audioOutput().musicFinished(),
                "Accepted close kept music active");
        f.update(3005);
        require(f.audioOutput().musicFinished(), "Closed frontend serviced music");
    }
    require(!(SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO), "Frontend leaked audio subsystem");
    common.reset();
    for (const auto *variant : {"custom", "silent"}) {
        auto custom = shared(variant);
        Frontend f(*window, *renderer, *custom, 0);
        require(f.menuMusic().provider() == "org.example.music:music", "Frontend bypassed selected provider");
        if (std::string_view(variant) == "silent")
            require(!f.menuMusic().selection(), "Silent provider fell back");
        else
            require(f.menuMusic().selection()->resource == "music/custom.uni", "Custom resource did not execute");
    }
    for (const auto *variant : {"module", "missing"}) {
        auto custom = shared(variant);
        bool rejected = false;
        try {
            Frontend f(*window, *renderer, *custom, 0);
        } catch (const std::exception &) {
            rejected = true;
        }
        require(rejected && !(SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO), "Failed startup leaked audio/fell back");
    }
    auto bad = shared("later");
    {
        Frontend f(*window, *renderer, *bad, 0);
        bool rejected = false;
        try {
            f.update(16);
        } catch (const std::exception &) {
            rejected = true;
        }
        require(rejected && !f.menuMusic().active() && f.audioOutput().musicFinished(),
                "Runtime provider failure retained/fell back to audio");
    }
    std::cout << "Frontend first-draw setup, idle refill/repeat, screen lifetime, selected replacement, failure and "
                 "close passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 4)
            return 2;
        const auto path = [](const char *value) {
            const std::string_view s(value);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
