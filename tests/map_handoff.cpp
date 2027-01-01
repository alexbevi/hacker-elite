// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop_arrival_sounds.h"
#include "desktop_input.h"
#include "company_world_fixture.h"
#include "app/desktop.h"
#include "notice_scenario.h"
#include "game/access_codes.h"
#include "game/session_creation.h"
#include "game/session_command.h"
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
        if (variant == "reload")
            args.insert(args.end(), {"--pack", utf8(root / "map-reload"), "--dev-pack", utf8(base)});
        if (variant == "disconnect-reload")
            args.insert(args.end(), {"--pack", utf8(root / "map-handoff-disconnect-reload"), "--dev-pack", utf8(base)});
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (!variant.empty() && variant != "reload" && variant != "disconnect-reload")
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
        auto connection = session.prepareConnection(
            {"127.0.0.1", model.hosts[1].address, model.hosts[2].address}, true, *shared.content);
        session.commitConnection(connection);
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
        for (unsigned test = 0; test < 5; ++test) {
            const bool expanded = test == 2 || test == 3;
            const bool early = test == 1 || test == 2;
            const bool paused = test == 0 || test == 4;
            const bool fallback = test == 4;
            auto shared = sharedData();
            if (fallback)
                shared->locale = "fr";
            GameSession session;
            prepare(*shared, session);
            auto &model = *session.state();
            if (paused)
                model.speed = 0;
            model.savedRoute = {"127.0.0.1", model.hosts[1].address};
            const auto saved = model.savedRoute;
            const auto seed = model.randomSeed;
            const auto date = model.date, speed = model.speed;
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
            require(!desktop.buttons().get("disconnectedscreen_loginslost"), "Empty capture created a lost-login list");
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
            if (!fallback)
                require(message->caption.empty(), "Disconnect caption advanced before its float-rate boundary");
            desktop.update(1063);
            if (!fallback)
                require(message->caption == "C", "Disconnect caption missed its first native character");
            if (!expanded && !fallback) {
                auto shown = frame(desktop);
                bool changed = false;
                for (int y = 120; y < 150; ++y)
                    for (int x = 50; x < 450; ++x) {
                        const auto a = color(blank, x, y), b = color(shown, x, y);
                        changed |= a.r != b.r || a.g != b.g || a.b != b.b;
                    }
                require(changed, "Disconnect caption did not draw any glyph pixels");
            }
            Test::noticeScenario(*renderer, desktop, *shared, session, root, 1063, early ? "early" : "manual");
            if (expanded && !early) cue(desktop);
            require(!desktop.buttons().contains(message) && desktop.takeSoundCommands().empty(),
                    "Acknowledgement retained the notice or emitted an extra cue");
            const auto retained = message->caption;
            desktop.update(50000);
            require(message->caption == retained && !model.connected && model.route.size() == 1 &&
                        model.savedRoute == saved && model.date == date && model.randomSeed == seed &&
                        model.speed == speed && model.generation == generation && session.revision() == revision &&
                        snapshot(root / "active") == files && !desktop.takeError(),
                    "Acknowledgement replayed a caption or changed session identity/RNG/storage");
            frame(desktop);
        }
        for (const auto mode : {"collapse", "invalid"}) {
            auto shared = sharedData("disconnect-map-" + std::string(mode));
            GameSession session;
            prepare(*shared, session);
            Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
            enter(desktop);
            Test::noticeScenario(*renderer, desktop, *shared, session, root, 1000,
                                 std::string("manual-map-") + mode);
        }
        for (const auto variant : {"acknowledgement", "changed", "invalid"}) {
            auto shared = sharedData("disconnect-reload");
            GameSession session;
            prepare(*shared, session);
            Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
            enter(desktop);
            Test::noticeScenario(*renderer, desktop, *shared, session, root, 1000,
                                 std::string("policy-reload-") + variant);
        }
        for (const auto mode : {"keep", "invalid", "links-conflict"}) {
            auto shared = sharedData(mode == std::string_view("links-conflict") ? "notice-map-keep"
                                                                              : "notice-map-" + std::string(mode));
            GameSession session;
            prepare(*shared, session);
            Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
            enter(desktop);
            const auto files = snapshot(root / "active");
            Test::noticeScenario(*renderer, desktop, *shared, session, root, 1000,
                                 std::string("ack-map-") + mode);
            require(snapshot(root / "active") == files, "Acknowledgement wrote the save");
        }
        for (const auto name : {"custom", "routed", "bad-body", "bad-tip", "conflict", "ack-conflict"}) {
            const bool plain = name == std::string_view("conflict") || name == std::string_view("ack-conflict");
            auto shared = sharedData(plain ? std::string{} : "disconnect-" + std::string(name));
            GameSession session;
            prepare(*shared, session);
            auto &model = *session.state();
            model.speed = 0;
            const auto route = model.route, saved = model.savedRoute;
            const auto date = model.date;
            const auto seed = model.randomSeed;
            const auto files = snapshot(root / "active");
            Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
            enter(desktop);
            const auto remote = desktop.buttons().get("linksscreen_link 0");
            const auto map = desktop.buttons().get("worldmap_smallmap");
            const auto foreign = name == std::string_view("conflict")
                ? desktop.buttons().add("disconnectedscreen_subtitle", {1, 700, 5, 5}) : nullptr;
            const auto controls = desktop.buttons().drawing();
            click(desktop, "worldmap_connect", 1000);
            if (name == std::string_view("routed")) {
                require(!model.connected && model.route == std::vector<std::string>{"127.0.0.1"} &&
                            desktop.buttons().contains(map) && !desktop.buttons().contains(remote),
                        "Replacement notice did not publish the manual disconnect");
                Test::noticeScenario(*renderer, desktop, *shared, session, root, 1001, "routed");
            } else if (name == std::string_view("custom") || name == std::string_view("ack-conflict")) {
                const auto message = desktop.buttons().get("disconnectedscreen_message");
                require(!model.connected && model.route.size() == 1 && message && !desktop.takeError(),
                        "Disconnect failed after successful preparation");
                if (name == std::string_view("custom")) {
                    require(desktop.buttons().get("disconnectedscreen_click 0 127.0.0.1")->caption == "Done",
                            "Disconnect translation lost button identity");
                    desktop.update(1501);
                    require(message->caption == "C", "Translation changed fixed reveal duration");
                    desktop.update(2999);
                    require(message->caption == "Caf", "Translated reveal split UTF-8");
                    desktop.update(3001);
                    require(message->caption == "Café", "Disconnect translation fell back");
                }
                const auto sibling = name == std::string_view("ack-conflict")
                    ? desktop.buttons().add("linksscreen_subtitle", {1, 700, 5, 5}) : nullptr;
                click(desktop, "disconnectedscreen_click 0 127.0.0.1", 3002);
                if (sibling) {
                    require(desktop.buttons().contains(message) && desktop.buttons().contains(map) &&
                                desktop.buttons().contains(sibling) && desktop.messages().visible() && desktop.takeError(),
                            "Failed acknowledgement replaced the notice or removed a foreign control");
                } else require(!desktop.buttons().contains(message) && desktop.buttons().get("linksscreen_link 0"),
                               "Translated acknowledgement did not open Links");
            } else {
                require(model.connected && model.route == route && desktop.buttons().contains(remote) &&
                            desktop.buttons().contains(map) && desktop.messages().visible() && desktop.takeError(),
                        "Failed disconnect preparation changed connection or active page");
                desktop.messages().close();
                require(desktop.buttons().drawing().size() == controls.size(), "Disconnect rollback lost controls");
                for (std::size_t i = 0; i < controls.size(); ++i)
                    require(desktop.buttons().drawing()[i].button == controls[i].button,
                            "Disconnect rollback changed control order/identity");
                if (foreign) require(desktop.buttons().contains(foreign), "Disconnect removed a foreign control");
                click(desktop, "worldmap_connect", 1100);
                require(!desktop.takeError() && !desktop.messages().visible(), "Failed disconnect retried");
            }
            require(model.savedRoute == saved && model.date == date && model.randomSeed == seed &&
                        snapshot(root / "active") == files && desktop.takeSoundCommands().empty(),
                    "Disconnect changed unrelated state, storage or audio");
            frame(desktop);
        }

        for (const std::string_view name : {"native", "lost-custom", "bad-lost", "bad-system", "lost-conflict", "lost-ack-conflict"}) {
            const bool custom = name == "lost-custom";
            const bool rejected = name == "bad-lost" || name == "bad-system" || name == "lost-conflict";
            const bool catalog = custom || name == "bad-lost" || name == "bad-system";
            auto shared = sharedData(catalog ? "disconnect-" + std::string(name) : std::string{});
            GameSession session;
            prepare(*shared, session);
            auto &initial = *session.state();
            initial.connected = false;
            initial.route.resize(1);
            Test::addCompanyWorld(initial);
            if (name == "native") shared->developmentPacks = {base, root / "notice"};
            initial.companyWorld->companies[0].administrator = "";
            initial.companyWorld->computers[1].name = "Zulu café";
            if (custom) {
                auto peer = initial.companyWorld->computers[1];
                peer.address = "lost-middle"; peer.name = "Alpha node";
                auto host = *initial.findHost(Test::companyInternal); host.address = peer.address;
                initial.hosts.push_back(std::move(host));
                initial.companyWorld->computers.push_back(std::move(peer));
            }
            session.save(*shared->sessions, *shared->content);
            auto opening = prepareSession(*shared->sessions, *shared->content, initial.profile, {}, {}, nullptr,
                                          shared->resources->reader());
            session.publish(opening, *shared->content);
            auto &model = *session.state();
            model.speed = 0;
            model.rememberCode({Test::companyInternal, userIdAccessCode("admin", "ordinary-private-key")});
            std::vector<std::string> route{"127.0.0.1"};
            if (custom) {
                model.rememberCode({"lost-middle", userIdAccessCode("admin", "ordinary-private-key")});
                route.push_back("lost-middle");
            }
            route.push_back(Test::companyInternal);
            auto connected = session.prepareConnection(route, true, *shared->content);
            session.commitConnection(connected);
            const auto original = encodeSessionRecord(model, *shared->content);
            auto expected = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
            const std::vector<std::string> lost = custom ? std::vector<std::string>{Test::companyInternal, "lost-middle"}
                                                        : std::vector<std::string>{Test::companyInternal};
            require(expected.lostLogins() == lost, "Fixture did not produce actual ordered lost-login outcomes");
            const auto accepted = encodeSessionRecord(*expected.state(), *shared->content);
            const auto files = snapshot(root / "active");
            auto *const computer = model.findComputer(Test::companyInternal);
            Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
            enter(desktop);
            const auto remote = desktop.buttons().get("linksscreen_link 0");
            const auto foreign = name == "lost-conflict"
                ? desktop.buttons().add("disconnectedscreen_loginslost", {1, 700, 5, 5}) : nullptr;
            const auto controls = desktop.buttons().drawing();
            click(desktop, "worldmap_connect", 1000);
            if (rejected) {
                require(encodeSessionRecord(model, *shared->content) == original && desktop.buttons().contains(remote) &&
                            desktop.messages().visible() && desktop.takeError(), "Lost-login failure published world or replaced source page");
                desktop.messages().close();
                require(desktop.buttons().drawing().size() == controls.size(), "Lost-login rollback lost controls");
                for (std::size_t i = 0; i < controls.size(); ++i)
                    require(desktop.buttons().drawing()[i].button == controls[i].button, "Lost-login rollback reordered controls");
                if (foreign) require(desktop.buttons().contains(foreign), "Lost-login rollback removed a foreign control");
            } else {
                const auto list = desktop.buttons().get("disconnectedscreen_loginslost");
                const auto message = desktop.buttons().get("disconnectedscreen_message");
                require(list && list->bounds.x == 50 && list->bounds.y == 180 && list->bounds.w == 400 && list->bounds.h == 200 &&
                            list->caption.empty() && encodeSessionRecord(model, *shared->content) == accepted &&
                            computer == model.findComputer(Test::companyInternal) && !desktop.takeError(),
                        "Lost-login list did not publish with native geometry and the accepted world");
                const auto blank = frame(desktop);
                desktop.update(1100);
                require(!list->caption.empty() && (!custom || message->caption.empty()),
                        "List reveal stopped when the independent main caption was unchanged");
                desktop.update(2999);
                const auto partial = list->caption;
                TextBuffer valid(shared->data, partial);
                desktop.update(3001);
                const std::string text = custom ? "Revoked:\n  * Zulu café\n  * Alpha node\n"
                    : "Your username and password was revoked on these systems:\n\n    - Zulu café\n";
                require(list->caption == text && partial != text && text.starts_with(partial),
                        "Lost-login text/order, translation, UTF-8 or reveal duration changed");
                const auto shown = frame(desktop);
                bool changed = false;
                for (int y = 180; y < 380; ++y)
                    for (int x = 50; x < 450; ++x) {
                        const auto a = color(blank, x, y), b = color(shown, x, y);
                        changed |= a.r != b.r || a.g != b.g || a.b != b.b;
                    }
                require(changed, "Lost-login list did not draw glyph pixels in its native bounds");
                if (name == "native") check(SDL_SaveBMP(shown.get(), utf8(root / "lost-logins.bmp").c_str()));
                const auto sibling = name == "lost-ack-conflict"
                    ? desktop.buttons().add("linksscreen_subtitle", {1, 700, 5, 5}) : nullptr;
                if (name == "native")
                    Test::noticeScenario(*renderer, desktop, *shared, session, root, 3001, "lost");
                else
                    click(desktop, "disconnectedscreen_click 0 127.0.0.1", 3002);
                if (sibling) {
                    require(desktop.buttons().contains(list) && desktop.buttons().contains(sibling) && desktop.messages().visible() &&
                                desktop.takeError() && encodeSessionRecord(model, *shared->content) == accepted,
                            "Failed acknowledgement retired the list or changed its accepted world");
                } else {
                    require(!desktop.buttons().contains(list) && desktop.buttons().get("linksscreen_link 0"),
                            "Acknowledgement retained the lost-login list");
                    desktop.update(50000);
                    require(list->caption == text && encodeSessionRecord(model, *shared->content) == accepted &&
                                !desktop.buttons().get("disconnectedscreen_loginslost"), "Retired lost-login list replayed");
                }
            }
            require(snapshot(root / "active") == files && desktop.takeSoundCommands().empty(),
                    "Lost-login presentation wrote storage or emitted audio");
        }
        check(SDL_RenderPresent(renderer.get()));
        return;
    }
    const auto script = Detail::readFile(root / "expanded_map.lua", maxScriptSourceBytes);
    const auto scenario = [&](std::string_view name, Desktop &desktop, const CatalogLoginData &shared,
                              GameSession &session, std::uint32_t now) {
        using enum ScriptKind;
        using Test::Scenario::Args;
        using Test::Scenario::number;
        Test::Scenario::DesktopInput input{renderer.get(), window.get(), &desktop, now, {}};
        auto host = input.bindings(shared.assets->theme, root, {});
        host.push_back({"silent", {}, Boolean, [&](Args) { return desktop.takeSoundCommands().empty(); }});
        host.push_back({"expect_cue", {String, Integer}, Nil, [&](Args a) -> ScriptValue {
            cue(desktop, std::get<std::string>(a[0]), number(a[1]) / 100.f);
            return {};
        }});
        host.push_back({"hop", {Boolean, Integer}, String, [&](Args a) -> std::string {
            const auto &model = *session.state();
            const auto &route = std::get<bool>(a[0]) ? model.savedRoute : model.route;
            const auto index = static_cast<std::size_t>(number(a[1]));
            return index < route.size() ? route[index] : "";
        }});
        host.push_back({"link", {Integer}, String, [&](Args a) {
            return session.state()->links.at(static_cast<std::size_t>(number(a[0]) - 1));
        }});
        host.push_back({"selection", {}, String, [&](Args) {
            const auto button = desktop.buttons().highlighted();
            return button ? button->id() : std::string{};
        }});
        host.push_back({"animating", {}, Boolean, [&](Args) { return desktop.animating(); }});
        host.push_back({"point", {Integer, Integer, Boolean}, Nil, [&](Args a) -> ScriptValue {
            input.point(number(a[0]), number(a[1]), std::get<bool>(a[2]));
            return {};
        }});
        host.push_back({"speed", {Integer}, Nil, [&](Args a) -> ScriptValue {
            prepareSessionCommand(session, SetSessionSpeed{static_cast<unsigned>(number(a[0]))}).commit(session);
            return {};
        }});
        host.push_back({"offline", {}, Nil, [&](Args) -> ScriptValue {
            auto offline = session.prepareConnection(session.state()->route, false, *shared.content);
            session.commitConnection(offline);
            return {};
        }});
        if (name == "reload_reference_emphasis") {
            host.push_back({"swap_reference_links", {}, Nil, [&](Args) -> ScriptValue {
                auto &model = *session.state();
                model.messages[0].links.swap(model.missions[0].links);
                return {};
            }});
        }
        ScriptProgram suite(std::string(script.begin(), script.end()), "expanded_map.lua", std::move(host));
        std::get<std::monostate>(suite.invoke(name));
    };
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
        scenario("run", desktop, *shared, session, 10002);
        require(session.state()->route == route && session.state()->randomSeed == rng &&
                    snapshot(root / "active") == files,
                "Desktop Load lost saved order or changed RNG/storage");
        require(desktop.buttons().contains(remote), "Remote page did not survive repeated modes");
    }
    for (const std::string_view name : {"reload", "reload_compact", "reload_compact_feedback", "reload_compact_surface",
                                        "reload_compact_projection", "reload_account_poll", "reload_motion",
                                        "reload_order", "reload_marker_order", "reload_route_edit", "reload_zoom",
                                        "reload_layers", "reload_hover", "reload_outline", "reload_labels",
                                        "reload_marker_geometry", "reload_pan", "reload_camera", "reload_surface",
                                        "reload_account_level", "reload_reference_emphasis", "reload_marker_actions",
                                        "reload_marker_ids"}) {
        fs::copy_file(root / "map-reload/original.json", root / "map-reload/manifest.json",
                      fs::copy_options::overwrite_existing);
        auto shared = sharedData("reload");
        GameSession session;
        prepare(*shared, session);
        const bool running = name == "reload_compact" || name == "reload_compact_surface" ||
                             name == "reload_compact_projection";
        session.state()->speed = running ? 1 : 0;
        if (name == "reload_order") {
            auto &model = *session.state();
            model.links.insert(model.links.begin(), {model.hosts.at(3).address, "unavailable"});
            model.links.push_back(model.hosts.at(4).address);
            model.validate(*shared->content);
        }
        if (name == "reload_marker_order")
            session.state()->hosts[2].location = session.state()->hosts[1].location;
        if (name == "reload_hover")
            session.state()->hosts[1].location = {579, 298};
        if (name == "reload_outline" || name == "reload_marker_geometry")
            session.state()->hosts[1].location = {3, 180};
        if (name == "reload_reference_emphasis") {
            auto &model = *session.state();
            for (auto &message : model.messages)
                message.links.clear();
            for (auto &mission : model.missions)
                mission.links.clear();
            model.messages.at(0).links = {model.hosts[1].address};
            model.missions.at(0).links = {model.hosts[2].address};
        }
        if (name == "reload_account_level") {
            auto &model = *session.state();
            const auto address = model.hosts[1].address;
            model.hosts[1].targetable = true;
            auto records = Test::accountRecords({{"level-zero", "zero-key", 0}, {"level-one", "one-key", 1}});
            model.companyWorld = SessionCompanyWorld{{{"Outline", "", "", 0, 0, 0, 0, false}},
                                                     {{address, "Fixture bank", "Outline", {}, 0, true, true,
                                                       std::move(records)}}};
            model.rememberCode({address, userIdAccessCode("level-zero", "zero-key")});
            model.rememberCode({address, userIdAccessCode("level-one", "one-key")});
        }
        const auto files = snapshot(root / "active");
        const auto rng = session.state()->randomSeed;
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        scenario(name, desktop, *shared, session, 0);
        require(snapshot(root / "active") == files && session.state()->randomSeed == rng,
                "Map reload changed storage or gameplay RNG");
    }
    for (const auto name : {"alternate", "rollback", "invalidStyle"}) {
        auto shared = sharedData("alternate");
        GameSession session;
        prepare(*shared, session);
        session.state()->speed = 0;
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        scenario(name, desktop, *shared, session, 0);
    }
    {
        auto shared = sharedData("expanded-invalid");
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        const auto files = snapshot(root / "active");
        const auto compact = desktop.buttons().get("worldmap_smallmap");
        click(desktop, "worldmap_smallmap", 1);
        require(desktop.buttons().contains(compact) && !desktop.buttons().get("worldmap_largemap") &&
                    desktop.messages().visible() && desktop.takeError() && desktop.takeSoundCommands().empty(),
                "Failed map preparation published mode or sound");
        desktop.messages().close();
        click(desktop, "worldmap_smallmap", 2);
        require(!desktop.takeError() && !desktop.messages().visible(), "Failed map navigation retried");
        require(snapshot(root / "active") == files, "Map preparation failure wrote storage");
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
