// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/hud_header.h"
#include "app/catalog_login_options.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <map>
namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F call) {
    try {
        call();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected HUD rejection");
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
std::string utf8(const fs::path &p) {
    auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files files;
    for (auto &e : fs::directory_iterator(root))
        files[e.path().filename()] = {Detail::readFile(e.path(), 4 * 1024 * 1024), e.last_write_time()};
    return files;
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite HUD header", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en") {
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(data),   utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font), "--locale",   locale};
        std::vector<char *> argv;
        for (auto &a : args)
            argv.push_back(a.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("hud-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned next = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Header" + std::to_string(++next), "hud-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create HUD fixture");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        session.state()->bootComplete = true;
    };
    const auto click = [&](HudHeader &header, ButtonManager &buttons, std::string_view id, std::uint32_t now) {
        auto b = buttons.get(id);
        require(bool(b), "Missing HUD control");
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = SDL_BUTTON_LEFT;
        e.button.windowID = SDL_GetWindowID(window.get());
        check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + b->bounds.w / 2.f,
                                            b->bounds.y + b->bounds.h / 2.f, &e.button.x, &e.button.y));
        header.event(*renderer, e, now);
    };
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en", 768, true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto unrelated = buttons.add("unrelated", {900, 700, 10, 10});
        HudHeader header(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, session,
                         *session.state(), *shared->resources);
        HudHeaderView view(*renderer, shared->assets->fonts, shared->assets->theme, header);
        const auto files = snapshot(root / "active");
        const auto initial = session.state()->date;
        require(buttons.get("hud_location")->caption == "127.0.0.1" && !buttons.get("hud_date")->caption.empty(),
                "HUD did not prepare date/home location");
        click(header, buttons, "hud_speed 2", 100);
        require(session.state()->speed == 2, "Selected fast action failed");
        session.updateClock(151);
        header.update(151);
        require(session.state()->date == initial + 303, "Header advanced clock twice or lost fast step");
        session.state()->connected = true;
        session.state()->route.push_back("128.185.0.8");
        header.update(152);
        require(buttons.get("hud_location")->caption == "128.185.0.8", "Connected route endpoint not displayed");
        check(SDL_SetRenderDrawColor(renderer.get(), 10, 20, 30, 255));
        check(SDL_RenderClear(renderer.get()));
        const SDL_Rect clip{0, 0, 500, 25};
        check(SDL_SetRenderClipRect(renderer.get(), &clip));
        view.draw(header);
        SDL_Rect after{};
        check(SDL_GetRenderClipRect(renderer.get(), &after));
        require(after.x == clip.x && after.w == clip.w && after.h == clip.h, "HUD did not restore clip");
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        const SDL_Rect pixel{298, 4, 1, 1};
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
            SDL_RenderReadPixels(renderer.get(), &pixel), SDL_DestroySurface);
        check(bool(surface));
        Uint8 r, g, b, a;
        check(SDL_ReadSurfacePixel(surface.get(), 0, 0, &r, &g, &b, &a));
        require(r == 0 && g == 220 && b == 0, "Selected speed did not copy its pressed bitmap opaquely");
        click(header, buttons, "hud_speed 0", 200);
        require(session.state()->speed == 0 && messages.visible(),
                "Pause did not atomically show its modal and stop time");
        session.updateClock(999999);
        header.update(999999);
        require(session.state()->date == initial + 303, "Pause advanced time");
        SDL_Event key{};
        key.type = SDL_EVENT_KEY_DOWN;
        key.key.windowID = SDL_GetWindowID(window.get());
        key.key.key = SDLK_RETURN;
        header.event(*renderer, key, 1000000);
        require(messages.visible() && session.state()->speed == 0, "Return dismissed pause");
        buttons.activate("hud_speed 3");
        require(session.state()->speed == 0, "Direct activation bypassed modal");
        click(header, buttons, "msgbox_title", 1000001);
        require(!messages.visible() && session.state()->speed == 1, "Pause title did not resume normal speed");
        click(header, buttons, "hud_speed 0", 1000002);
        click(header, buttons, "msgbox_close", 1000003);
        require(session.state()->speed == 1 && !messages.visible(), "Pause Close did not resume");
        click(header, buttons, "hud_topleftclick", 1000004);
        require(header.takeLogoffRequest() && !header.takeLogoffRequest(), "Corner logoff was not a one-shot intent");
        click(header, buttons, "hud_mainmenu", 1000005);
        require(header.takeLogoffRequest(), "Close icon did not request logoff");
        require(snapshot(root / "active") == files, "HUD controls saved or changed storage");
        messages.show(shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                      shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 1000006);
        auto title = buttons.get("msgbox_title");
        header.cancel();
        require(buttons.get("msgbox_title") == title && buttons.contains(unrelated) && !buttons.get("hud_speed 0"),
                "HUD cancellation removed unrelated controls/modal");
    }
    {
        auto shared = sharedData({}, "en-xa");
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en-xa", 768, false);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en-xa",
                            1024, 768);
        HudHeader header(shared->data, *shared->content, "en-xa", shared->assets->fonts, buttons, messages, session,
                         *session.state(), *shared->resources, true);
        require(buttons.get("hud_date")->caption.starts_with("[") &&
                    buttons.get("hud_date")->caption.ends_with("]") &&
                    buttons.get("hud_speed 2")->tooltip.starts_with("⟦"),
                "Pseudo date/tooltips bypassed catalog presentation");
        HudHeaderView view(*renderer, shared->assets->fonts, shared->assets->theme, header);
        view.draw(header);
        check(SDL_RenderPresent(renderer.get()));
        click(header, buttons, "hud_speed 2", 100);
        require(session.state()->speed == 2, "Pseudo text changed fixed header input");
    }
    for (const auto variant : {"french","bad-title","bad-body"}) {
        const bool french=std::string_view(variant)=="french";
        const auto locale=french?"fr":"en";
        auto shared=sharedData(variant,locale);
        const auto defaults=ContentSet::load({base},&shared->data);
        require(shared->content->sha256()==defaults.sha256(),"Header catalogs changed gameplay identity");
        if (french) fs::remove_all(root/"hud-french");
        GameSession session;prepare(*shared,session);
        ButtonManager buttons;MessageBox messages(shared->data,buttons,shared->assets->fonts,shared->content->catalogs(),locale,1024,768);
        HudHeader header(shared->data,*shared->content,locale,shared->assets->fonts,buttons,messages,session,*session.state(),*shared->resources);
        HudHeaderView view(*renderer,shared->assets->fonts,shared->assets->theme,header);
        const auto files=snapshot(root/"active");
        click(header,buttons,"hud_speed 3",100);require(session.state()->speed==3,"Fixed header selection changed with catalogs");
        click(header,buttons,"hud_speed 0",101);
        if (french) {
            messages.update(10000);
            require(session.state()->speed==0 && messages.text()=="En attente","French pause caption failed");
            click(header,buttons,"msgbox_close",10001);require(session.state()->speed==1 && !messages.visible(),"Translated pause changed resume speed");
            click(header,buttons,"hud_mainmenu",10002);require(header.takeLogoffRequest(),"Translated header changed logoff intent");
            click(header,buttons,"hud_speed 0",10003);header.cancel();
            require(!messages.visible() && session.state()->speed==0,"Cancellation retained its modal or resumed time");
        } else {
            require(session.state()->speed==3 && messages.visible() && header.takeError() && !header.takeError(),"Failed pause changed speed or lost feedback");
            messages.close();click(header,buttons,"hud_speed 1",102);
            require(session.state()->speed==3 && !messages.visible(),"Failed controller retried or replaced accepted state");
        }
        view.draw(header);check(SDL_RenderPresent(renderer.get()));
        require(snapshot(root/"active")==files,"Header action wrote storage");
    }
    for (const auto variant : {"retired-feature","retired-target"}) {
        rejects([&] { auto ignored=sharedData(variant); });
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto existing = buttons.add("hud_date", {0, 0, 1, 1});
        rejects([&] {
            HudHeader h(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, session,
                        *session.state(), *shared->resources);
        });
        require(buttons.contains(existing) && buttons.drawing().size() == 1,
                "Duplicate preparation removed old controls");
        buttons.remove(existing);
        const auto image = root / "graphics/hud/speed3_c.tif", parked = root / "parked-hud-image.tif";
        fs::rename(image, parked);
        rejects([&] {
            HudHeader candidate(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, session,
                                *session.state(), *shared->resources);
        });
        require(buttons.drawing().empty(), "Late image failure registered partial HUD controls");
        fs::rename(parked, image);
        session.state()->speed=4;
        {
            HudHeader hidden(shared->data,*shared->content,"en",shared->assets->fonts,buttons,messages,session,*session.state(),*shared->resources);
            HudHeaderView view(*renderer,shared->assets->fonts,shared->assets->theme,hidden);view.draw(hidden);
            const SDL_Rect area{264,4,1,1};std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixel(SDL_RenderReadPixels(renderer.get(),&area),SDL_DestroySurface);check(bool(pixel));
            Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(pixel.get(),0,0,&r,&g,&b,&a));require(r==220 && g==0 && b==0 && session.state()->speed==4 && !messages.visible(),"Stored speed four selected a visible icon or changed state");
        }
        session.state()->speed = 0;
        auto token = std::make_shared<std::atomic_bool>(false);
        HudHeader h(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, session,
                    *session.state(), *shared->resources, false, token);
        require(!messages.visible() && session.state()->speed == 0, "Saved pause opened a new dialog or reset speed");
        click(h, buttons, "hud_speed 1", 100);
        require(session.state()->speed == 1, "Saved pause could not resume through visible speed button");
        token->store(true);
        click(h, buttons, "hud_mainmenu", 200);
        require(!h.takeLogoffRequest(), "Cancelled header delivered intent");
        h.cancel();
        auto replacement = buttons.add("hud_date", {0, 0, 1, 1});
        h.cancel();
        require(buttons.contains(replacement), "Stale HUD owner removed a replacement control");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "C++ HUD header controls, pause, catalogs, rendering and ownership passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            return 2;
        const auto path = [](const char *x) {
            std::string_view s(x);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
