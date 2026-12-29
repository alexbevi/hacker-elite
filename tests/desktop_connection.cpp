// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_tooltip.h"
#include "desktop_arrival_sounds.h"
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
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
std::string utf8(const fs::path &path) {
    const auto s = path.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files files;
    for (const auto &e : fs::recursive_directory_iterator(root))
        if (e.is_regular_file())
            files[e.path().lexically_relative(root)] = {Detail::readFile(e.path(), 4 * 1024 * 1024),
                                                        e.last_write_time()};
    return files;
}
void run(const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &font, bool quickLinks) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Desktop connection", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto sharedData = [&](std::string locale = "en") {
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(icu),    utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font)};
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        shared->locale = std::move(locale);
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Connection" + std::to_string(++serial), "connection-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create connection checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        auto &model = *session.state();
        model.bootComplete = true;
        model.connected = false;
        model.route = {"127.0.0.1"};
        const std::string intermediate = "111.222.333.444";
        require(model.findHost("234.773.0.666") && !model.findHost(intermediate), "Missing source or occupied fixture address");
        auto other = *model.findHost("234.773.0.666");
        other.address = intermediate;
        model.hosts.push_back(std::move(other));
        model.links = {intermediate, "234.773.0.666"};
        model.savedRoute = {"127.0.0.1", intermediate};
        for (auto &host : model.hosts) {
            if (host.address == "127.0.0.1")
                host.location = {100, 100};
            else if (host.address == intermediate) {
                host.location = {300, 150};
                host.display = 2;
            } else if (host.address == "234.773.0.666") {
                host.location = {450, 250};
                host.display = 2;
            }
        }
        model.validate(*shared.content);
        return intermediate;
    };
    const auto click = [&](Desktop &desktop, std::string_view id, std::uint32_t now) {
        auto button = desktop.buttons().get(id);
        if (!button)
            throw std::runtime_error("Missing connection control: " + std::string(id));
        SDL_Event event{};
        event.type = SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.windowID = SDL_GetWindowID(window.get());
        event.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), button->bounds.x + 1.f, button->bounds.y + 1.f,
                                            &event.button.x, &event.button.y));
        desktop.event(event, now);
    };
    const auto key = [&](Desktop &desktop, std::uint32_t now) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = SDL_GetWindowID(window.get());
        event.key.key = SDLK_RETURN;
        desktop.event(event, now);
    };
    const auto open = [&](Desktop &desktop) {
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
    };
    const auto expand = [&](Desktop &desktop, std::uint32_t now) {
        if (!desktop.buttons().get("worldmap_largemap")) {
            click(desktop, "worldmap_smallmap", now);
            (void)desktop.takeSoundCommands();
        }
    };
    const auto route = [&](Desktop &desktop, std::string_view intermediate, std::uint32_t now) {
        expand(desktop, now);
        click(desktop, "worldmap " + std::string(intermediate), now + 1);
        click(desktop, "worldmap 234.773.0.666", now + 2);
        (void)desktop.takeSoundCommands();
    };
    const auto drain = [&](Desktop &desktop) { return desktop.takeSoundCommands(); };
    const auto digit = [&](Desktop &desktop, char expected) {
        auto commands = drain(desktop);
        require(commands.size() == 1 && std::holds_alternative<PlaySound>(commands[0]), "Missing/extra digit cue");
        const auto &play = std::get<PlaySound>(commands[0]);
        require(play.resource == "sounds/" + std::string(1, expected) + ".wav" && play.gain == .25f,
                "Wrong digit cue/gain");
    };
    const auto cache = [&](Desktop &desktop) {
        const auto commands = drain(desktop);
        require(commands.size() == 9, "Dial start issued a close/play cue or omitted preload");
        for (unsigned i = 0; i < 9; ++i)
            require(std::holds_alternative<CacheSound>(commands[i]) &&
                        std::get<CacheSound>(commands[i]).resource == "sounds/" + std::to_string(i + 1) + ".wav",
                    "Wrong preload set");
    };
    const auto finish = [&](Desktop &desktop, std::uint32_t now = 1000) {
        for (unsigned i = 0; i < 12 && desktop.buttons().get("dialler.number"); ++i) {
            desktop.update(now);
            now += 110;
            (void)drain(desktop);
        }
        return now;
    };
    const auto frame = [&](Desktop &desktop) {
        desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
            SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
        check(bool(pixels));
        check(SDL_RenderPresent(renderer.get()));
        return pixels;
    };
    const auto color = [&](SDL_Surface *pixels, int x, int y) {
        Uint8 r, g, b, a;
        check(SDL_ReadSurfacePixel(pixels, x, y, &r, &g, &b, &a));
        return std::array{r, g, b};
    };
    {
        auto shared = sharedData();
        GameSession session;
        const auto middle = prepare(*shared, session);
        auto &model = *session.state();
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored, {},
                        WorldUpdateExecution::Background);
        open(desktop);
        if (quickLinks) {
            click(desktop, "linksscreen_link 1", 210);
        } else {
            route(desktop, middle, 203);
            click(desktop, "worldmap_connect", 210);
        }
        cache(desktop);
        const auto number = desktop.buttons().get("dialler.number");
        require(number && number->caption.empty(), "Desktop did not start the dialler");
        std::uint32_t now = 1000;
        for (char d : std::string_view("23477366")) {
            desktop.update(now);
            digit(desktop, d);
            now += 110;
        }
        click(desktop, "hud_speed 3", now - 1);
        require(model.speed == 3, "Could not select Very Fast during the dial");
        model.date = std::max({model.date, model.worldNextUpdate, model.worldSchedule->events.front().date}) + 1;
        desktop.update(now);
        require(desktop.worldClockHeld() && number->caption == "234.773.0.666" && !model.connected,
                "A pending world tick prevented the dialler from showing its last digit");
        digit(desktop, '6');
        const std::vector<std::string> expected = quickLinks
            ? std::vector<std::string>{"127.0.0.1", "234.773.0.666"}
            : std::vector<std::string>{"127.0.0.1", middle, "234.773.0.666"};
        desktop.update(now + 110);
        desktop.update(now + 111);
        require(model.connected && model.route == expected && !desktop.worldClockHeld() &&
                    !desktop.buttons().get("dialler.number") && desktop.buttons().get("publicserver_message") &&
                    desktop.buttons().get("hud_location")->caption == expected.back() && !desktop.takeError(),
                "Dialling across a background world tick did not publish the route and remote page");
    }
    if (quickLinks) {
        for (const auto name :
             {"default", "localhost", "deleted", "unsupported", "paused", "replace", "map-replace", "quick-replace"}) {
            auto shared = sharedData(name == std::string_view("localhost") ? "fr" : "en");
            GameSession session;
            const auto middle = prepare(*shared, session);
            auto &model = *session.state();
            const bool initialConnected = name != std::string_view("quick-replace");
            auto connection = session.prepareConnection({"127.0.0.1", middle, "234.773.0.666"}, initialConnected, *shared->content);
            session.commitConnection(connection);
            if (name == std::string_view("replace"))
                model.links.push_back("127.0.0.1");
            if (name == std::string_view("localhost"))
                model.links[1] = "127.0.0.1";
            if (name == std::string_view("paused"))
                model.speed = 0;
            const auto saved = model.savedRoute;
            const auto seed = model.randomSeed;
            const auto generation = model.generation;
            const auto date = model.date;
            const auto revision = session.revision();
            const auto files = snapshot(root / "active");
            Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
            open(desktop);
            const auto remote = desktop.buttons().get("linksscreen_link 0");
            expand(desktop, 10);
            click(desktop, "linksscreen_link 1", 11);
            require(!desktop.buttons().get("dialler.number") && model.connected == initialConnected &&
                        model.route.size() == 3,
                    "Expanded map did not block quick-link release");
            click(desktop, "worldmap_close", 12);
            (void)drain(desktop);
            if (name == std::string_view("quick-replace")) {
                expand(desktop, 12);
                click(desktop, "worldmap_connect", 12);
                cache(desktop);
                require(model.route.size() == 3 && desktop.buttons().get("dialler.number"),
                        "Map replacement fixture failed");
            }
            if (name == std::string_view("unsupported")) {
                click(desktop, "linksscreen_link 0", 12);
                require(model.connected && model.route.size() == 3 && desktop.buttons().contains(remote) &&
                            desktop.messages().visible() && !desktop.buttons().get("dialler.number"),
                        "Unsupported initial row disconnected or reset the old route");
                desktop.messages().close();
            }
            // Release chooses the target even when the press began over another row.
            auto pressed = desktop.buttons().get("linksscreen_link 0");
            SDL_Event down{};
            down.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
            down.button.button = SDL_BUTTON_LEFT;
            down.button.windowID = SDL_GetWindowID(window.get());
            check(SDL_RenderCoordinatesToWindow(renderer.get(), pressed->bounds.x + 1.f, pressed->bounds.y + 1.f,
                                                &down.button.x, &down.button.y));
            desktop.event(down, 13);
            click(desktop, "linksscreen_link 1", 14);
            cache(desktop);
            const auto pending = desktop.buttons().get("dialler.number");
            require(pending && !model.connected && model.route == std::vector<std::string>{"127.0.0.1"} &&
                        desktop.buttons().contains(remote) &&
                        desktop.buttons().get("hud_location")->caption == "127.0.0.1" &&
                        desktop.buttons().get("worldmap_connect")->caption.empty(),
                    "Quick dial did not reset/header-update before retaining the old remote");
            if (name == std::string_view("replace")) {
                click(desktop, "linksscreen_link 2", 15);
                cache(desktop);
                require(desktop.buttons().get("dialler.number") != pending && model.route.size() == 1,
                        "A new supported row did not replace the pending quick dial");
            }
            if (name == std::string_view("paused")) {
                desktop.update(1000);
                require(pending->caption.empty() && drain(desktop).empty(), "Paused quick dial advanced");
                model.speed = 1;
            }
            if (name == std::string_view("unsupported")) {
                click(desktop, "linksscreen_link 0", 15);
                require(desktop.messages().visible() && desktop.buttons().get("dialler.number") == pending &&
                            model.route.size() == 1,
                        "Unsupported release replaced the keypad or changed the route");
                desktop.messages().close();
            }
            if (name == std::string_view("deleted")) {
                click(desktop, "linksscreen_deletelink 1", 15);
                require(model.links == std::vector<std::string>{middle}, "Pending target was not deleted");
            }
            // An edited bounce route must not choose a quick-link completion target.
            expand(desktop, 16);
            click(desktop, "worldmap " + middle, 17);
            (void)drain(desktop);
            require(model.route.back() == middle, "Cannot edit route during quick dial");
            const bool mapReplacement = name == std::string_view("map-replace");
            if (mapReplacement) {
                click(desktop, "worldmap 234.773.0.666", 18);
                (void)drain(desktop);
                click(desktop, "worldmap_connect", 19);
                cache(desktop);
                require(model.route.size() == 3 && desktop.buttons().get("dialler.number") != pending,
                        "Map replacement reset the route or reused the quick dial");
            }
            finish(desktop);
            const bool local = name == std::string_view("localhost") || name == std::string_view("replace");
            require(model.route ==
                            (local ? std::vector<std::string>{"127.0.0.1"}
                                   : (mapReplacement ? std::vector<std::string>{"127.0.0.1", middle, "234.773.0.666"}
                                                     : std::vector<std::string>{"127.0.0.1", "234.773.0.666"})) &&
                        model.connected == !local && !desktop.buttons().get("worldmap_largemap") &&
                        !desktop.buttons().get("dialler.number") && !desktop.buttons().contains(remote) &&
                        desktop.buttons().get(local ? "linksscreen_link 0" : "publicserver_message") &&
                        !desktop.takeError(),
                    "Quick completion did not reset again to the original released target");
            require(model.savedRoute == saved && model.randomSeed == seed && model.date == date &&
                        model.generation == generation && session.revision() == revision &&
                        snapshot(root / "active") == files,
                    "Quick connection changed snapshot/RNG/date/identity/storage");
            frame(desktop);
        }
        for (const bool missingImage : {false, true}) {
            auto shared = sharedData();
            GameSession session;
            const auto middle = prepare(*shared, session);
            auto &model = *session.state();
            auto connection = session.prepareConnection({"127.0.0.1", middle, "234.773.0.666"}, true, *shared->content);
            session.commitConnection(connection);
            const auto before = model.route, saved = model.savedRoute;
            const auto files = snapshot(root / "active");
            Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
            open(desktop);
            const auto remote = desktop.buttons().get("linksscreen_link 0");
            const auto foreign = missingImage ? nullptr : desktop.buttons().add("dialler.number", {1, 1, 1, 1});
            const auto image = root / "graphics/dialler/nine_h.tif", parked = root / "parked-nine.tif";
            if (missingImage) fs::rename(image, parked);
            click(desktop, "linksscreen_link 1", 10);
            if (missingImage) fs::rename(parked, image);
            (void)drain(desktop);
            require(model.connected && model.route == before && desktop.buttons().contains(remote) &&
                        desktop.buttons().get("hud_location")->caption == "234.773.0.666" &&
                        desktop.buttons().get("dialler.number") == foreign &&
                        desktop.messages().visible() && desktop.takeError(),
                    "Failed quick dial changed live state or removed owned controls");
            require(model.savedRoute == saved && snapshot(root / "active") == files,
                    "Failed quick dial changed snapshot/storage");
        }
        std::cout << "Renderer: " << SDL_GetRendererName(renderer.get()) << "\nDesktop quick-link contracts passed\n";
        return;
    }
    {
        auto shared = sharedData();
        GameSession session;
        const auto intermediate = prepare(*shared, session);
        auto &model = *session.state();
        model.speed = 0;
        const auto saved = model.savedRoute;
        const auto files = snapshot(root / "active");
        const auto generation = model.generation;
        const auto revision = session.revision();
        const auto seed = model.randomSeed;
        const auto date = model.date;
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        const auto oldRemote = desktop.buttons().get("linksscreen_link 0");
        const auto hud = desktop.buttons().get("hud_date");
        route(desktop, intermediate, 203);
        const auto planned = model.route;
        require(planned == std::vector<std::string>{"127.0.0.1", intermediate, "234.773.0.666"},
                "Normal map clicks did not plan route");
        click(desktop, "worldmap_connect", 210);
        cache(desktop);
        const auto number = desktop.buttons().get("dialler.number");
        require(number && number->caption.empty() && !desktop.buttons().get("worldmap_largemap") &&
                    desktop.buttons().contains(oldRemote) && model.route == planned && !model.connected,
                "Dial start changed route/remote or failed to collapse map");
        auto before = frame(desktop);
        desktop.update(1000);
        require(number->caption.empty() && drain(desktop).empty(), "Paused dial advanced");
        model.speed = 1;
        desktop.update(1000);
        require(number->caption == "2", "First digit did not use native zero boundary");
        digit(desktop, '2');
        desktop.reportSaveFailure(1001);
        const auto modal = desktop.buttons().get("msgbox_title");
        require(modal && desktop.messages().visible(), "Missing independent Desktop dialog");
        desktop.update(1109);
        require(number->caption == "2" && drain(desktop).empty(), "Digit advanced at equality");
        desktop.update(1110);
        digit(desktop, '3');
        desktop.update(5000);
        digit(desktop, '4');
        std::uint32_t now = 5110;
        for (char d : std::string("773666")) {
            desktop.update(now);
            digit(desktop, d);
            now += 110;
        }
        require(!model.connected && number->caption == "234.773.0.666", "Dial completed on final digit or lost prefix");
        desktop.update(now - 1);
        require(!model.connected, "Completion advanced at equality");
        desktop.update(now);
        require(model.connected && model.route == planned && !desktop.buttons().get("dialler.number") &&
                    desktop.buttons().get("publicserver_message") && !desktop.buttons().contains(oldRemote) &&
                    desktop.buttons().get("hud_location")->caption == "234.773.0.666" &&
                    desktop.buttons().get("worldmap_connect")->caption == "Disconnect",
                "Live connection/page/header publication failed");
        require(desktop.buttons().get("msgbox_title") == modal && desktop.buttons().contains(hud) &&
                    !desktop.buttons().get("onboarding_return") && drain(desktop).empty(),
                "Remote replacement lost shared HUD/dialog or added audio");
        auto after = frame(desktop);
        require(color(before.get(), 1000, 50) == color(after.get(), 1000, 50),
                "Embedded public page cleared the HUD/map");
        desktop.messages().close();
        const auto aboutMessage = desktop.buttons().get("publicserver_message");
        desktop.update(now + 100);
        const auto partial = aboutMessage->caption;
        model.speed = 0;
        expand(desktop, now + 101);
        key(desktop, now + 102);
        require(desktop.buttons().contains(aboutMessage) && desktop.buttons().get("worldmap_largemap"),
                "Paused Return navigated public page");
        model.speed = 1;
        key(desktop, now + 103);
        require(desktop.buttons().get("publicserver_option0") && !desktop.buttons().get("worldmap_largemap") &&
                    !desktop.buttons().contains(aboutMessage) && drain(desktop).empty(),
                "About acknowledgement did not collapse silently to menu");
        desktop.update(now + 1103);
        require(aboutMessage->caption == partial && desktop.buttons().get("publicserver_icon0")->bounds.x == 100 &&
                    desktop.buttons().get("publicserver_icon1")->bounds.x == 100,
                "Menu animation or retired caption changed");
        click(desktop, "publicserver_option1", now + 1104);
        require(desktop.buttons().get("publicserver_continue") && !desktop.buttons().get("onboarding_return"),
                "Membership page lost shared embedding");
        model.speed = 0;
        key(desktop, now + 1105);
        require(!desktop.messages().visible(), "Paused membership Return advanced");
        click(desktop, "publicserver_cancel", now + 1106);
        desktop.update(now + 2206);
        click(desktop, "publicserver_option0", now + 2207);
        require(bool(desktop.buttons().get("publicserver_message")), "Menu About route failed");
        model.speed = 1;
        key(desktop, now + 2208);
        desktop.update(now + 3208);
        click(desktop, "publicserver_option1", now + 3209);
        const auto beforeRegistration = model;
        click(desktop, "publicserver_continue", now + 3210);
        key(desktop, now + 3211);
        require(desktop.messages().visible() && model.connected && model.route == planned &&
                    model.profile == beforeRegistration.profile && model.sameWorld(beforeRegistration) &&
                    snapshot(root / "active") == files,
                "Registration refusal changed the connection, profile, world or saves");
        desktop.messages().close();
        click(desktop, "worldmap_connect", now + 3214);
        require(!model.connected && desktop.buttons().get("disconnectedscreen_message") &&
                    model.route == std::vector<std::string>{"127.0.0.1"},
                "Normal connected map did not disconnect");
        click(desktop, "disconnectedscreen_click 0 127.0.0.1", now + 3215);
        require(bool(desktop.buttons().get("linksscreen_link 0")), "Disconnect did not return to Links");
        require(model.savedRoute == saved && model.randomSeed == seed && model.date == date &&
                    model.generation == generation && session.revision() == revision &&
                    snapshot(root / "active") == files && !desktop.takeError(),
                "Connection UI changed identity/RNG/storage or reported failure");
    }
    {
        auto shared = sharedData("fr");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        const auto old = desktop.buttons().get("linksscreen_link 0");
        expand(desktop, 203);
        click(desktop, "worldmap_connect", 204);
        cache(desktop);
        finish(desktop);
        require(!model.connected && model.route == std::vector<std::string>{"127.0.0.1"} &&
                    desktop.buttons().get("linksscreen_link 0") != old &&
                    desktop.buttons().get("hud_location")->caption == "127.0.0.1" &&
                    desktop.buttons().get("worldmap_connect")->caption.empty() && !desktop.takeError(),
                "Localhost did not dial and reconstruct disconnected Links");
        frame(desktop);
    }
    for (const auto name : {"reset", "unsupported", "replace"}) {
        auto shared = sharedData();
        GameSession session;
        const auto middle = prepare(*shared, session);
        auto &model = *session.state();
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        route(desktop, middle, 203);
        click(desktop, "worldmap_connect", 210);
        cache(desktop);
        desktop.update(1000);
        digit(desktop, '2');
        const auto old = desktop.buttons().get("dialler.number");
        const auto remote = desktop.buttons().get("linksscreen_link 0");
        expand(desktop, 1001);
        if (name == std::string_view("replace")) {
            click(desktop, "worldmap_connect", 1002);
            cache(desktop);
            require(desktop.buttons().get("dialler.number") != old &&
                        desktop.buttons().get("dialler.number")->caption.empty(),
                    "Valid redial reused the old keypad");
            finish(desktop, 1003);
            require(model.connected && old->caption == "2" && !desktop.takeError(),
                    "Replacement retained old progress/completion");
        } else {
            if (name == std::string_view("reset"))
                click(desktop, "worldmap_cancel", 1002);
            else {
                click(desktop, "worldmap 234.773.0.666", 1002);
                (void)drain(desktop);
                click(desktop, "worldmap_connect", 1003);
                require(desktop.messages().visible() && desktop.buttons().get("dialler.number") == old,
                        "Unsupported request replaced pending dialler");
            }
            finish(desktop, 1110);
            require(!model.connected && !desktop.buttons().get("dialler.number") && !desktop.takeError(),
                    "Mutated route fabricated a connection or retained completed keypad");
            if (name == std::string_view("reset"))
                require(model.route.size() == 1 && !desktop.buttons().get("worldmap_largemap") &&
                            !desktop.buttons().contains(remote),
                        "Completion used dialled target rather than reset live route");
            else
                require(model.route.back() == middle && desktop.messages().visible() &&
                            desktop.buttons().get("worldmap_largemap") && desktop.buttons().contains(remote),
                        "Unsupported completion changed remote/mode or repaired route");
        }
        frame(desktop);
    }
    {
        auto shared = sharedData();
        GameSession session;
        const auto middle = prepare(*shared, session);
        auto &model = *session.state();
        model.route.push_back(middle);
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        expand(desktop, 203);
        click(desktop, "worldmap_connect", 204);
        require(desktop.messages().visible() && desktop.buttons().get("worldmap_largemap") &&
                    !desktop.buttons().get("dialler.number") && drain(desktop).empty() && !desktop.takeError(),
                "Unsupported final destination changed view or fabricated dialling");
    }
    {
        auto shared = sharedData();
        GameSession oldSession;
        const auto middle = prepare(*shared, oldSession);
        std::shared_ptr<Button> retired;
        std::vector<std::string> planned;
        {
            Desktop desktop(*renderer, *shared, oldSession, *oldSession.state(), 0, Desktop::Entry::Restored);
            open(desktop);
            route(desktop, middle, 203);
            click(desktop, "worldmap_connect", 210);
            (void)drain(desktop);
            desktop.update(1000);
            (void)drain(desktop);
            retired = desktop.buttons().get("dialler.number");
            planned = oldSession.state()->route;
            require(retired && retired->caption == "2", "Pending teardown fixture did not dial");
        }
        GameSession nextSession;
        prepare(*shared, nextSession);
        const auto files = snapshot(root / "active");
        Desktop next(*renderer, *shared, nextSession, *nextSession.state(), 0, Desktop::Entry::Restored);
        open(next);
        next.update(100000);
        require(retired->caption == "2" && !oldSession.state()->connected && oldSession.state()->route == planned &&
                    !next.buttons().get("dialler.number") && next.takeSoundCommands().empty() &&
                    snapshot(root / "active") == files,
                "Retired Desktop completed a dial or delivered into the next agent");
    }

    for (const std::string_view name : {"keep-map-on-dial", "bad-dial-launch"}) {
        auto shared = sharedData();
        shared->content = std::make_unique<const ContentSet>(ContentSet::load({base, root / name}, &shared->data));
        GameSession session;
        const auto host = prepare(*shared, session);
        auto &model = *session.state();
        model.speed = 1;
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        const auto previous = desktop.buttons().get("linksscreen_link 0");
        const bool keep = name == "keep-map-on-dial";
        std::shared_ptr<Button> pending;
        if (!keep) {
            click(desktop, "linksscreen_link 1", 100);
            cache(desktop);
            pending = desktop.buttons().get("dialler.number");
            require(bool(pending), "Could not start the saved-link dial for rollback");
        }
        route(desktop, host, 200);
        const auto planned = model.route;
        const auto expanded = desktop.buttons().get("worldmap_largemap");
        click(desktop, "worldmap_connect", 210);
        require(expanded && desktop.buttons().get("worldmap_largemap") == expanded &&
                    desktop.buttons().contains(previous) && model.route == planned && !model.connected,
                "Dial launch changed the map, previous page, or route before completion");
        if (keep) {
            cache(desktop);
            require(desktop.buttons().get("dialler.number") && !desktop.messages().visible() && !desktop.takeError(),
                    "Dialler replacement could not retain the expanded map");
        } else {
            require(desktop.buttons().get("dialler.number") == pending && drain(desktop).empty() &&
                        desktop.messages().visible() &&
                        desktop.takeError() == "Desktop navigation: Dial launch presentation selection failed",
                    "Rejected launch replaced the pending dial or failed to report the error");
            desktop.messages().close();
        }

        finish(desktop);
        const auto expected = keep ? planned : std::vector<std::string>{"127.0.0.1", "234.773.0.666"};
        require(model.connected && model.route == expected && !desktop.buttons().get("worldmap_largemap") &&
                    !desktop.buttons().get("dialler.number") && desktop.buttons().get("publicserver_message") &&
                    !desktop.takeError(),
                "Dial did not publish the selected connection through the retained map");
    }

    for (const std::string_view name : {"hold-dial", "bad-dial-flow"}) {
        auto shared = sharedData();
        shared->content = std::make_unique<const ContentSet>(ContentSet::load({base, root / name}, &shared->data));
        GameSession session;
        const auto host = prepare(*shared, session);
        auto &model = *session.state();
        model.speed = 1;
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        route(desktop, host, 200);
        const auto planned = model.route;
        const auto previous = desktop.buttons().get("linksscreen_link 0");
        click(desktop, "worldmap_connect", 210);
        const auto number = desktop.buttons().get("dialler.number");
        require(bool(number), "Could not open the dialler for the completion policy");
        const bool hold = name == "hold-dial";
        if (hold) desktop.reportSaveFailure(211);
        for (unsigned step = 0; step < 20; ++step)
            desktop.update(1000 + step * 110);
        require(!model.connected && model.route == planned && desktop.buttons().contains(previous) &&
                    desktop.messages().visible(), "Dialler completion changed the connection or old page early");

        if (hold) {
            require(number->caption == "234.773.0.666" && desktop.buttons().get("dialler.number") == number &&
                        !desktop.takeError(), "Waiting for the modal discarded completed dialler controls");
            model.speed = 0;
            desktop.messages().close();
            desktop.update(4000);
            require(!model.connected && desktop.buttons().get("dialler.number") == number,
                    "Pending completion ran while paused");
            model.speed = 1;
            desktop.update(4001);
            require(model.connected && !desktop.buttons().get("dialler.number") && !desktop.takeError(),
                    "Held completion did not resume after modal dismissal and unpause");
        } else {
            require(!desktop.buttons().get("dialler.number") &&
                        desktop.takeError() == "hacker-elite:desktop-dialler-completion: Dialler completion selection failed",
                    "Invalid completion choice did not retire the dialler and report the error");
        }
    }

    {
        auto shared = sharedData();
        ButtonManager controls;
        MessageBox messages(shared->data, controls, shared->assets->fonts, shared->content->catalogs(), "en", 1024,
                            768);
        controls.enableTooltips(shared->data, shared->assets->fonts, "en",
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), true);
        auto sibling = controls.add("onboarding_return", {900, 10, 100, 20});
        sibling->caption = "Foreign";
        const auto title = shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.title"),
                   body = shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.body");
        messages.show(title, body, 0);
        const auto modal = controls.get("msgbox_title");
        {
            PublicServerForm about(*renderer, *shared, *shared->content, 0, {&controls, &messages});
            require(about.buttons.get("onboarding_return") == sibling, "Embedded page replaced foreign Return");
        }
        require(controls.contains(sibling) && controls.get("msgbox_title") == modal,
                "Embedded retirement closed a Desktop-owned dialog");
        {
            PublicServerForm page(*renderer, *shared, *shared->content, 0, {&controls, &messages},
                                  PublicServerForm::membership);
            controls.activate("publicserver_continue");
            const auto request = page.takeRequest(true, 0);
            require(request && std::get<PublicServerForm::Route>(*request).operation == PublicServerForm::registration &&
                    controls.get("msgbox_title") == modal,
                    "Embedded membership lost navigation or replaced a foreign modal");
        }
        require(controls.get("msgbox_title") == modal && controls.contains(sibling) && !controls.get("publicserver_continue"),
                "Membership teardown changed foreign state or retained controls");
        messages.close();
        {
            PublicServerControls page(shared->data, shared->content->catalogs(), shared->assets->fonts, "en", false,
                                      {&controls, &messages});
            page.show(title, body, 1);
            require(messages.visible(), "Page-owned feedback did not use shared overlays");
        }
        require(!messages.visible() && controls.contains(sibling) && controls.drawing().size() == 1,
                "Page-owned feedback survived retirement or removed siblings");
    }
    std::cout << "Renderer: " << SDL_GetRendererName(renderer.get()) << "\nDesktop map connection contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5 && (argc != 6 || std::string_view(argv[5]) != "--quick-links"))
            throw std::runtime_error("Usage: desktop-connection-contract FIXTURES ICU BASE FONT [--quick-links]");
        const auto path = [&](int i) {
            const std::string s = argv[i];
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(1), path(2), path(3), path(4), argc == 6);
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
