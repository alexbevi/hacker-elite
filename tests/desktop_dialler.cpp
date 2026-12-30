// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/desktop_dialler.h"
#include "app/catalog_login_options.h"
#include <SDL3/SDL_main.h>
#include <iostream>

using namespace HackerElite;
namespace fs = std::filesystem;
namespace {
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F run) {
    try {
        run();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected desktop dialler rejection");
}
std::string utf8(const fs::path &path) {
    auto s = path.u8string();
    return {s.begin(), s.end()};
}
void run(const fs::path &root, const fs::path &data, const fs::path &base) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Desktop dialler", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    std::vector<std::string> args{"test", "--login", "macos", utf8(root), utf8(data), utf8(base)};
    std::vector<char *> argv;
    for (auto &arg : args)
        argv.push_back(arg.data());
    auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
    const auto content = [&](std::string_view variant) {
        return ContentSet::load({base, root / ("dialler-" + std::string(variant))}, &shared->data);
    };
    const auto make = [&](ButtonManager &buttons, std::string number = "127.0.0.1",
                          ScriptCancellation token = {}) {
        return std::make_unique<DesktopDialler>(*renderer, shared->assets->fonts.get(FontRole::Small),
                                                shared->assets->theme, buttons, *shared->resources, *shared->content,
                                                "hacker-elite:desktop-dialler", std::move(number),
                                                std::move(token));
    };
    const auto sound = [&](DesktopDialler &dialler, std::string_view resource, float gain = .25f) {
        const auto commands = dialler.takeSoundCommands();
        require(commands.size() == 1 && std::holds_alternative<PlaySound>(commands[0]), "Missing digit sound");
        const auto &play = std::get<PlaySound>(commands[0]);
        require(play.resource == resource && play.gain == gain && dialler.takeSoundCommands().empty(),
                "Wrong/repeated digit sound");
    };
    const auto draw = [&](DesktopDialler &dialler) {
        check(SDL_FlushRenderer(renderer.get()));
        check(SDL_SetRenderDrawColor(renderer.get(), 2, 3, 4, 255));
        check(SDL_RenderClear(renderer.get()));
        dialler.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
            SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
        check(bool(pixels));
        check(SDL_RenderPresent(renderer.get()));
        return pixels;
    };
    ButtonManager buttons;
    auto sibling = buttons.add("sibling", {700, 700, 10, 10});
    sibling->caption = "Preserve";
    buttons.highlight(sibling);
    {
        auto dialler = make(buttons);
        const auto caches = dialler->takeSoundCommands();
        require(caches.size() == 9, "Default digit preload set changed");
        for (unsigned i = 0; i < 9; ++i)
            require(std::holds_alternative<CacheSound>(caches[i]) &&
                        std::get<CacheSound>(caches[i]).resource == "sounds/" + std::to_string(i + 1) + ".wav",
                    "Wrong default cache");
        auto number = buttons.get("dialler.number");
        auto one = buttons.get("dialler.one");
        require(number && one && number->caption.empty() && buttons.highlighted() == sibling &&
                    buttons.get("dialler.bg")->bounds.x == 90 && buttons.get("dialler.bg")->bounds.y == 90 &&
                    buttons.get("dialler.bg")->bounds.w == 120 && buttons.get("dialler.bg")->bounds.h == 140 &&
                    number->bounds.x == 100 && number->bounds.y == 208 && number->bounds.w == 101 &&
                    number->bounds.h == 15,
                "Initial keypad geometry or sibling interaction changed");
        dialler->update(109, true);
        require(number->caption.empty(), "Digit dispatched at equality");
        dialler->update(110, true);
        require(number->caption == "1" && buttons.highlighted() == one, "First digit/highlight changed");
        sound(*dialler, "sounds/1.wav");
        auto pixels = draw(*dialler);
        Uint8 r, g, b, a;
        check(SDL_ReadSurfacePixel(pixels.get(), 101, 101, &r, &g, &b, &a));
        require(r == 210 && g == 30 && b == 40, "Highlighted keypad image did not draw");
        dialler->update(2200, false);
        require(number->caption == "1" && dialler->active(), "Paused dialler advanced");
        dialler->update(2200, true);
        require(number->caption == "12", "Resume did not consume one due digit");
        sound(*dialler, "sounds/2.wav");
        dialler->update(2200, true);
        dialler->update(2309, true);
        require(number->caption == "12", "Digit caught up or dispatched at equality");
        dialler->update(2310, true);
        require(number->caption == "127", "Third digit changed");
        sound(*dialler, "sounds/7.wav");
        dialler->update(100000, true);
        require(number->caption == "127.0.0.1" && buttons.get("dialler.one") == one && !dialler->takeCompletion(),
                "Skipped zeroes/punctuation or retained identity changed");
        sound(*dialler, "sounds/1.wav");
        dialler->update(100109, true);
        require(dialler->active() && !dialler->takeCompletion(), "Completion dispatched at equality");
        dialler->update(100110, true);
        require(!dialler->active() && dialler->takeCompletion() && !dialler->takeCompletion() &&
                    buttons.contains(number),
                "Completion was missing/repeated or removed controls before routing");
        dialler->update(500000, true);
        require(!dialler->takeCompletion() && !dialler->takeError() && dialler->takeSoundCommands().empty(),
                "Completed owner resumed");
        dialler->cancel();
        require(!buttons.get("dialler.bg") && buttons.contains(sibling),
                "Retirement removed a sibling or retained keypad");
        auto fresh = make(buttons);
        require(buttons.get("dialler.number") != number, "Replacement reused retired controls");
        fresh->update(1000, true);
        require(buttons.get("dialler.number")->caption == "1", "Late startup rebased native zero boundary");
        fresh->cancel();
        require(fresh->takeSoundCommands().empty() && !fresh->takeCompletion(),
                "Cancellation leaked queued sounds/completion");
    }
    {
        auto packs = content("relay");
        DesktopDialler custom(*renderer, shared->assets->fonts.get(FontRole::Small), shared->assets->theme,
                              buttons, *shared->resources, packs, "hacker-elite:desktop-dialler", "12");
        auto key = buttons.get("relay.key");
        auto field = buttons.get("relay.address");
        require(key && field && buttons.findAt({321, 401}) == key && !buttons.get("dialler.one"),
                "Replacement layout did not own hit testing");
        custom.update(7, true);
        require(field->caption.empty(), "Replacement timer fired at equality");
        custom.update(8, true);
        require(field->caption == "12" && buttons.highlighted() == key && custom.takeCompletion(),
                "Replacement did not publish its field, highlight and completion");
        auto pixels = draw(custom);
        Uint8 r, g, b, a;
        check(SDL_ReadSurfacePixel(pixels.get(), 321, 401, &r, &g, &b, &a));
        require(r == 40 && g == 60 && b == 80, "Replacement active art was ignored");
    }
    require(!buttons.get("relay.key") && !buttons.get("relay.address"), "Replacement controls leaked");
    {
        auto dialler = make(buttons, "12");
        (void)dialler->takeSoundCommands();
        dialler->update(0xfffffff0u, true);
        (void)dialler->takeSoundCommands();
        dialler->update(93, true);
        require(buttons.get("dialler.number")->caption == "1", "Wrapped equality advanced");
        dialler->update(94, true);
        require(buttons.get("dialler.number")->caption == "12", "Unsigned UI wrap lost progress");
    }
    for (const auto name : {"retired-feature", "retired-target"})
        rejects([&] { auto ignored = content(name); });
    {
        auto dialler = make(buttons, std::string(63, '1'));
        const auto number = buttons.get("dialler.number");
        const auto one = buttons.get("dialler.one");
        // Nine undrained cache commands leave room for 55 accepted digit cues.
        for (unsigned i = 1; i <= maxPendingSoundCommands - 9; ++i)
            dialler->update(i * 110, true);
        require(dialler->active() && number->caption == std::string(55, '1'),
                "Pending queue rejected its 64-command bound");
        const auto before = buttons.drawing();
        dialler->update(56 * 110, true);
        require(dialler->takeError() && !dialler->takeError() && !dialler->active() && !dialler->takeCompletion() &&
                    dialler->takeSoundCommands().empty() && number->caption == std::string(55, '1') &&
                    buttons.get("dialler.one") == one && buttons.highlighted() == one,
                "Pending queue overflow published progress, cues or completion");
        const auto after = buttons.drawing();
        require(after.size() == before.size(), "Failed update lost registrations");
        for (std::size_t i = 0; i < before.size(); ++i)
            require(before[i].button == after[i].button, "Failed update reordered controls");
        dialler->update(10000, true);
        require(!dialler->takeError() && !dialler->takeCompletion() && number->caption == std::string(55, '1'),
                "Failed owner retried");
    }
    {
        auto token = std::make_shared<std::atomic_bool>(true);
        const auto before = buttons.drawing();
        rejects([&] { auto dialler = make(buttons, "12", token); });
        require(buttons.drawing().size() == before.size() && buttons.contains(sibling),
                "Cancelled preparation changed registrations");
    }
    {
        auto foreign = buttons.add("dialler.five", {1, 1, 10, 10});
        foreign->caption = "Foreign";
        const auto before = buttons.drawing();
        rejects([&] { auto dialler = make(buttons); });
        require(buttons.drawing().size() == before.size() && buttons.get("dialler.five") == foreign &&
                    foreign->caption == "Foreign",
                "Conflict changed foreign registrations");
        buttons.remove(foreign);
    }
    {
        auto token = std::make_shared<std::atomic_bool>(false);
        auto dialler = make(buttons, "12", token);
        token->store(true);
        dialler->update(1000, true);
        require(!buttons.get("dialler.bg") && !dialler->takeCompletion() && dialler->takeSoundCommands().empty(),
                "External cancellation leaked controls/intent/cues");
    }
    {
        auto dialler = make(buttons);
        buttons.remove("dialler.number");
        auto foreign = buttons.add("dialler.number", {1, 1, 10, 10});
        dialler->update(1000, false);
        require(dialler->takeError() && !dialler->takeCompletion() && buttons.get("dialler.number") == foreign &&
                    !buttons.get("dialler.bg"),
                "Lost ownership produced completion or removed a foreign control");
        dialler->cancel();
        buttons.remove(foreign);
    }
    {
        auto dialler = make(buttons, "");
        dialler->update(110, true);
        buttons.remove("dialler.number");
        require(!dialler->takeCompletion() && dialler->takeError() && !buttons.get("dialler.bg") &&
                    dialler->takeSoundCommands().empty(),
                "Completion survived lost ownership before delivery");
    }
    for (const auto &number : {std::string(64, '1'), std::string("Café"), std::string("1\n2")})
        rejects([&] { auto dialler = make(buttons, number); });
    const auto image = root / "graphics/dialler/nine_h.tif";
    const auto parked = root / "parked-nine.tif";
    fs::rename(image, parked);
    rejects([&] { auto dialler = make(buttons); });
    fs::rename(parked, image);
    require(buttons.drawing().size() == 1 && buttons.contains(sibling) && sibling->caption == "Preserve",
            "Final teardown changed siblings");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << "\nDesktop dialler contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 4)
            throw std::runtime_error("Usage: desktop-dialler-contract FIXTURES ICU BASE");
        const auto path = [&](int i) {
            const std::string s = argv[i];
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(1), path(2), path(3));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
