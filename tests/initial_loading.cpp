// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <cstdlib>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
std::string utf8(const fs::path &path) { const auto bytes = path.u8string(); return {bytes.begin(), bytes.end()}; }
std::unique_ptr<CatalogLoginData> shared(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &fallback, const fs::path &retail) {
    std::vector<std::string> args{"test", "--login", retail.empty() ? "macos" : "windows-linux", utf8(retail.empty() ? root : retail), utf8(data), utf8(base), "--profiles", utf8(root / "active"),
        "--retired-profiles", utf8(root / "retired"), "--fallback", utf8(fallback)};
    std::vector<char *> argv; for (auto &arg : args) argv.push_back(arg.data());
    return loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &fallback, const fs::path &retail) {
    auto startup = shared(root, data, base, fallback, retail);
    const auto &defaults = *startup->content;
    const auto original = Detail::readFile(root / "active/Agent.usr", 1024);
    const std::string native = "Establishing connection to UPLINK public access server...";
    const SdlLifetime sdl; check(SDL_SetHint(SDL_HINT_IME_IMPLEMENTED_UI, "composition")); check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite initial loading", 1024, 768, 0), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto focusName = [&](Frontend &menu) {
        SDL_Event focus{}; focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED; focus.window.windowID = SDL_GetWindowID(window.get()); menu.event(focus, 0);
        SDL_Event tab{}; tab.type = SDL_EVENT_KEY_DOWN; tab.key.windowID = SDL_GetWindowID(window.get()); tab.key.key = SDLK_TAB; menu.event(tab, 0);
        require(SDL_TextInputActive(window.get()), "Fixture did not activate SDL text input");
    };
    const auto draw = [&](Frontend &menu, const char *capture = nullptr) {
        menu.draw(0);
        if (const auto directory = std::getenv("HACKER_ELITE_CAPTURE_DIR"); directory && capture) {
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
            check(bool(image)); check(SDL_SaveBMP(image.get(), (fs::path(directory) / (std::string(capture) + ".bmp")).string().c_str()));
        }
        check(SDL_RenderPresent(renderer.get()));
    };
    const auto release = [&](Frontend &menu, SDL_Rect bounds, std::uint32_t now) {
        SDL_Event event{}; event.type = SDL_EVENT_MOUSE_BUTTON_UP; event.button.windowID = SDL_GetWindowID(window.get()); event.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), bounds.x + bounds.w / 2.f, bounds.y + bounds.h / 2.f, &event.button.x, &event.button.y));
        check(SDL_PushEvent(&event)); bool delivered = false;
        while (SDL_PollEvent(&event)) if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) { menu.event(event, now); delivered = true; }
        require(delivered, "Queued release did not reach the frontend");
    };
    {
        Frontend menu(*window, *renderer, *startup, 0);
        focusName(menu);
        auto oldName = menu.login()->controls.buttons.get("userid_name");
        auto fields = menu.login()->input.animateFields("Agent", "Private", 100, 0);
        release(menu, menu.login()->controls.buttons.get("newgame")->bounds, 1000);
        require(!menu.login() && menu.loading() && !fields->active() && !SDL_TextInputActive(window.get()), "New User retained old login work/input");
        const auto status = menu.loading()->buttons.get("firsttimeloading_text");
        require(status && status->bounds.x == 654 && status->bounds.y == 738 && status->bounds.w == 370 && status->bounds.h == 20, "Native status geometry changed");
        require(menu.loading()->text().empty() && menu.animating(), "Entry was not blank and waiting"); draw(menu, "blank");
        menu.update(3000); require(menu.loading()->text().empty(), "Equality dispatched the strict 2000-ms timer");
        menu.update(3001); require(menu.loading()->text().empty(), "Caption was backdated instead of starting at dispatch");
        menu.update(3751); require(!menu.loading()->text().empty() && native.starts_with(menu.loading()->text()) && menu.loading()->text() != native, "Caption did not reveal an intermediate prefix"); draw(menu, "partial");
        menu.update(4501); require(menu.loading()->text() == native && menu.animating() && !menu.failed(), "1500-ms caption or continuation timer failed"); draw(menu, "complete");
        require(!menu.loading()->buttons.get("loading.start_localhost"), "Local diagram ignored strict caption timer equality");
        menu.update(4502);
        require(menu.loading()->buttons.get("loading.start_localhost") && menu.loading()->buttons.get("loading.start_keylink")
            && !menu.loading()->buttons.get("loading.start_target"), "Local diagram was skipped or later phase caught up"); draw(menu,"local");
        menu.update(5302); require(!menu.loading()->buttons.get("loading.start_target"), "Server arrived at timer equality");
        menu.update(5303); auto server = menu.loading()->buttons.get("loading.start_target");
        require(server && server->bounds.x == 690 && server->bounds.y == 320 && server->bounds.w == 100 && server->bounds.h == 100, "Server arrival geometry changed"); draw(menu,"arrival");
        menu.update(5304); require(server->bounds.x == 690, "Movement rounded a negative fractional displacement");
        menu.update(5553); require(server->bounds.x == 590 && menu.loading()->buttons.get("loading.start_lock")->bounds.x == 550
            && menu.loading()->buttons.get("loading.start_locklink")->bounds.x == 582, "Movement lost native offsets/rates"); draw(menu,"moving");
        menu.update(5803); require(server->bounds.x == 490 && menu.loading()->buttons.get("loading.start_lock")->bounds.x == 450
            && menu.loading()->buttons.get("loading.start_locklink")->bounds.x == 482 && !menu.animating(), "Movement did not finish at its exact deadline"); draw(menu,"settled");
        menu.update(100000); require(menu.loading()->text() == native && !menu.animating() && !menu.loading()->buttons.get("dialler"), "Scene invented dialling/continuation");
        { std::ofstream added(root / "active/Second.usr"); added << "second opaque profile"; }
        release(menu, menu.loading()->buttons.get("onboarding_return")->bounds, 100001);
        require(menu.login() && !menu.loading() && menu.login()->controls.buttons.get("userid_name") != oldName, "Return did not create fresh login controls");
        require(menu.login()->controls.buttons.get("userid_name")->caption.empty() && menu.login()->controls.buttons.get("userid_code")->caption.empty()
            && menu.login()->controls.buttons.get("username 1") && menu.login()->help.active(), "Return restored stale fields/roster/help"); draw(menu);
        release(menu, menu.login()->controls.buttons.get("newgame_text")->bounds, 100002);
        require(bool(menu.loading()), "New User label did not use the same route");
        release(menu, menu.loading()->buttons.get("onboarding_return")->bounds, 100003);
        menu.update(200000); require(menu.login() && !menu.loading(), "Discarded loading timer followed a new screen");
        const auto newBounds = menu.login()->controls.buttons.get("newgame")->bounds;
        release(menu, menu.login()->controls.buttons.get("exitgame")->bounds, 200001);
        require(menu.closeRequested(), "Exit lost its close request");
        release(menu, newBounds, 200002); require(menu.login() && !menu.loading(), "A later queued release escaped Exit termination");
    }
    if (!retail.empty()) {
        require(Detail::readFile(root / "active/Agent.usr", 1024) == original && fs::is_empty(root / "retired"), "Retail resource check changed disposable profiles");
        std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
        std::cout << "Read-only retail-resource entry, caption, Return and Exit passed with disposable storage\n";
        return;
    }
    for (const auto start : {std::uint32_t{0}, std::uint32_t{0xfffffff0}}) {
        FirstLoading screen(startup->data, defaults, "en", startup->assets->fonts, false, start, {}, startup->resources.get(), startup->resourceVariant);
        screen.update(start + 2000); require(screen.text().empty(), "Timer equality or wrap fired early");
        screen.update(start + 10000); require(screen.text().empty(), "Late frame skipped/backdated initial reveal");
        screen.update(start + 11500); require(screen.text() == native, "Late/wrapped reveal failed");
        screen.update(start + 11501); require(screen.buttons.get("loading.start_localhost") && !screen.buttons.get("loading.start_target"), "Late clock caught up past local diagram");
        screen.update(start + 50000); require(screen.buttons.get("loading.start_target")->bounds.x == 690, "Late arrival backdated movement");
        screen.update(start + 50250); require(screen.buttons.get("loading.start_target")->bounds.x == 590, "Wrapped movement failed");
        screen.cancel(); screen.update(start + 51000); require(!screen.animating() && !screen.buttons.get("onboarding_return"), "Cancelled loading owner retained callbacks");
    }
    for (const auto variant : {"silent", "unicode", "custom", "maximum", "replace-failure", "advance-failure", "after-wait", "after-caption", "wrong-result",
            "duplicate-wait", "duplicate-caption", "foreign", "negative", "ambiguous-wait", "loop", "no-navigation-api", "layout"}) {
        const auto content = ContentSet::load({base, root / variant}, &startup->data);
        if (std::string_view(variant) == "custom") fs::remove_all(root / variant / "scripts");
        FirstLoading screen(startup->data, content, "fr", startup->assets->fonts, false, 0);
        FirstLoadingView view(*renderer, startup->assets->fonts, startup->assets->theme);
        if (std::string_view(variant) == "silent") {
            screen.update(10000); require(screen.text().empty() && !screen.animating() && !screen.takeError(), "Suppression called the default rule");
        } else if (std::string_view(variant) == "unicode") {
            screen.update(1); require(screen.text() == "A\u0301", "Reveal split a combining grapheme");
            screen.update(2); require(screen.text() == "A\u0301V" && !screen.takeError(), "Unicode custom caption failed");
        } else if (std::string_view(variant) == "custom") {
            screen.update(0); require(screen.text().empty(), "Zero wait recursed at equality");
            screen.update(1); require(screen.text().empty(), "Advance/reveal was backdated");
            screen.update(2); require(screen.text().empty(), "More than one scheduled invocation ran per update");
            screen.update(3); require(screen.text() == "Rep", "Custom phase/state/localized caption did not advance once per pass");
            screen.update(4); require(screen.text() == "Reprise" && !screen.takeError(), "Custom French caption/retained source failed");
        } else if (std::string_view(variant) == "replace-failure") {
            screen.update(1); screen.update(3); require(screen.text() == "A\u0301V", "Initial accepted caption failed");
            screen.update(102); require(screen.takeError().has_value() && screen.text() == "A\u0301V", "Failed call published its replacement caption");
            screen.update(10000); require(screen.text() == "A\u0301V", "Failed replacement retained its next timer");
        } else if (std::string_view(variant) == "maximum") {
            screen.update(2147483646); require(screen.text().empty(), "Maximum wait fired at equality");
            screen.update(2147483647); screen.update(2147483648U);
            require(screen.text() == "A\u0301V" && !screen.takeError(), "Maximum supported wait/reveal failed");
        } else {
            screen.update(1); require(screen.takeError().has_value() && screen.messages.visible() && screen.text().empty(), "Bad script published effects or lacked explicit failure");
            screen.update(10000); require(screen.text().empty(), "Failed script continued its staged timer/caption");
            screen.buttons.activate("onboarding_return"); require(screen.takeReturnRequest(), "Custom failure trapped the player");
        }
        view.draw(screen); check(SDL_RenderPresent(renderer.get()));
    }
    for (const auto variant : {"scene-custom", "scene-later-failure", "scene-error", "scene-duplicate", "scene-missing", "scene-unknown-image", "scene-invalid-id",
            "scene-negative", "scene-zero", "scene-duration", "scene-duplicate-move", "scene-limit", "scene-without-feature"}) {
        const auto content = ContentSet::load({base, root / variant}, &startup->data);
        FirstLoading screen(startup->data, content, "en", startup->assets->fonts, false, 0, {}, startup->resources.get(), startup->resourceVariant);
        if (std::string_view(variant) == "scene-custom") {
            auto art = screen.buttons.get("loading.art"); require(art && art->bounds.x == 10 && art->bounds.w == 1, "Custom scene did not publish");
            screen.update(1); require(art->bounds.x == 10 && art->bounds.y == 40, "Signed fractional movement did not truncate");
            screen.update(2); require(art->bounds.x == 9 && art->bounds.y == 41, "Custom movement did not interpolate");
            screen.update(4); require(art->bounds.x == 8 && art->bounds.y == 42 && !screen.animating(), "Custom movement completion failed");
            FirstLoadingView view(*renderer, startup->assets->fonts, startup->assets->theme); view.draw(screen);
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface); check(bool(pixels));
            Uint8 r,g,b,a; check(SDL_ReadSurfacePixel(pixels.get(),1023,50,&r,&g,&b,&a));
            require(r==77 && g==128 && b==255, "Horizontal connection coverage/colour/clipping changed");
            check(SDL_ReadSurfacePixel(pixels.get(),1020,50,&r,&g,&b,&a)); require(r!=77 || g!=128 || b!=255, "Connection included its excluded first column");
            check(SDL_ReadSurfacePixel(pixels.get(),1023,52,&r,&g,&b,&a)); require(r!=77 || g!=128 || b!=255, "Connection exceeded two rows");
            check(SDL_ReadSurfacePixel(pixels.get(),8,42,&r,&g,&b,&a)); require(r==180 && g==90 && b==30, "Image did not use native opaque RGB draw");
            screen.buttons.pointer(PointerAction::Move,8,42); require(screen.buttons.highlighted()==art, "Image lost default pointer callbacks");
            screen.buttons.pointer(PointerAction::Move,1023,50); require(screen.buttons.highlighted()==art, "Passive link changed hover state");
            screen.buttons.pointer(PointerAction::Up,939,20); require(screen.takeReturnRequest(), "Custom overlapping art intercepted engine Return");
        } else if (std::string_view(variant) == "scene-later-failure") {
            auto accepted = screen.buttons.get("loading.accepted"); require(accepted && screen.animating(), "Accepted scene failed");
            screen.update(1); require(screen.takeError().has_value() && !screen.buttons.get("loading.rejected") && accepted->bounds.x==10,
                "Failed exported call published scene changes or advanced cancelled movement");
            screen.update(1000); require(accepted->bounds.x==10, "Failed scene retained movement");
        } else {
            require(screen.takeError().has_value() && screen.messages.visible() && !screen.buttons.get("loading.staged")
                && !screen.buttons.get("loading.line") && !screen.buttons.get("loading.same"), "Rejected scene command published partial controls");
            screen.update(10000); require(!screen.buttons.get("loading.start_localhost"), "Scene failure called the default rule");
            screen.buttons.activate("onboarding_return"); require(screen.takeReturnRequest(), "Scene failure disabled Return");
        }
    }
    for (const auto variant : {ResourceVariant::MacOS, ResourceVariant::WindowsLinux}) {
        FirstLoading screen(startup->data, defaults, "en", startup->assets->fonts, false, 0, {}, startup->resources.get(), variant);
        screen.update(2001); screen.update(3502);
        FirstLoadingView view(*renderer, startup->assets->fonts, startup->assets->theme); view.draw(screen);
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface); check(bool(pixels));
        Uint8 r,g,b,a; check(SDL_ReadSurfacePixel(pixels.get(),230,200,&r,&g,&b,&a));
        require(r==(variant==ResourceVariant::MacOS?180:80) && g==90 && b==30, "Local computer art followed the host instead of the resource variant");
    }
    {
        const auto content=ContentSet::load({base,root/"scene-custom"},&startup->data);
        const auto image=root/"graphics/analyser/nonsecure.tif", hidden=root/"graphics/analyser/nonsecure-hidden.tif";
        fs::rename(image,hidden);
        {
            FirstLoading screen(startup->data,content,"en",startup->assets->fonts,false,0,{},startup->resources.get(),startup->resourceVariant);
            require(screen.takeError().has_value() && !screen.buttons.get("loading.art"), "Missing resource published scene controls");
        }
        { std::ofstream corrupt(image); corrupt<<"invalid TIFF"; }
        {
            FirstLoading screen(startup->data,content,"en",startup->assets->fonts,false,0,{},startup->resources.get(),startup->resourceVariant);
            require(screen.takeError().has_value() && !screen.buttons.get("loading.art"), "Corrupt resource published scene controls");
        }
        fs::remove(image); fs::rename(hidden,image);
    }
    for (const auto variant : {"module", "missing-feature"}) {
        const auto content = ContentSet::load({base, root / variant}, &startup->data);
        bool rejected = false;
        try { FirstLoading screen(startup->data, content, "en", startup->assets->fonts, false, 0); }
        catch (const std::exception &) { rejected = true; }
        require(rejected, "Invalid loading provider initialized");
    }
    // Share ICU while preparing candidate content/assets beside an active screen.
    for (const auto variant : {"module", "missing-feature", "after-wait", "skip", "failed-request"}) {
        Resources resources; resources.load(root, ResourceVariant::MacOS);
        auto assets = std::make_unique<LoginAssets>(resources, std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback, Detail::maxResourceBytes)});
        assets->loadPointerImages(resources);
        CatalogLoginData candidate{startup->data, std::make_unique<const ContentSet>(ContentSet::load({base, root / variant}, &startup->data)),
            std::move(assets), "en", false, {}, {}, {}, {}};
        Frontend menu(*window, *renderer, candidate, 0); auto originalName = menu.login()->controls.buttons.get("userid_name");
        focusName(menu);
        require(menu.login()->input.replace("userid_name", "Retained"), "Could not set field before failed/suppressed entry");
        release(menu, menu.login()->controls.buttons.get("newgame")->bounds, 100);
        require(menu.login() && !menu.loading() && originalName->caption == "Retained" && SDL_TextInputActive(window.get()), "Failed/suppressed entry discarded login/input");
        require(std::string_view(variant) == "skip" ? !menu.failed() : menu.failed(), "Provider failure and intentional suppression were confused");
    }
    {
        FirstLoading screen(startup->data, defaults, "en-xa", startup->assets->fonts, false, 0);
        FirstLoadingView view(*renderer, startup->assets->fonts, startup->assets->theme);
        screen.update(2001); screen.update(3501); require(!screen.takeError() && screen.text().starts_with("⟦"), "Pseudo status failed Unicode/layout validation");
        view.draw(screen); check(SDL_RenderPresent(renderer.get()));
    }
    {
        auto cancellation = std::make_shared<std::atomic_bool>(false);
        FirstLoading screen(startup->data, defaults, "en", startup->assets->fonts, false, 0, cancellation);
        cancellation->store(true); screen.update(10000);
        require(screen.text().empty() && !screen.takeError() && !screen.animating(), "Owner cancellation ran pending work or showed failure");
    }
    require(Detail::readFile(root / "active/Agent.usr", 1024) == original && fs::is_empty(root / "retired"), "Onboarding entry/return changed profiles");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "Selected initial loading, strict/wrapped clocks, scoped return, replacement/error isolation and rendering passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5 && argc != 6) return 2;
        const auto path = [](const char *v) { const std::string_view s(v); return fs::path(std::u8string(s.begin(), s.end())); };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), argc == 6 ? path(argv[5]) : fs::path{}); return 0;
    } catch (const std::exception &error) { std::cerr << "Initial loading: " << error.what() << '\n'; return 1; }
}
