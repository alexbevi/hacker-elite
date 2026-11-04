// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/gateway_boot.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <fstream>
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
struct SdlLifetime {
    ~SdlLifetime() { SDL_Quit(); }
};
void run(const fs::path &root, const fs::path &dataPath, const fs::path &base, const fs::path &fontPath) {
    IcuData data(dataPath);
    const FontSet fonts(Detail::readFile(fontPath, 1024 * 1024));
    const auto defaults = ContentSet::load({base}, &data);
    Theme theme;
    theme.load(
        "NAME: Synthetic\nAUTHOR: Tests\nCOMMENT: Original fixture\nBackground 0.1 0.2 0.3\nDefaultText 0 1 0.5\n");
    const SdlLifetime sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite boot contract", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    GatewayBootView view(*renderer, fonts, theme);
    const auto page = [&](const ContentSet &content, std::string locale = "en", std::uint32_t now = 1000,
                          ScriptCancellation token = {}) {
        return std::make_unique<GatewayBoot>(data, content, std::move(locale), fonts, false, now, std::move(token));
    };
    const auto draw = [&](const GatewayBoot &screen) {
        view.draw(screen);
        const auto visible = [&](SDL_Rect area) {
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
                SDL_RenderReadPixels(renderer.get(), &area), SDL_DestroySurface);
            check(bool(pixels));
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> rgba(
                SDL_ConvertSurface(pixels.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
            check(bool(rgba));
            const auto background = theme.color("Background").rgb();
            for (int y = 0; y < rgba->h; ++y) {
                const auto *row = static_cast<const std::uint8_t *>(rgba->pixels) + y * rgba->pitch;
                for (int x = 0; x < rgba->w; ++x)
                    if (row[4 * x] != background.r || row[4 * x + 1] != background.g || row[4 * x + 2] != background.b)
                        return true;
            }
            return false;
        };
        if (const auto bar = screen.buttons.get("downloadingUOS"); bar && bar->bounds.w > 10)
            require(visible(bar->bounds), "Download bar drew no pixels");
        if (const auto row = screen.buttons.get("syscheckUOS_0"))
            require(visible(row->bounds), "Check text drew no pixels");
        check(SDL_RenderPresent(renderer.get()));
    };
    {
        auto boot = page(defaults);
        if (const auto failure = boot->takeError())
            throw std::runtime_error("Default start: " + *failure);
        require(boot->animating() && !boot->buttons.get("downloadingUOS"), "Boot was not initially blank");
        boot->update(1100);
        require(!boot->buttons.get("downloadingUOS"), "Initial timer fired at equality");
        boot->update(1101);
        auto bar = boot->buttons.get("downloadingUOS");
        require(bar && bar->bounds.x == 190 && bar->bounds.y == 210 && bar->bounds.w == 0 && bar->bounds.h == 15,
                "Native initial bar changed");
        require(boot->buttons.get("downloadingUOS_title")->caption == "Downloading UPLINK Operating System..." &&
                    boot->buttons.get("downloadingUOS_prog")->caption.empty() &&
                    boot->buttons.get("downloadingUOS_prog")->tooltip == "0 %" &&
                    boot->buttons.get("downloadingUOS_current")->caption == " ",
                "Initial download controls changed");
        draw(*boot);
        SDL_Event enter{};
        enter.type = SDL_EVENT_KEY_DOWN;
        enter.key.windowID = SDL_GetWindowID(window.get());
        enter.key.key = SDLK_RETURN;
        boot->event(*renderer, enter);
        require(!boot->takeCompletionRequest(), "Return skipped boot");
        boot->update(6101);
        require(bar == boot->buttons.get("downloadingUOS") && bar->bounds.w == 200 &&
                    boot->buttons.get("downloadingUOS_prog")->caption == "0 %" &&
                    boot->buttons.get("downloadingUOS_current")->caption == "Downloading Core services",
                "Late frame caught up or sampled the new width");
        boot->update(6202);
        require(boot->buttons.get("downloadingUOS_prog")->caption == "100 %" &&
                    boot->buttons.get("downloadingUOS_current")->caption == "Downloading Core services",
                "Completion changed the retained package");
        boot->update(6702);
        require(!boot->buttons.get("syscheckUOS_0"), "Check timer fired at equality");
        std::uint32_t now = 6703;
        boot->update(now);
        for (unsigned i = 0; i < 14; ++i) {
            if (i) {
                now += 251;
                boot->update(now);
            }
            const auto line = boot->buttons.get("syscheckUOS_" + std::to_string(i));
            require(line && line->bounds.x == 20 && line->bounds.y == 130 + static_cast<int>(i) * 20 &&
                        line->bounds.w == 400 && line->bounds.h == 15,
                    "Native check placement/order changed");
            require(!boot->buttons.get("downloadingUOS") && !boot->buttons.get("downloadingUOS_title"),
                    "Download controls survived checks");
            require(!boot->buttons.get("syscheckUOS_OK_" + std::to_string(i)), "Current check was acknowledged early");
            if (i) {
                const auto ok = boot->buttons.get("syscheckUOS_OK_" + std::to_string(i - 1));
                require(ok && ok->caption == "[OK]" && ok->bounds.x == 450 &&
                            ok->bounds.y == 110 + static_cast<int>(i) * 20,
                        "Previous check acknowledgement changed");
            }
            require(!boot->takeCompletionRequest(), "Completion skipped check rows");
            draw(*boot);
        }
        require(boot->buttons.get("syscheckUOS_12")->caption == "Installing Task-Manager you can read fast...",
                "Native task caption changed");
        now += 251;
        boot->update(now);
        require(!boot->takeCompletionRequest(), "Missing penultimate delay");
        boot->update(now + 250);
        require(!boot->takeCompletionRequest(), "Final timer fired at equality");
        boot->update(now + 251);
        require(boot->takeCompletionRequest() && !boot->takeCompletionRequest(),
                "Completion intent was not consumed once");
        boot->update(now + 100000);
        require(!boot->animating() && !boot->takeCompletionRequest() && boot->buttons.get("syscheckUOS_13") &&
                    !boot->buttons.get("syscheckUOS_OK_13"),
                "Completion restarted, cleared rows before persistence or acknowledged row 13");
    }
    {
        auto boot = page(defaults);
        unsigned packages = 0;
        std::string previous;
        for (std::uint32_t now = 1000; now < 12000; ++now) {
            boot->update(now);
            if (const auto current = boot->buttons.get("downloadingUOS_current");
                current && current->caption != " " && current->caption != previous) {
                previous = current->caption;
                ++packages;
            }
        }
        require(packages == 18 && previous == "Downloading Site connect package" && boot->takeCompletionRequest(),
                "Regular frames skipped native package bands");
    }
    {
        auto boot = page(defaults, "en", 0xfffffff0u);
        boot->update(84);
        require(!boot->buttons.get("downloadingUOS"), "Wrapping timer fired at equality");
        boot->update(85);
        require(boot->buttons.get("downloadingUOS") != nullptr, "Wrapping timer missed its deadline");
    }
    {
        auto boot = page(defaults);
        boot->rebaseClock(2000);
        boot->update(2100);
        require(!boot->buttons.get("downloadingUOS"), "Prepared boot timer was backdated across session publication");
        boot->update(2101);
        require(boot->buttons.get("downloadingUOS") && boot->buttons.get("downloadingUOS")->bounds.w == 0,
                "Rebased boot did not start after its deadline");
    }
    const auto load = [&](const char *name) { return ContentSet::load({base, root / name}, &data); };
    {
        const auto content = load("custom");
        auto boot = page(content, "fr");
        require(boot->provider() == "org.example.boot:boot" &&
                    boot->buttons.get("downloadingUOS_title")->caption == "Écran",
                "Custom provider or owned French text was bypassed");
        draw(*boot);
        boot->update(1002);
        require(boot->buttons.get("downloadingUOS_prog")->caption == "37 %" &&
                    boot->buttons.get("downloadingUOS_current")->caption == "Paquet",
                "Custom typed percent/text was bypassed");
        draw(*boot);
        boot->update(1004);
        require(boot->buttons.get("syscheckUOS_0")->caption == "Vérification", "Custom checks were bypassed");
        draw(*boot);
        boot->update(1006);
        require(boot->takeCompletionRequest(), "Custom completion was bypassed");
    }
    {
        const auto content = load("silent");
        auto boot = page(content);
        boot->update(100000);
        require(!boot->animating() && !boot->buttons.get("downloadingUOS") && !boot->takeCompletionRequest(),
                "Silent provider fell back to the default");
    }
    for (const auto name : {"bad-start", "wrong-result", "no-result", "duplicate", "foreign", "layout", "glyph",
                            "duration", "duration-overflow", "type", "percent-signature", "wait-zero", "duplicate-wait",
                            "wait-complete", "complete-wait", "complete-check", "no-bar", "loop"}) {
        const auto content = load(name);
        auto boot = page(content);
        require(boot->takeError().has_value() && !boot->takeError() && boot->messages.visible() &&
                    !boot->buttons.get("downloadingUOS") && !boot->buttons.get("syscheckUOS_0") &&
                    !boot->takeCompletionRequest(),
                "Bad start published a partial presentation or completion");
        boot->update(100000);
        require(!boot->buttons.get("downloadingUOS") && !boot->takeCompletionRequest(),
                "Failed script retried automatically");
    }
    {
        const auto content = load("bad-advance");
        auto boot = page(content);
        const auto bar = boot->buttons.get("downloadingUOS");
        boot->update(1002);
        require(boot->takeError().has_value() && boot->buttons.get("downloadingUOS") == bar && bar->bounds.w == 0 &&
                    !boot->buttons.get("syscheckUOS_0"),
                "Bad advance discarded the preceding frame or published staged checks");
    }
    for (const auto name : {"module", "missing-feature", "wrong-export", "state-schema"}) {
        bool rejected = false;
        try {
            const auto content = load(name);
            auto boot = page(content);
        } catch (const std::exception &) {
            rejected = true;
        }
        require(rejected, "Invalid boot activation accepted or fell back");
    }
    {
        auto boot = page(defaults);
        auto retained = boot->buttons.get("onboarding_return");
        boot->buttons.activate("onboarding_return");
        require(boot->takeReturnRequest() && !boot->takeReturnRequest(), "Return intent was not consumed once");
        boot->cancel();
        boot->update(100000);
        boot->buttons.activate("onboarding_return");
        require(boot->buttons.drawing().empty() && !boot->animating() && !boot->takeCompletionRequest() &&
                    !boot->takeReturnRequest(),
                "Cancelled boot retained controls or callbacks");
        draw(*boot);
        boot.reset();
        retained->on(PointerAction::Up, {});
    }
    {
        auto flag = std::make_shared<std::atomic<bool>>(false);
        auto boot = page(defaults, "en", 1000, flag);
        flag->store(true);
        boot->update(100000);
        boot->buttons.activate("onboarding_return");
        require(!boot->animating() && !boot->takeCompletionRequest() && !boot->takeReturnRequest(),
                "Cancellation token allowed pending boot work");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "Gateway boot timing, drawing, replacement, failure and cancellation passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::invalid_argument("Expected ROOT DATA BASE FONT");
        const auto path = [](const char *value) {
            const std::string_view s(value);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]));
        return 0;
    } catch (const std::exception &failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
