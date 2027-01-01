// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_tooltip.h"
#include "app/hud_header.h"
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "game/session_command.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <map>
namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
HudHeader::SetSpeed setSpeed(GameSession &session) {
    return [&session](unsigned speed) {
        prepareSessionCommand(session, SetSessionSpeed{speed}).commit(session);
    };
}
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
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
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
    const auto script = Detail::readFile(root / "hud_header.lua", 65536);
    const auto scenario = [&](const std::string &name, HudHeader &header, ButtonManager &buttons,
                              MessageBox &messages, GameSession &session) {
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        const auto integer = [](const ScriptValue &v) { return std::get<std::int64_t>(v); };
        const auto id = [](Args a) { return std::get<std::string>(a[0]); };
        ScriptProgram suite(std::string(script.begin(), script.end()), "hud_header.lua", {
            {"exists", {String}, Boolean, [&](Args a) { return bool(buttons.get(id(a))); }},
            {"at", {String, Integer, Integer, Integer, Integer}, Boolean, [&](Args a) {
                const auto control = buttons.get(id(a));
                return control && control->bounds.x == integer(a[1]) && control->bounds.y == integer(a[2]) &&
                       control->bounds.w == integer(a[3]) && control->bounds.h == integer(a[4]);
            }},
            {"caption", {String}, String, [&](Args a) {
                const auto control = buttons.get(id(a));
                require(bool(control), "Missing header caption");
                return control->caption;
            }},
            {"date", {}, Integer, [&](Args) { return std::int64_t(session.state()->date); }},
            {"speed", {}, Integer, [&](Args) { return std::int64_t(session.state()->speed); }},
            {"modal", {}, Boolean, [&](Args) { return messages.visible(); }},
            {"message", {Integer}, String, [&](Args a) {
                messages.update(integer(a[0]), false);
                return std::string(messages.text());
            }},
            {"logoff", {}, Boolean, [&](Args) { return header.takeLogoffRequest(); }},
            {"failed", {}, Boolean, [&](Args) { return header.takeError().has_value(); }},
            {"click", {String, Integer}, Nil, [&](Args a) -> ScriptValue {
                click(header, buttons, id(a), integer(a[1]));
                return {};
            }},
            {"activate", {String}, Nil, [&](Args a) -> ScriptValue {
                buttons.activate(id(a));
                return {};
            }},
            {"update", {Integer}, Nil, [&](Args a) -> ScriptValue {
                const auto now = integer(a[0]);
                session.updateClock(now);
                header.update(now, sessionHudHeader(*session.state()));
                return {};
            }},
            {"observe", {Integer, Integer, String}, Nil, [&](Args a) -> ScriptValue {
                auto published = sessionHudHeader(*session.state());
                published.date += integer(a[1]);
                published.location = std::get<std::string>(a[2]);
                header.update(integer(a[0]), published);
                return {};
            }},
            {"enter", {Integer}, Nil, [&](Args a) -> ScriptValue {
                SDL_Event event{};
                event.type = SDL_EVENT_KEY_DOWN;
                event.key.windowID = SDL_GetWindowID(window.get());
                event.key.key = SDLK_RETURN;
                header.event(*renderer, event, integer(a[0]));
                return {};
            }}
        });
        std::get<std::monostate>(suite.invoke(name, {}));
    };
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en",
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto unrelated = buttons.add("unrelated", {900, 700, 10, 10});
        HudHeader header(*renderer, *shared, buttons, messages, setSpeed(session), sessionHudHeader(*session.state()));
        const auto files = snapshot(root / "active");
        const auto initial = session.state()->date;
        // This HUD case checks one full Fast step. The clock contract covers the event-head clamp.
        session.state()->worldSchedule.reset();
        require(buttons.get("hud_location")->caption == "127.0.0.1" && !buttons.get("hud_date")->caption.empty(),
                "HUD did not prepare date/home location");
        click(header, buttons, "hud_speed 2", 100);
        require(session.state()->speed == 2, "Selected fast action failed");
        session.updateClock(151);
        header.update(151, sessionHudHeader(*session.state()));
        require(session.state()->date == initial + 303, "Header advanced clock twice or lost fast step");
        session.state()->connected = true;
        session.state()->route.push_back("128.185.0.8");
        require(buttons.get("hud_location")->caption == "127.0.0.1", "Unpublished route changed header location");
        header.update(152, sessionHudHeader(*session.state()));
        require(buttons.get("hud_location")->caption == "128.185.0.8", "Connected route endpoint not displayed");
        check(SDL_SetRenderDrawColor(renderer.get(), 10, 20, 30, 255));
        check(SDL_RenderClear(renderer.get()));
        const SDL_Rect clip{0, 0, 500, 25};
        check(SDL_SetRenderClipRect(renderer.get(), &clip));
        session.state()->speed = 1;
        header.draw();
        session.state()->speed = 2;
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
        require(r == 0 && g == 220 && b == 0, "Last published speed did not draw its pressed bitmap opaquely");
        scenario("pause", header, buttons, messages, session);
        require(snapshot(root / "active") == files, "HUD controls saved or changed storage");
        messages.show(shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.title"),
                      shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.body"), 1000006);
        auto title = buttons.get("msgbox_title");
        header.cancel();
        require(buttons.get("msgbox_title") == title && buttons.contains(unrelated) && !buttons.get("hud_speed 0"),
                "HUD cancellation removed unrelated controls/modal");
    }
    {
        auto shared = sharedData("compact");
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        HudHeader header(*renderer, *shared, buttons, messages, setSpeed(session), sessionHudHeader(*session.state()));
        scenario("replacement", header, buttons, messages, session);
    }
    for (const auto variant : {"french","bad-title","bad-body"}) {
        const bool french=std::string_view(variant)=="french";
        const auto locale=french?"fr":"en";
        auto shared=sharedData(variant,locale);
        const auto defaults=ContentSet::load({base},&shared->data);
        require(shared->content->sha256()==defaults.sha256(),"Header catalogs changed gameplay identity");
        if (french) fs::remove_all(root/"hud-french");
        GameSession session;prepare(*shared,session);
        ButtonManager buttons;MessageBox messages(shared->data,buttons,shared->assets->fonts,*shared->content,locale,1024,768);
        HudHeader header(*renderer, *shared, buttons, messages, setSpeed(session), sessionHudHeader(*session.state()));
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
        header.draw();check(SDL_RenderPresent(renderer.get()));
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
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto existing = buttons.add("hud_date", {0, 0, 1, 1});
        rejects([&] {
            HudHeader h(*renderer, *shared, buttons, messages, setSpeed(session), sessionHudHeader(*session.state()));
        });
        require(buttons.contains(existing) && buttons.drawing().size() == 1,
                "Duplicate preparation removed old controls");
        buttons.remove(existing);
        const auto image = root / "graphics/hud/speed3_c.tif", parked = root / "parked-hud-image.tif";
        fs::rename(image, parked);
        rejects([&] {
            HudHeader candidate(*renderer, *shared, buttons, messages, setSpeed(session), sessionHudHeader(*session.state()));
        });
        require(buttons.drawing().empty(), "Late image failure registered partial HUD controls");
        fs::rename(parked, image);
        session.state()->speed=4;
        {
            HudHeader hidden(*renderer, *shared, buttons, messages, setSpeed(session), sessionHudHeader(*session.state()));
            hidden.draw();
            const SDL_Rect area{264,4,1,1};std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixel(SDL_RenderReadPixels(renderer.get(),&area),SDL_DestroySurface);check(bool(pixel));
            Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(pixel.get(),0,0,&r,&g,&b,&a));require(r==220 && g==0 && b==0 && session.state()->speed==4 && !messages.visible(),"Stored speed four selected a visible icon or changed state");
        }
        session.state()->speed = 0;
        auto token = std::make_shared<std::atomic_bool>(false);
        HudHeader h(*renderer, *shared, buttons, messages, setSpeed(session), sessionHudHeader(*session.state()), token);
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
    std::cout << "Lua HUD header controls, pause, catalogs, rendering and ownership passed\n";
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
