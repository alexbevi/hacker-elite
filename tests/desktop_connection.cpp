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
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en") {
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(icu),    utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font)};
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        shared->locale = std::move(locale);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(ContentSet::load(
                {base, root / ((quickLinks ? "quick-" : "connect-") + std::string(variant))}, &shared->data));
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
        const auto other = std::ranges::find_if(model.hosts, [](const auto &host) {
            return host.address != "127.0.0.1" && host.address != "234.773.0.666";
        });
        require(other != model.hosts.end() && model.findHost("234.773.0.666"), "Missing source hosts");
        const auto intermediate = other->address;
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
    if (quickLinks) {
        for (const auto name :
             {"default", "localhost", "deleted", "unsupported", "paused", "replace", "map-replace", "quick-replace"}) {
            auto shared = sharedData({}, name == std::string_view("localhost") ? "en-xa" : "en");
            GameSession session;
            const auto middle = prepare(*shared, session);
            auto &model = *session.state();
            model.route = {"127.0.0.1", middle, "234.773.0.666"};
            const bool initialConnected = name != std::string_view("quick-replace");
            model.connected = initialConnected;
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
        for (const auto name : {"silent", "after", "wrong", "duplicate", "budget", "wrong-address", "completion-scope",
                                "feature", "keypad-assets", "keypad-conflict", "complete-after", "complete-map",
                                "complete-wrong", "complete-suppress", "complete-redial"}) {
            const bool defaultContent = name == std::string_view("keypad-conflict") || name == std::string_view("keypad-assets");
            auto shared = sharedData(defaultContent ? std::string_view{} : name);
            GameSession session;
            const auto middle = prepare(*shared, session);
            auto &model = *session.state();
            model.connected = true;
            model.route = {"127.0.0.1", middle, "234.773.0.666"};
            const auto before = model.route, saved = model.savedRoute;
            const auto files = snapshot(root / "active");
            Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
            open(desktop);
            const auto remote = desktop.buttons().get("linksscreen_link 0");
            std::shared_ptr<Button> foreign;
            if (name == std::string_view("keypad-conflict"))
                foreign = desktop.buttons().add("dialler.number", {1, 1, 1, 1});
            const auto image = root / "graphics/dialler/nine_h.tif";
            const auto parked = root / "parked-nine.tif";
            if (name == std::string_view("keypad-assets"))
                fs::rename(image, parked);
            click(desktop, "linksscreen_link 1", 10);
            if (name == std::string_view("keypad-assets"))
                fs::rename(parked, image);
            (void)drain(desktop);
            const bool completion = std::string_view(name).starts_with("complete-");
            if (!completion) {
                require(model.connected && model.route == before && desktop.buttons().contains(remote) &&
                            desktop.buttons().get("hud_location")->caption == "234.773.0.666" &&
                            desktop.buttons().get("dialler.number") == foreign,
                        "Rejected/silent quick dial reset the live state or lost the old remote");
                require((name == std::string_view("silent"))
                            ? !desktop.messages().visible() && !desktop.takeError()
                            : desktop.messages().visible() && bool(desktop.takeError()),
                        "Quick failure/suppression fell back");
            } else {
                require(!model.connected && model.route.size() == 1, "Accepted custom quick start did not reset");
                if (name == std::string_view("complete-redial")) {
                    const auto old = desktop.buttons().get("dialler.number");
                    finish(desktop);
                    require(!model.connected && desktop.buttons().get("dialler.number") != old &&
                                desktop.buttons().get("dialler.number"),
                            "Quick redial lost its replacement owner");
                    finish(desktop, 3000);
                    require(model.connected && model.route.back() == "234.773.0.666" && !desktop.takeError(),
                            "Quick redial did not retain the original address");
                } else {
                    expand(desktop, 11);
                    click(desktop, "worldmap " + middle, 12);
                    (void)drain(desktop);
                    const auto edited = model.route;
                    finish(desktop);
                    require(!model.connected && model.route == edited && desktop.buttons().contains(remote) &&
                                desktop.buttons().get("worldmap_largemap") && !desktop.buttons().get("dialler.number"),
                            "Rejected/suppressed completion changed route, page or map mode");
                    require(name == std::string_view("complete-suppress")
                                ? !desktop.messages().visible() && !desktop.takeError()
                                : desktop.messages().visible() && bool(desktop.takeError()),
                            "Completion failure/suppression fell back");
                }
            }
            require(model.savedRoute == saved && snapshot(root / "active") == files,
                    "Quick extension wrote storage/snapshot");
        }
        for (const auto name : {"requires", "address-scope"}) {
            bool rejected = false;
            try {
                auto shared = sharedData(name);
                GameSession session;
                prepare(*shared, session);
                Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
            } catch (const std::exception &) {
                rejected = true;
            }
            require(rejected, "Invalid quick-link feature/start scope was accepted");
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
        const auto seed = model.randomSeed, date = model.date;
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
        click(desktop, "publicserver_continue", now + 1106);
        require(desktop.messages().visible() && model.connected && desktop.buttons().get("publicserver_continue"),
                "Desktop membership silently registered another agent");
        desktop.messages().close();
        click(desktop, "publicserver_cancel", now + 1107);
        desktop.update(now + 2207);
        click(desktop, "publicserver_option0", now + 2208);
        require(bool(desktop.buttons().get("publicserver_message")), "Menu About route failed");
        click(desktop, "worldmap_connect", now + 2209);
        require(!model.connected && desktop.buttons().get("disconnectedscreen_message") &&
                    model.route == std::vector<std::string>{"127.0.0.1"},
                "Normal connected map did not disconnect");
        click(desktop, "disconnectedscreen_click 0 127.0.0.1", now + 2210);
        require(bool(desktop.buttons().get("linksscreen_link 0")), "Disconnect did not return to Links");
        require(model.savedRoute == saved && model.randomSeed == seed && model.date == date &&
                    model.generation == generation && session.revision() == revision &&
                    snapshot(root / "active") == files && !desktop.takeError(),
                "Connection UI changed identity/RNG/storage or reported failure");
    }
    {
        auto shared = sharedData({}, "en-xa");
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
    for (const auto name : {"silent",          "redirect",        "start-after",        "start-wrong",
                            "start-duplicate", "start-budget",    "complete-scope",     "feature",
                            "complete-after",  "complete-wrong",  "complete-duplicate", "complete-budget",
                            "bad-page",        "custom-menu",     "custom-suppress",    "custom-redial",
                            "public-glyph",
                            "dialler-ownership", "public-conflict"}) {
        auto shared = sharedData(name == std::string_view("public-conflict") ? std::string_view{} : name);
        GameSession session;
        const auto middle = prepare(*shared, session);
        auto &model = *session.state();
        const auto saved = model.savedRoute;
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        route(desktop, middle, 203);
        const auto planned = model.route;
        const auto remote = desktop.buttons().get("linksscreen_link 0");
        std::shared_ptr<Button> foreign;
        if (name == std::string_view("public-conflict")) {
            foreign = desktop.buttons().add("publicserver_subtitle", {1, 700, 5, 5});
            foreign->caption = "Preserve";
        }
        click(desktop, "worldmap_connect", 210);
        (void)drain(desktop);
        const bool noStart = name == std::string_view("silent") || name == std::string_view("redirect") ||
                             std::string_view(name).starts_with("start-") ||
                             name == std::string_view("complete-scope") || name == std::string_view("feature");
        if (noStart) {
            require(!desktop.buttons().get("dialler.number") && desktop.buttons().get("worldmap_largemap") &&
                        !model.connected && model.route == planned && desktop.buttons().contains(remote),
                    "Rejected/suppressed dial published state or collapsed map");
            if (name == std::string_view("silent"))
                require(!desktop.messages().visible() && !desktop.takeError(), "Silent provider fell back");
            else if (name == std::string_view("redirect"))
                require(desktop.messages().visible() && !desktop.takeError(), "Redirected provider failed/fell back");
            else
                require(desktop.takeError() && desktop.messages().visible(), "Rejected dial lost explicit failure");
        } else {
            if (name == std::string_view("dialler-ownership"))
                desktop.buttons().remove("dialler.number");
            const auto keypad = desktop.buttons().get("dialler.number");
            for (unsigned i = 0; i < 12; ++i) {
                desktop.update(1001 + i * 110);
                (void)drain(desktop);
                if (!keypad || desktop.buttons().get("dialler.number") != keypad)
                    break;
            }
            if (name == std::string_view("custom-redial")) {
                require(!model.connected && desktop.buttons().get("dialler.number"),
                        "Custom redial was retired by prior completion");
                finish(desktop, 3000);
            }
            if (name == std::string_view("custom-menu") || name == std::string_view("custom-redial"))
                require(model.connected &&
                            desktop.buttons().get(name == std::string_view("custom-menu") ? "publicserver_option0"
                                                                                          : "publicserver_message") &&
                            !desktop.takeError(),
                        "Custom completion did not use the public API");
            else if (name == std::string_view("custom-suppress"))
                require(!model.connected && desktop.buttons().contains(remote) && !desktop.messages().visible() &&
                            !desktop.takeError(),
                        "Suppressed completion fell back");
            else {
                require(!model.connected && model.route == planned && desktop.buttons().contains(remote) &&
                            !desktop.buttons().get("publicserver_message") && desktop.takeError() &&
                            desktop.messages().visible(),
                        "Failed preparation/completion published connection or lost old remote");
                desktop.messages().close();
                desktop.update(10000);
                require(!desktop.takeError() && !desktop.buttons().get("dialler.number"),
                        "Failed owner automatically retried");
                if (foreign)
                    require(desktop.buttons().get("publicserver_subtitle") == foreign && foreign->caption == "Preserve",
                            "Rollback changed a foreign public control");
            }
            require(!desktop.buttons().get("dialler.number"), "Completed/failed widget was retained");
        }
        require(model.savedRoute == saved && snapshot(root / "active") == files,
                "Selected connection changed snapshot/storage");
        frame(desktop);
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
    for (const auto name : {"requires", "start-scope"}) {
        bool rejected = false;
        try {
            auto shared = sharedData(name);
            GameSession session;
            prepare(*shared, session);
            Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        } catch (const std::exception &) {
            rejected = true;
        }
        require(rejected, "Invalid connection declaration/start scope was accepted");
    }
    {
        auto shared = sharedData({});
        ButtonManager controls;
        MessageBox messages(shared->data, controls, shared->assets->fonts, shared->content->catalogs(), "en", 1024,
                            768);
        controls.enableTooltips(shared->data, shared->assets->fonts, "en", 768, true);
        auto sibling = controls.add("onboarding_return", {900, 10, 100, 20});
        sibling->caption = "Foreign";
        const auto title = shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                   body = shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body");
        messages.show(title, body, 0);
        const auto modal = controls.get("msgbox_title");
        {
            PublicServerAbout about(shared->data, shared->content->catalogs(), "en", shared->assets->fonts, false, 0, controls,
                                    messages);
            require(about.buttons.get("onboarding_return") == sibling, "Embedded page replaced foreign Return");
        }
        require(controls.contains(sibling) && controls.get("msgbox_title") == modal,
                "Embedded retirement closed a Desktop-owned dialog");
        {
            PublicServerMembership page(shared->data, shared->content->catalogs(), "en", shared->assets->fonts, false, 0, controls,
                                        messages);
            controls.activate("publicserver_continue");
            require(page.takeRequest() == MembershipDestination::Registration && controls.get("msgbox_title") == modal,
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
