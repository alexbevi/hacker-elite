// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop_arrival_sounds.h"
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <fstream>
#include <iostream>
#include <map>

using namespace HackerElite;
namespace fs = std::filesystem;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files result;
    for (const auto &e : fs::recursive_directory_iterator(root))
        if (e.is_regular_file())
            result[e.path().lexically_relative(root)] = {Detail::readFile(e.path(), 4 * 1024 * 1024),
                                                         e.last_write_time()};
    return result;
}
void run(const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &font, bool disconnection) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Map handoff", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    std::cout << "Renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    const auto sharedData = [&](std::string_view variant = {}) {
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(icu),    utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font)};
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("map-handoff-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session, bool defcon = true) {
        OnboardingProfile profile{{"Handoff" + std::to_string(++serial), "handoff-private-key"},
                                  {3, defcon},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create test checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        auto &model = *session.state();
        model.bootComplete = true;
        model.hosts[0].location = {100, 100};
        model.hosts[1].location = {200, 100};
        model.hosts[2].location = {200, 200};
        model.hosts[1].display = 2;
        model.hosts[2].display = 0;
        model.links = {model.hosts[1].address, model.hosts[2].address};
        model.route = {"127.0.0.1", model.hosts[1].address, model.hosts[2].address};
        model.connected = true;
        model.validate(*shared.content);
    };
    const auto click = [&](Desktop &desktop, std::string_view id, std::uint32_t now) {
        auto b = desktop.buttons().get(id);
        require(bool(b), "Missing handoff control");
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.windowID = SDL_GetWindowID(window.get());
        e.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                            &e.button.y));
        desktop.event(e, now);
    };
    using Frame = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
    const auto frame = [&](Desktop &desktop) {
        desktop.draw();
        Frame result(SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
        check(bool(result));
        return result;
    };
    const auto color = [&](const Frame &image, int x, int y) {
        Uint8 r, g, b, a;
        check(SDL_ReadSurfacePixel(image.get(), x, y, &r, &g, &b, &a));
        return Rgb{r, g, b};
    };
    const auto white = [&](const Frame &image, int x, int y) {
        auto c = color(image, x, y);
        return c.r == 255 && c.g == 255 && c.b == 255;
    };
    const auto cue = [&](Desktop &desktop, std::string_view key = "sounds/close.wav", float gain = .25f) {
        auto commands = desktop.takeSoundCommands();
        require(commands.size() == 1 && std::holds_alternative<PlaySound>(commands[0]),
                "Map cue missing or duplicated");
        const auto &play = std::get<PlaySound>(commands[0]);
        require(play.resource == key && play.gain == gain && desktop.takeSoundCommands().empty(),
                "Map cue changed or replayed");
    };
    if (disconnection) {
        const auto enter = [&](Desktop &desktop) {
            desktop.start(0);
            consumeDesktopArrivalSounds(desktop);
            if (desktop.buttons().get("okbutton 0 0 127.0.0.1"))
                click(desktop, "okbutton 0 0 127.0.0.1", 0);
            require(bool(desktop.buttons().get("linksscreen_link 0")), "Disconnect fixture has no remote Links");
        };
        const auto key = [&](Desktop &desktop, std::uint32_t now) {
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.windowID = SDL_GetWindowID(window.get());
            event.key.key = SDLK_RETURN;
            desktop.event(event, now);
        };
        for (unsigned test = 0; test < 5; ++test) {
            const bool expanded = test == 2 || test == 3;
            const bool early = test == 1 || test == 2;
            const bool paused = test == 0 || test == 4;
            const bool pseudo = test == 4;
            auto shared = sharedData();
            if (pseudo)
                shared->locale = "en-xa";
            GameSession session;
            prepare(*shared, session);
            auto &model = *session.state();
            if (paused)
                model.speed = 0;
            model.savedRoute = {"127.0.0.1", model.hosts[1].address};
            const auto saved = model.savedRoute;
            const auto seed = model.randomSeed, date = model.date, speed = model.speed;
            const auto generation = model.generation;
            const auto revision = session.revision();
            const auto files = snapshot(root / "active");
            Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
            enter(desktop);
            const auto oldRemote = desktop.buttons().get("linksscreen_link 0");
            if (expanded) {
                click(desktop, "worldmap_smallmap", 203);
                cue(desktop);
                click(desktop, "worldmap_zoomin", 204);
            }
            const auto map = desktop.buttons().get(expanded ? "worldmap_largemap" : "worldmap_smallmap");
            const auto location = expanded ? desktop.buttons().get("worldmap " + model.hosts[1].address) : nullptr;
            const auto bounds = location ? location->bounds : SDL_Rect{};
            click(desktop, "worldmap_connect", 1000);
            const auto message = desktop.buttons().get("disconnectedscreen_message");
            const auto ok = desktop.buttons().get("disconnectedscreen_click 0 127.0.0.1");
            require(!model.connected && model.route == std::vector<std::string>{"127.0.0.1"} &&
                        model.savedRoute == saved,
                    "Disconnect did not reset only the live connection/route");
            require(message && ok && message->caption.empty() && ok->bounds.x == 270 && ok->bounds.y == 380 &&
                        ok->bounds.w == 100 && ok->bounds.h == 20 && message->bounds.x == 50 &&
                        message->bounds.y == 120 && message->bounds.w == 400 && message->bounds.h == 30 &&
                        !desktop.buttons().contains(oldRemote),
                    "Disconnect notice ownership/geometry or initial caption changed");
            require(desktop.buttons().get("hud_location")->caption == "127.0.0.1" && desktop.buttons().contains(map) &&
                        bool(desktop.buttons().get("worldmap_largemap")) == expanded &&
                        desktop.takeSoundCommands().empty() && !desktop.takeError(),
                    "Disconnect failed to refresh HUD/map or added a cue");
            if (expanded)
                require(desktop.buttons().get(location->id()) == location && location->bounds.x == bounds.x &&
                            location->bounds.y == bounds.y && !desktop.buttons().get("worldmaptempcon 0") &&
                            desktop.buttons().get("worldmap_connect")->caption == "Connect",
                        "Expanded disconnect reset the camera/control or retained a temporary hop");
            else
                require(desktop.buttons().get("worldmap_connect")->caption.empty(),
                        "Compact disconnect retained its strip caption");
            auto blank = frame(desktop);
            desktop.update(1062);
            if (!pseudo)
                require(message->caption.empty(), "Disconnect caption advanced before its float-rate boundary");
            desktop.update(1063);
            if (!pseudo)
                require(message->caption == "C", "Disconnect caption missed its first native character");
            if (!expanded && !pseudo) {
                auto shown = frame(desktop);
                bool changed = false;
                for (int y = 120; y < 150; ++y)
                    for (int x = 50; x < 450; ++x) {
                        const auto a = color(blank, x, y), b = color(shown, x, y);
                        changed |= a.r != b.r || a.g != b.g || a.b != b.b;
                    }
                require(changed, "Disconnect caption did not draw any glyph pixels");
            }
            if (paused) {
                key(desktop, 1064);
                require(desktop.buttons().contains(message), "Paused Return acknowledged the remote screen");
            }
            if (!early) {
                desktop.update(3000);
                require(message->caption ==
                            shared->content->catalogs()
                                .lookup(shared->locale, "org.hackerelite.base:desktop.gateway.disconnected.body")
                                .message.text,
                        "Disconnect caption text/duration changed");
                desktop.update(10000);
                if (paused)
                    require(!desktop.animating(), "Finished paused notice retained animation");
            }
            const auto retained = message->caption;
            if (early)
                key(desktop, 1064);
            else {
                if (expanded) {
                    click(desktop, "worldmap_close", 10001);
                    cue(desktop);
                }
                click(desktop, "disconnectedscreen_click 0 127.0.0.1", 10002);
            }
            require(!desktop.buttons().contains(message) && !desktop.buttons().get("worldmap_largemap") &&
                        desktop.buttons().get("linksscreen_link 0") && desktop.takeSoundCommands().empty(),
                    "Disconnect acknowledgement did not return silently to compact Links");
            desktop.update(50000);
            require(message->caption == retained && !model.connected && model.route.size() == 1 &&
                        model.savedRoute == saved && model.date == date && model.randomSeed == seed &&
                        model.speed == speed && model.generation == generation && session.revision() == revision &&
                        snapshot(root / "active") == files && !desktop.takeError(),
                    "Acknowledgement replayed a caption or changed session identity/RNG/storage");
            frame(desktop);
        }
        for (const auto name : {"silent", "redirect", "custom", "after", "wrong", "duplicate", "second-effect",
                                "budget", "duration", "missing", "layout", "feature", "inactive", "sound", "old-host",
                                "present-failure", "ack-after", "conflict"}) {
            auto shared =
                sharedData(name == std::string_view("conflict") ? std::string{} : "disconnect-" + std::string(name));
            GameSession session;
            prepare(*shared, session);
            auto &model = *session.state();
            model.speed = 0;
            model.savedRoute = {"127.0.0.1", model.hosts[1].address};
            if (name == std::string_view("inactive"))
                model.connected = false;
            const auto route = model.route, saved = model.savedRoute;
            const auto seed = model.randomSeed, date = model.date;
            const auto files = snapshot(root / "active");
            Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
            enter(desktop);
            const bool expanded = name == std::string_view("present-failure") || name == std::string_view("ack-after");
            if (expanded) {
                click(desktop, "worldmap_smallmap", 203);
                (void)desktop.takeSoundCommands();
            }
            const auto remote = desktop.buttons().get("linksscreen_link 0");
            const auto map = desktop.buttons().get(expanded ? "worldmap_largemap" : "worldmap_smallmap");
            std::shared_ptr<Button> sibling;
            if (name == std::string_view("conflict")) {
                sibling = desktop.buttons().add("disconnectedscreen_subtitle", {1, 700, 5, 5});
                sibling->caption = "Preserve";
            }
            const auto controls = desktop.buttons().drawing();
            if (name == std::string_view("inactive")) {
                desktop.buttons().activate("hud_hardware");
                desktop.update(1000);
            } else
                click(desktop, "worldmap_connect", 1000);
            if (name == std::string_view("silent")) {
                require(model.connected && model.route == route &&
                            !desktop.buttons().get("disconnectedscreen_message") && !desktop.messages().visible() &&
                            !desktop.takeError(),
                        "Silent provider fell back to default disconnection");
            } else if (name == std::string_view("redirect")) {
                require(model.connected && model.route == route && desktop.messages().visible() && !desktop.takeError(),
                        "Redirected disconnect changed the connection");
            } else if (name == std::string_view("custom") || name == std::string_view("ack-after")) {
                const auto message = desktop.buttons().get("disconnectedscreen_message");
                require(!model.connected && model.route == std::vector<std::string>{"127.0.0.1"} && message &&
                            !desktop.takeError(),
                        "Custom accepted disconnect failed");
                if (name == std::string_view("custom")) {
                    require(desktop.buttons().get("disconnectedscreen_click 0 127.0.0.1")->caption == "Done",
                            "Custom notice used the default button text");
                    desktop.update(1050);
                    require(message->caption.empty(), "Custom reveal lost retained float rounding");
                    desktop.update(1051);
                    require(message->caption == "C", "Custom reveal did not start");
                    desktop.update(1199);
                    require(message->caption == "Caf", "Custom reveal split UTF-8");
                    desktop.update(1201);
                    require(message->caption == "Café", "Custom notice fell back to English");
                    click(desktop, "disconnectedscreen_click 0 127.0.0.1", 1202);
                    require(!desktop.buttons().contains(message) && desktop.buttons().get("linksscreen_link 0"),
                            "Custom acknowledgement failed");
                } else {
                    desktop.update(1063);
                    desktop.buttons().activate("disconnectedscreen_click 0 127.0.0.1");
                    desktop.update(1064);
                    require(desktop.takeError() && desktop.messages().visible() &&
                                desktop.buttons().contains(message) && desktop.buttons().contains(map) &&
                                !desktop.buttons().get("linksscreen_link 0"),
                            "Failed acknowledgement replaced the active notice/map");
                    desktop.messages().close();
                    const auto caption = message->caption;
                    desktop.update(10000);
                    require(message->caption == caption && !desktop.takeError(),
                            "Failed acknowledgement retried its reveal/navigation");
                }
            } else {
                require(model.connected == (name != std::string_view("inactive")) && model.route == route &&
                            desktop.takeError() && !desktop.takeError() && desktop.messages().visible() &&
                            !desktop.buttons().get("disconnectedscreen_message"),
                        "Rejected disconnection published state/notice or lost failure feedback");
                desktop.messages().close();
                require(desktop.buttons().contains(map) && desktop.buttons().contains(remote) &&
                            desktop.buttons().drawing().size() == controls.size(),
                        "Disconnection rollback lost registrations");
                for (std::size_t i = 0; i < controls.size(); ++i)
                    require(desktop.buttons().drawing()[i].button == controls[i].button,
                            "Disconnection rollback reordered/replaced controls");
                if (sibling)
                    require(desktop.buttons().contains(sibling) && sibling->caption == "Preserve",
                            "Conflict changed a sibling");
                click(desktop, "worldmap_connect", 1100);
                desktop.update(1101);
                require(model.route == route && !desktop.takeError() && !desktop.messages().visible(),
                        "Failed navigation retried or fell back");
            }
            require(model.savedRoute == saved && model.randomSeed == seed && model.date == date &&
                        snapshot(root / "active") == files && desktop.takeSoundCommands().empty(),
                    "Disconnect changed snapshot/RNG/storage or added sound");
            frame(desktop);
        }
        for (const auto name : {"requires", "start-scope"}) {
            bool rejected = false;
            try {
                auto shared = sharedData("disconnect-" + std::string(name));
                GameSession session;
                prepare(*shared, session);
                Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
            } catch (const std::exception &) {
                rejected = true;
            }
            require(rejected, "Invalid disconnect declaration/start scope was accepted");
        }
        check(SDL_RenderPresent(renderer.get()));
        return;
    }
    for (bool defcon : {false, true}) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session, defcon);
        const auto files = snapshot(root / "active");
        const auto route = session.state()->route;
        const auto rng = session.state()->randomSeed;
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 0);
        auto remote = desktop.buttons().get("linksscreen_link 0");
        require(bool(remote), "Initial Links page is absent");
        auto compact = desktop.buttons().get("worldmap_smallmap");
        auto connect = desktop.buttons().get("worldmap_connect");
        desktop.update(101);
        desktop.update(202);
        click(desktop, "worldmap_smallmap", 203);
        cue(desktop);
        require(desktop.buttons().get("worldmap_largemap") && !desktop.buttons().contains(compact) &&
                    desktop.buttons().contains(remote),
                "Expansion replaced remote or retained compact controls");
        auto large = desktop.buttons().get("worldmap_close");
        auto image = frame(desktop);
        auto bg = color(image, 800, 400);
        if (bg.r != (defcon ? 70 : 20) || bg.g != (defcon ? 90 : 40) || bg.b != (defcon ? 110 : 60)) {
            throw std::runtime_error("Desktop overlay RGB " + std::to_string(bg.r) + "," + std::to_string(bg.g) + "," +
                                     std::to_string(bg.b) + "; defcon=" + std::to_string(defcon));
        }
        require(white(image, 352, 300), "Expansion reset the compact stipple phase");
        const auto display = session.state()->hosts[1].display;
        desktop.buttons().activate("linksscreen_showlink 0");
        require(session.state()->hosts[1].display == display, "Expanded overlay leaked a Links callback");
        desktop.update(402);
        require(white(frame(desktop), 352, 300), "Expansion reset the shared 200ms boundary");
        desktop.update(403);
        desktop.update(604);
        require(!white(frame(desktop), 352, 300), "Expanded mode did not advance shared phase once");
        click(desktop, "worldmap_close", 605);
        cue(desktop);
        require(desktop.buttons().contains(compact) && desktop.buttons().get("worldmap_connect") == connect &&
                    !desktop.buttons().contains(large),
                "Return did not restore compact registrations");
        require(white(frame(desktop), 824, 80), "Return reset shared phase");
        desktop.update(705);
        desktop.update(807);
        require(!white(frame(desktop), 824, 80), "Compact resumed with a reset boundary or hidden VM update");
        click(desktop, "worldmap_smallmap", 808);
        cue(desktop);
        require(desktop.buttons().get("worldmap_close") == large, "Expanded owner was recreated");
        click(desktop, "worldmap_zoomin", 809);
        SDL_Event move{};
        move.type = SDL_EVENT_MOUSE_MOTION;
        move.motion.windowID = SDL_GetWindowID(window.get());
        check(SDL_RenderCoordinatesToWindow(renderer.get(), 1001, 309, &move.motion.x, &move.motion.y));
        desktop.event(move, 810);
        desktop.update(10000);
        const auto address = session.state()->hosts[1].address;
        auto location = desktop.buttons().get("worldmap " + address);
        const auto bounds = location->bounds;
        click(desktop, "worldmap_close", 10001);
        cue(desktop);
        const auto imagePath = root / (defcon ? "graphics/worldmaplarge_defcon.tif" : "graphics/worldmaplarge.tif");
        const auto pixels = Detail::readFile(imagePath, 1024 * 1024);
        fs::remove(imagePath);
        click(desktop, "worldmap_smallmap", 10002);
        {
            std::ofstream out(imagePath, std::ios::binary);
            out.write(reinterpret_cast<const char *>(pixels.data()), pixels.size());
        }
        cue(desktop);
        const auto restored = desktop.buttons().get("worldmap " + address)->bounds;
        require(SDL_RectsEqual(&bounds, &restored), "Zoom/pan camera was lost across modes");
        session.state()->speed = 0;
        click(desktop, "worldmap_loadconnection", 10003);
        require(desktop.animating() && !desktop.messages().visible(), "Paused status did not keep Desktop awake");
        desktop.update(20000);
        require(!desktop.animating() && !desktop.buttons().get("worldmap_texthelp")->caption.empty(),
                "Paused status did not finish");
        click(desktop, "worldmap_cancel", 20001);
        cue(desktop);
        click(desktop, "worldmap_smallmap", 20002);
        cue(desktop);
        require(desktop.buttons().get("worldmap_texthelp")->caption.empty(), "Reopening replayed an old caption");
        click(desktop, "worldmap_saveconnection", 20003);
        require(!desktop.messages().visible() && desktop.takeSoundCommands().empty() &&
                    session.state()->savedRoute == route,
                "Desktop did not publish a silent route snapshot");
        desktop.update(20803);
        require(desktop.buttons().get("worldmap_texthelp")->caption == "Connection saved",
                "Desktop did not reveal snapshot feedback");
        require(session.state()->route == route && session.state()->randomSeed == rng &&
                    snapshot(root / "active") == files,
                "Mode handoff mutated gameplay or storage");
        session.state()->connected = false;
        desktop.update(20804);
        click(desktop, "worldmap " + session.state()->hosts[1].address, 20805);
        cue(desktop, "sounds/addlink.wav");
        require(session.state()->route == std::vector<std::string>{"127.0.0.1", session.state()->hosts[2].address} &&
                    session.state()->savedRoute == route,
                "Desktop route edit changed the wrong hop or snapshot");
        click(desktop, "worldmap_cancel", 20806);
        require(session.state()->route.size() == 1 && desktop.buttons().get("worldmap_largemap") &&
                    desktop.takeSoundCommands().empty(),
                "Desktop reset closed the map or added a cue");
        click(desktop, "worldmap_loadconnection", 20807);
        require(session.state()->route == route && desktop.takeSoundCommands().empty() &&
                    session.state()->randomSeed == rng && snapshot(root / "active") == files,
                "Desktop Load lost saved order or changed RNG/storage");
        click(desktop, "worldmap_close", 20808);
        cue(desktop);
        require(desktop.buttons().contains(remote), "Remote page did not survive repeated modes");
    }
    for (const auto variant :
         {"silent", "after", "duplicate", "wrong", "sound-scope", "gain", "budget", "expanded-invalid", "custom",
          "remote", "remote-error", "compact-lifetime", "expanded-lifetime"}) {
        auto shared = sharedData(variant);
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        const auto files = snapshot(root / "active");
        const std::string name = variant;
        auto compact = desktop.buttons().get("worldmap_smallmap");
        click(desktop, "worldmap_smallmap", 1);
        if (name == "silent")
            require(desktop.buttons().contains(compact) && !desktop.messages().visible() &&
                        desktop.takeSoundCommands().empty(),
                    "Silent navigation fell back");
        else if (name == "custom") {
            cue(desktop, "sounds/custom.wav", .5f);
            click(desktop, "worldmap_close", 2);
            cue(desktop, "sounds/custom.wav", .5f);
            require(desktop.buttons().contains(compact), "Custom mode rule did not return");
        } else if (name == "remote" || name == "remote-error") {
            require(bool(desktop.buttons().get("worldmap_largemap")), "Remote fixture did not expand");
            click(desktop, "hud_hardware", 2);
            if (name == "remote")
                require(desktop.buttons().contains(compact) && desktop.buttons().get("okbutton 0 0 127.0.0.1"),
                        "Remote replacement did not collapse map");
            else
                require(!desktop.buttons().contains(compact) && desktop.buttons().get("worldmap_largemap") &&
                            desktop.takeError(),
                        "Failed remote preflight collapsed map");
            require(desktop.takeSoundCommands().empty(), "Remote replacement invented a close cue");
        } else if (name == "compact-lifetime" || name == "expanded-lifetime") {
            cue(desktop);
            desktop.update(10000);
            require(!desktop.takeError(), "Hidden compact VM advanced");
            click(desktop, "worldmap_close", 10001);
            cue(desktop);
            if (name == "compact-lifetime") {
                click(desktop, "worldmap_smallmap", 10002);
                const auto error = desktop.takeError();
                require(error && error->find("compact VM retained") != error->npos &&
                            desktop.buttons().contains(compact),
                        "Compact provider locals were lost");
            } else {
                desktop.update(20000);
                require(!desktop.takeError(), "Hidden expanded VM advanced");
                click(desktop, "worldmap_smallmap", 20001);
                cue(desktop);
                click(desktop, "worldmap_close", 20002);
                desktop.update(20020);
                require(desktop.buttons().get("worldmap_largemap") &&
                            desktop.buttons().get("worldmap_texthelp")->caption == "Retained" &&
                            desktop.takeSoundCommands().empty(),
                        "Expanded provider locals were lost");
            }
        } else {
            require(desktop.buttons().contains(compact) && !desktop.buttons().get("worldmap_largemap") &&
                        desktop.messages().visible() && desktop.takeError() && desktop.takeSoundCommands().empty(),
                    "Rejected navigation published mode or sound");
            desktop.messages().close();
            click(desktop, "worldmap_smallmap", 2);
            require(!desktop.takeError() && !desktop.messages().visible(), "Failed navigation retried");
        }
        require(snapshot(root / "active") == files, "Custom map rule wrote a session");
        frame(desktop);
    }
    for (bool corrupt : {false, true}) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        auto compact = desktop.buttons().get("worldmap_smallmap");
        const auto path = root / "graphics/worldmaplarge_defcon.tif";
        const auto bytes = Detail::readFile(path, 1024 * 1024);
        if (corrupt) {
            std::ofstream out(path, std::ios::binary | std::ios::trunc);
            out << "invalid";
        } else
            fs::remove(path);
        click(desktop, "worldmap_smallmap", 1);
        {
            std::ofstream out(path, std::ios::binary | std::ios::trunc);
            out.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
        }
        require(desktop.buttons().contains(compact) && !desktop.buttons().get("worldmap_largemap") &&
                    desktop.takeError() && desktop.takeSoundCommands().empty(),
                "Failed image preparation damaged active map");
        desktop.messages().close();
        frame(desktop);
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "worldmap_smallmap", 1);
        session.reset();
        require(desktop.takeSoundCommands().empty(), "Retired publication retained a cue");
        click(desktop, "worldmap_close", 2);
        require(desktop.takeSoundCommands().empty(), "Retired callback acted");
        desktop.draw();
    }
    check(SDL_RenderPresent(renderer.get()));
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5 && !(argc == 6 && std::string_view(argv[5]) == "--disconnect"))
            throw std::runtime_error("Usage: map-handoff-contract FIXTURES ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string s = argv[i];
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(1), path(2), path(3), path(4), argc == 6);
        std::cout << "Map handoff checks passed\n";
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Map handoff: " << why.what() << '\n';
        return 1;
    }
}
