// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/access_codes.h"
#include "debug/log.h"
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "company_world_fixture.h"
#include "game/game_date.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <array>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr std::string_view secret = "userid-private-key";
std::string_view currentScenario;
void require(bool value, const char *why) {
    if (!value) throw std::runtime_error(std::string(why) + " [" + std::string(currentScenario) + "]");
}
void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
std::string utf8(const fs::path &path) {
    const auto value = path.u8string();
    return {value.begin(), value.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files files(const fs::path &root) {
    Files result;
    for (const auto &entry : fs::directory_iterator(root))
        if (entry.is_regular_file())
            result.emplace(entry.path().filename(),
                           std::pair{Detail::readFile(entry.path(), maxSessionRecordBytes), entry.last_write_time()});
    return result;
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         const fs::path &examples, std::string variant, const fs::path &retail, bool testMachine,
         std::string_view only = {}) {
    const std::string address = testMachine ? "128.185.0.4" : "128.185.0.8";
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Internal Services", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    std::cout << "Renderer: " << SDL_GetCurrentVideoDriver() << "/" << SDL_GetRendererName(renderer.get()) << '\n';
    bool matched = false;
    for (const auto scenario : {"administration", "administration-denied", "administration-custom", "administration-cypher-failure", "administration-menu-failure", "administration-logs-failure", "administration-files-failure",
                                "administration-security", "administration-security-wide",
                                "administration-security-empty", "administration-stale", "rankings", "rankings-bad-caption", "rankings-custom", "default", "logs", "logs-fallback", "logs-entry-failure", "logs-denied", "logs-deleter", "logs-deleter-burst", "logs-deleter-v4", "logs-deleter-fallback", "logs-deleter-proxy", "logs-deleter-bad-caption", "logs-undeleter", "logs-undeleter-burst", "logs-undeleter-proxy", "logs-undeleter-bad-caption", "logs-undeleter-fallback", "logs-undeleter-custom",
                                "logs-modifier", "logs-modifier-custom", "logs-modifier-proxy", "logs-modifier-bad-caption",
                                "logs-modifier-stale",
                                "connection-offline",
                                "connection-private",
                                "connection-bounced",
                                "connection-custom",
                                "connection-error",
                                "connection-view-failure",
                                "custom",
                                "fallback",
                                "translated",
                                "menu-failure",
                                "permission-error",
                                "malformed-code",
                                "admin-code",
                                "multiple-codes",
                                "no-known-code",
                                "form-failure",
                                "map",
                                "welcome-failure",
                                "password",
                                "password-custom",
                                "password-fallback",
                                "password-stale",
                                "password-recreate",
                                "password-unicode",
                                "password-long",
                                "password-window-failure",
                                "password-zorder",
                                "password-translated",
                                "password-trace-direct",
                                "password-trace-bounced",
                                "password-trace-order",
                                "password-trace-pause",
                                "password-trace-fallback",
                                "password-trace-expanded",
                                "password-trace-custom",
                                "password-trace-custom-bounced",
                                "password-trace-view-failure",
                                "tracker-v1",
                                "tracker-v2",
                                "tracker-v3",
                                "tracker-v4",
                                "tracker-fallback",
                                "tracker-custom",
                                "tracker-recreate",
                                "tracker-pause",
                                "tracker-zero-cpu",
                                "tracker-window-failure",
                                "tracker-caption-failure",
                                "tracker-update-failure",
                                "tracker-caught-direct",
                                "tracker-caught-bounced",
                                "tracker-caught-hidden",
                                "tracker-caught-closed",
                                "tracker-caught-zero-cpu",
                                "tracker-caught-custom",
                                "tracker-caught-custom-direct",
                                "tracker-caught-fallback"}) {
        currentScenario = scenario;
        if (!only.empty() && only != scenario) continue;
        const std::string_view caseName(scenario);
        const bool securityPage = caseName.starts_with("administration-security");
        const bool rankings = caseName.starts_with("rankings");
        if (rankings && testMachine) continue;
        const bool administration = std::string_view(scenario).starts_with("administration");
        if (administration && (testMachine || only.empty())) continue;
        const bool logs = std::string_view(scenario).starts_with("logs");
        const bool recovery=std::string_view(scenario).starts_with("logs-undeleter");
        const bool logTask=recovery || std::string_view(scenario).starts_with("logs-deleter");
        const bool logModifier=std::string_view(scenario).starts_with("logs-modifier");
        if (logs && !testMachine) continue;
        const bool password = std::string_view(scenario).starts_with("password");
        const bool connectionCase = std::string_view(scenario).starts_with("connection-");
        if (connectionCase && !testMachine) continue;
        const bool tracker = std::string_view(scenario).starts_with("tracker-");
        const bool caughtTracker = std::string_view(scenario).starts_with("tracker-caught-");
        const float trackerVersion = std::string_view(scenario) == "tracker-v1"   ? 1.f
                                     : std::string_view(scenario) == "tracker-v3" ? 3.f
                                     : std::string_view(scenario) == "tracker-v4" ? 4.f
                                                                                  : 2.f;
        const bool tracing = std::string_view(scenario).starts_with("password-trace-");
        const bool bounced = logTask || logModifier || std::string_view(scenario) == "connection-bounced" || std::string_view(scenario) == "password-trace-bounced" ||
                             std::string_view(scenario) == "password-trace-order" ||
                             std::string_view(scenario) == "password-trace-custom-bounced" ||
                             (tracker && std::string_view(scenario) != "tracker-caught-direct" &&
                              std::string_view(scenario) != "tracker-caught-custom-direct");
        const bool customTrace = std::string_view(scenario) == "password-trace-custom" ||
                                 std::string_view(scenario) == "password-trace-custom-bounced" ||
                                 std::string_view(scenario) == "tracker-custom" ||
                                 std::string_view(scenario) == "tracker-caught-custom" ||
                                 std::string_view(scenario) == "tracker-caught-custom-direct";
        const bool failedTraceView = std::string_view(scenario) == "password-trace-view-failure";
        if ((password || tracker) && !testMachine) continue;
        if (std::string_view(scenario) == "tracker-window-failure" && !retail.empty()) continue;
        if (std::string_view(scenario) == "password-window-failure" && !retail.empty()) continue;
        if (std::string_view(scenario) == "welcome-failure" && !testMachine) continue;
        if (std::string_view(scenario) == "form-failure" && !retail.empty()) continue;
        matched = true;
        const auto home = root / (std::string(scenario) + "-profiles");
        fs::create_directory(home);
        const bool specialPassword =
            std::string_view(scenario) == "password-unicode" || std::string_view(scenario) == "password-long";
        const bool fallback = std::string_view(scenario) == "logs-undeleter-fallback" || std::string_view(scenario) == "logs-deleter-fallback" || std::string_view(scenario) == "logs-fallback" || std::string_view(scenario) == "fallback" || std::string_view(scenario) == "password-fallback" ||
                            std::string_view(scenario) == "password-trace-fallback" ||
                            std::string_view(scenario) == "tracker-fallback" ||
                            std::string_view(scenario) == "tracker-caught-fallback",
                   custom = std::string_view(scenario) == "custom" || std::string_view(scenario) == "password-custom" ||
                            specialPassword;
        std::vector<std::string> args{"test",       "--login",  variant,      utf8(retail.empty() ? root : retail),
                                      utf8(data),   utf8(base), "--profiles", utf8(home),
                                      "--fallback", utf8(font), "--locale",   fallback ? "fr" : "en"};
        if (administration && std::string_view(scenario) != "administration" && std::string_view(scenario) != "administration-denied" && std::string_view(scenario) != "administration-stale" &&
            !securityPage)
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        if (custom && !specialPassword)
            args.insert(args.end(), {"--pack", utf8(examples / "org.example.authentication")});
        if (specialPassword || std::string_view(scenario) == "password-translated")
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        if (password && custom) args.insert(args.end(), {"--pack", utf8(examples / "org.example.password-breaker")});
        if (customTrace) args.insert(args.end(), {"--pack", utf8(root / "password-trace-custom")});
        if (failedTraceView || std::string_view(scenario) == "logs-entry-failure" || std::string_view(scenario) == "logs-denied" || std::string_view(scenario)=="logs-deleter-bad-caption" || std::string_view(scenario)=="logs-undeleter-bad-caption" || std::string_view(scenario)=="logs-undeleter-custom")
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        if (logModifier && (std::string_view(scenario).ends_with("-custom") || std::string_view(scenario).ends_with("-bad-caption")))
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        if (std::string_view(scenario) == "tracker-caption-failure" ||
            std::string_view(scenario) == "tracker-update-failure")
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        if (std::string_view(scenario) == "translated" || std::string_view(scenario) == "menu-failure" ||
            std::string_view(scenario) == "permission-error" || std::string_view(scenario) == "welcome-failure")
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        if (connectionCase && (std::string_view(scenario) == "connection-custom" ||
                               std::string_view(scenario) == "connection-error" ||
                               std::string_view(scenario) == "connection-view-failure"))
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        if (caseName == "rankings-custom") args.insert(args.end(), {"--pack", utf8(examples / "standings")});
        if (caseName == "rankings-bad-caption") args.insert(args.end(), {"--pack", utf8(root / scenario)});
        const bool reloadRankings = retail.empty() && caseName == "rankings";
        const bool reloadMenu = !testMachine && retail.empty() && caseName == "default";
        const bool reloadWelcome = testMachine && retail.empty() && caseName == "default";
        const bool reloadLogin = !testMachine && retail.empty() && caseName == "admin-code";
        const bool reloadSecurity = retail.empty() && caseName == "administration-security";
        const bool reloadLogs = retail.empty() && testMachine && (caseName == "logs" || caseName == "logs-deleter");
        fs::path preview;
        if (reloadLogs) preview = root / "logbook";
        if (reloadSecurity) preview = root / "switches";
        if (reloadLogin) preview = root / "signin";
        if (reloadRankings) preview = root / "podium";
        if (reloadMenu) preview = root / "shortcuts";
        if (reloadWelcome) preview = root / "greeting";
        if (!preview.empty()) args.insert(args.end(), {"--pack", utf8(preview), "--dev-pack", utf8(base)});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        OnboardingProfile profile{{"Agent", std::string(secret)},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot prepare UserID profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(*shared->content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                          SessionRandom(12345));
        state.bootComplete = true;
        state.speed = 1;
        if (logs || tracing || caughtTracker) {
            state.companyWorld = SessionCompanyWorld{{{"Uplink", "", "", 1, 0, 0, 0, false}}, {
                {address, "Uplink Test Machine", "Uplink", {0,30,1,{{4,1}}}, 30, true, true,
                    Test::accountRecords({{"admin","rosebud",1}})}}};
            state.initializedWorld.emplace();
            state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkTest,address);
            std::ranges::find(state.hosts,address,&SessionHost::address)->targetable=false;
            if (tracing || caughtTracker) {
                // The initialized roles also require a canonical store for the tool purchase.
                constexpr auto store = "128.185.0.8";
                state.companyWorld->computers.push_back(
                    {store, "Uplink Internal Services System", "Uplink", {0, 5, 9, {{1, 5}, {2, 5}, {4, 5}}},
                     300, true, true, Test::accountRecords({{profile.registration.name, std::string(secret), 5}})});
                state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkInternal, store);
                std::ranges::find(state.hosts, store, &SessionHost::address)->targetable = false;
            }
        }
        if (administration) {
            state.companyWorld = SessionCompanyWorld{{{"Uplink", "", "", 1, 0, 0, 0, false}}, {
                {address, "Uplink Internal Services System", "Uplink", {0,0,0,{}}, 300, true, true,
                    Test::accountRecords({{"admin","native-admin",1},{"Agent",std::string(secret),5}})}}};
            state.initializedWorld.emplace();
            state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkInternal,address);
            std::ranges::find(state.hosts,address,&SessionHost::address)->targetable=false;
            state.companyWorld->computers.front().logs.emplace();
            auto &devices = state.companyWorld->computers.front().security.systems;
            if (caseName == "administration-security") devices = {{1, 5}, {2, 5}, {4, 5}};
            if (caseName == "administration-security-wide") devices.assign(64, {2, 5});
            require(bool(state.gateway.files.insert({"Decypher",2,1,0,0,1.f,4})), "Cannot prepare installed Decypher");
        }
        if (rankings) {
            state.companyWorld = SessionCompanyWorld{{{"Uplink", "", "", 1, 0, 0, 0, false}}, {
                {address, "Uplink Internal Services", "Uplink", {0, 0, 0, {}}, 30, true, true,
                    Test::accountRecords({{"Agent", std::string(secret), 5}})}}};
            state.initializedWorld.emplace();
            state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkInternal, address);
            std::ranges::find(state.hosts, address, &SessionHost::address)->targetable = false;
            state.population.emplace();
            state.actorWorld.emplace();
            state.actorWorld->order.push_back(PlayerActor{});
            state.npcWorld.emplace();
            state.npcWorld->playerStatus = 2;
            for (unsigned index = 0; index < 11; ++index) {
                const auto id = state.population->nextPersonId++;
                const std::string name = "Real name " + std::string(1, static_cast<char>('A' + index));
                SessionPerson person{id, name, address, address, address, 30, 0, 0, false,
                                     SessionAgentFacts{std::string("Handle ") + static_cast<char>('A' + index)}};
                person.ratings.uplink = 3;
                person.ratings.uplinkScore = -5;
                state.population->people.push_back(std::move(person));
                state.actorWorld->order.push_back(PersonActor{id});
                state.npcWorld->people.push_back({id, index == 10 ? 1 : index == 9 ? 2 : 7, {}, {}, {}});
            }
            require(state.mail.has_value(), "Rankings fixture has no saved Player score");
            state.mail->uplinkScore = -10;
            state.uplinkRating = 1;
            state.randomSeed = SessionRandom::fromLinuxSeed(12345).state();
        }
        if (logTask) {
            require(bool(state.gateway.files.insert({recovery ? "Log_UnDeleter" : "Log_Deleter",2,1,0,0,std::string_view(scenario)=="logs-deleter-v4" ? 4.f : 1.f,3})),
                "Cannot prepare installed Log Deleter");
            if (logTask && std::string_view(scenario).ends_with("-proxy"))
                state.companyWorld->computers.front().security.systems.push_back({1,1,true,false});
        }
        if (logModifier) {
            require(bool(state.gateway.files.insert({"Log_Modifier",2,1,0,0,1.f,3})),
                    "Cannot prepare installed Log Modifier");
            if (std::string_view(scenario).ends_with("-proxy"))
                state.companyWorld->computers.front().security.systems.push_back({1,1,true,false});
        }
        if (connectionCase) {
            state.companyWorld = Test::companyFacts();
            auto &world = *state.companyWorld;
            world.companies[0].publicHost = world.computers[0].address = "128.185.0.8";
            auto &target = world.computers[1];
            target.address = address;
            target.externallyOpen = false;
            target.running = std::string_view(scenario) != "connection-offline" &&
                std::string_view(scenario) != "connection-custom" &&
                std::string_view(scenario) != "connection-view-failure";
            for (auto &host : state.hosts)
                if (host.address == address || host.address == "128.185.0.8") host.targetable = true;
        }
        if (testMachine &&
            (std::string_view(scenario) == "translated" || std::string_view(scenario) == "malformed-code" ||
             std::string_view(scenario) == "admin-code" || std::string_view(scenario) == "multiple-codes"))
            state.codes.push_back({address, "CODE:'rosebud'"});
        for (auto &code : state.codes)
            if (code.address == address) {
                if (std::string_view(scenario) == "malformed-code") code.value = "unparseable 'one' quote'";
                if (std::string_view(scenario) == "admin-code" && !testMachine) code.value = "CODE:'administrator'";
            }
        if (std::string_view(scenario) == "no-known-code")
            std::erase_if(state.codes, [&](const auto &code) { return code.address == address; });
        if (std::string_view(scenario) == "multiple-codes")
            state.rememberCode({address,userIdAccessCode("other-account","wrong-code")});
        const bool hasKnownCode =
            std::ranges::any_of(state.codes, [&](const auto &code) { return code.address == address; });
        shared->sessions->save(state, *shared->content);
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        if (logs) require(!session.remoteComputerLogs(),"Disconnected session exposed a computer log snapshot");
        if (password || tracker) {
            if (std::string_view(scenario) == "password-unicode") session.state()->gateway.cpus = {10};
            auto connection = session.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, *shared->content);
            session.commitConnection(connection);
            auto login = session.prepareAuthentication("Agent", secret);
            require(bool(login), "Password test market login failed");
            session.commitAuthentication(*login);
            auto purchase = session.prepareSoftwarePurchase(tracker ? "trace-tracker" : "password-breaker",
                                                            tracker ? trackerVersion : 1, *shared->content);
            require(purchase.outcome() == SoftwarePurchaseOutcome::Purchased, "Password test purchase failed");
            session.commitSoftwarePurchase(purchase, *shared->content);
            if (caughtTracker && !bounced) {
                auto breaker = session.prepareSoftwarePurchase("password-breaker", 1, *shared->content);
                require(breaker.outcome() == SoftwarePurchaseOutcome::Purchased, "Direct-attempt tool purchase failed");
                session.commitSoftwarePurchase(breaker, *shared->content);
            }
            auto disconnect = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
            session.commitConnection(disconnect);
            session.save(*shared->sessions, *shared->content);
        }
        const auto saved = files(home);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        std::uint32_t now = 1000;
        const auto click = [&](std::string_view id) {
            const auto button = desktop.buttons().get(id);
            if (!button)
                throw std::runtime_error("Missing UserID control: " + std::string(id) + " [" +
                                         std::string(currentScenario) + "]");
            float x, y;
            check(
                SDL_RenderCoordinatesToWindow(renderer.get(), button->bounds.x + 1.f, button->bounds.y + 1.f, &x, &y));
            SDL_Event event{};
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.windowID = SDL_GetWindowID(window.get());
            event.motion.x = x;
            event.motion.y = y;
            desktop.event(event, ++now);
            event = {};
            event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
            event.button.windowID = SDL_GetWindowID(window.get());
            event.button.button = SDL_BUTTON_LEFT;
            event.button.x = x;
            event.button.y = y;
            desktop.event(event, ++now);
            event.type = SDL_EVENT_MOUSE_BUTTON_UP;
            desktop.event(event, ++now);
        };
        const auto key = [&](SDL_Keycode value) {
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.windowID = SDL_GetWindowID(window.get());
            event.key.key = value;
            desktop.event(event, ++now);
        };
        const auto reload = [&](const char *manifest) {
            fs::copy_file(preview / manifest, preview / "manifest.json", fs::copy_options::overwrite_existing);
            key(SDLK_F5);
        };
        const auto type = [&](std::string_view value) {
            const std::string text(value);
            SDL_Event event{};
            event.type = SDL_EVENT_TEXT_INPUT;
            event.text.windowID = SDL_GetWindowID(window.get());
            event.text.text = text.c_str();
            desktop.event(event, ++now);
        };
        const auto frame = [&] {
            desktop.draw();
            check(SDL_RenderPresent(renderer.get()));
        };
        click("okbutton 0 0 127.0.0.1");
        desktop.update(now += 1000);
        const auto link = std::ranges::find(session.state()->links, address);
        require(link != session.state()->links.end(), "Internal Services is not a real saved link");
        const auto userIdImage = root / "graphics/userid.tif", parkedImage = root / "parked-userid.tif";
        if (std::string_view(scenario) == "form-failure") fs::rename(userIdImage, parkedImage);
        if (std::string_view(scenario) == "map" || bounced) {
            click("worldmap_smallmap");
            desktop.update(now += 1000);
            if (caughtTracker) {
                click("worldmap 458.615.48.651");
                click("worldmap 234.773.0.666");
            }
            if (testMachine) click("worldmap 128.185.0.8");
            click("worldmap " + address);
            click("worldmap_connect");
        } else click("linksscreen_link " + std::to_string(link - session.state()->links.begin()));
        for (unsigned i = 0; i < 15 && desktop.buttons().get("dialler.number"); ++i) {
            desktop.update(now += 110);
            (void)desktop.takeSoundCommands();
        }
        if (connectionCase) {
            const auto name = std::string_view(scenario);
            if (name == "connection-bounced" || name == "connection-custom") {
                require(session.state()->connected && desktop.buttons().get("useridscreen_name") &&
                            !session.remotePrincipal() && !desktop.messages().visible(),
                        "Selected connection policy or trusted preceding hop was ignored");
                require(session.state()->route.size() == (name == "connection-bounced" ? 3u : 2u),
                        "Allowed connection changed its requested route");
            } else if (name == "connection-error" || name == "connection-view-failure") {
                require(!session.state()->connected && !session.remotePrincipal() && desktop.messages().visible() &&
                            desktop.buttons().get("linksscreen_link 0") && !desktop.buttons().get("messagescreen_message"),
                        "Failed connection preparation discarded the preceding page or published its result");
            } else {
                require(!session.state()->connected && session.state()->route == std::vector<std::string>{"127.0.0.1"} &&
                            !session.remotePrincipal() && !session.security() && !desktop.messages().visible(),
                        "Rejected connection retained its route, access or security binding");
                const auto title = desktop.buttons().get("messagescreen_maintitle");
                require(title && title->caption == (name == "connection-offline" ? "Error 404" : "Failed to establish connection"),
                        "Rejected connection used the wrong native error screen");
                desktop.update(now += 2000);
                const auto body = desktop.buttons().get("messagescreen_message");
                require(body && !body->caption.empty() && desktop.buttons().get("messagescreen_click 0 127.0.0.1"),
                        "Connection error caption or native close control is missing");
                frame();
                auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                    SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
                check(bool(pixels));
                check(SDL_SaveBMP(pixels.get(), utf8(root / (std::string(scenario) + ".bmp")).c_str()));
                if (name == "connection-offline") key(SDLK_RETURN);
                else click("messagescreen_click 0 127.0.0.1");
                require(desktop.buttons().get("linksscreen_link 0") && !desktop.buttons().get("messagescreen_message"),
                        "Connection error failed to return to gateway links");
            }
            require(files(home) == saved, "Connection check wrote a save");
            if (name != "connection-error" && name != "connection-view-failure")
                require(!desktop.takeError(), "Connection check retained an unexpected error");
            frame();
            continue;
        }
        if (std::string_view(scenario) == "form-failure" && !testMachine) {
            fs::rename(parkedImage, userIdImage);
            require(!session.state()->connected && !session.remotePrincipal() && desktop.messages().visible() &&
                        desktop.buttons().get("linksscreen_link 0") && !desktop.buttons().get("useridscreen_name") &&
                        files(home) == saved,
                    "Missing UserID art published a connection or replaced the old page");
            continue;
        }
        if (std::string_view(scenario) == "welcome-failure") {
            require(!session.state()->connected && !session.remotePrincipal() && desktop.messages().visible() &&
                        desktop.buttons().get("linksscreen_link 0") && !desktop.buttons().get("messagescreen_message"),
                    "Failed welcome preparation published the connection or a "
                    "partial page");
            require(files(home) == saved, "Failed welcome preparation wrote a profile");
            continue;
        }
        if (testMachine) {
            require(session.state()->connected && session.state()->route.back() == address &&
                        !session.remotePrincipal() && desktop.buttons().get("messagescreen_click 1 128.185.0.4") &&
                        !desktop.buttons().get("useridscreen_name"),
                    "Test connection bypassed its native welcome page");
            if (std::string_view(scenario) == "map" || bounced)
                require(session.state()->route ==
                            (caughtTracker ? std::vector<std::string>{"127.0.0.1", "458.615.48.651", "234.773.0.666",
                                                                      "128.185.0.8", address}
                                           : std::vector<std::string>{"127.0.0.1", "128.185.0.8", address}),
                        "Test-machine connection discarded the chosen bounce route");
            desktop.update(now += 1000);
            const auto prefix = desktop.buttons().get("messagescreen_message")->caption;
            require(!prefix.empty(), "Test welcome did not reveal a caption");
            desktop.draw();
            if (std::string_view(scenario) == "default" || custom || fallback) {
                auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                    SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
                check(bool(pixels));
                const auto bounds = desktop.buttons().get("messagescreen_click 1 128.185.0.4")->bounds;
                const auto a = shared->assets->theme.color("ButtonNormalA").rgb();
                const auto b = shared->assets->theme.color("ButtonNormalB").rgb();
                for (const int x : {bounds.x + 2, bounds.x + bounds.w - 3}) {
                    Uint8 red, green, blue, alpha;
                    check(SDL_ReadSurfacePixel(pixels.get(), x * pixels->w / 1024,
                                               (bounds.y + 2) * pixels->h / 768, &red, &green, &blue, &alpha));
                    require(red >= std::min(a.r, b.r) && red <= std::max(a.r, b.r) &&
                                green >= std::min(a.g, b.g) && green <= std::max(a.g, b.g) &&
                                blue >= std::min(a.b, b.b) && blue <= std::max(a.b, b.b),
                            "Welcome message clipped the Start button background");
                }
            }
            check(SDL_RenderPresent(renderer.get()));
            if (std::string_view(scenario) == "no-known-code") key(SDLK_RETURN);
            else if (reloadWelcome) {
                const auto body = desktop.buttons().get("messagescreen_message");
                const auto world = encodeSessionRecord(*session.state(), *shared->content);
                reload("replacement.json");
                const auto skip = desktop.buttons().get("skip");
                require(skip && !desktop.buttons().contains(body), "Welcome reload left the old reveal active");
                key(SDLK_RETURN);
                require(desktop.buttons().contains(skip) && !desktop.messages().visible(),
                        "Default Return bypassed the selected welcome");
                click("skip");
                require(desktop.takeError().value_or("").find("Invalid remote view action") != std::string::npos &&
                            desktop.messages().visible() && desktop.buttons().contains(skip) && !session.remotePrincipal(),
                        "Welcome could select services without login");
                click("msgbox_close");
                reload("invalid.json");
                require(desktop.takeError().value_or("").find("Rejected layout") != std::string::npos &&
                            desktop.messages().visible() && !desktop.buttons().get("partial") && desktop.buttons().contains(skip),
                        "Failed welcome replacement displaced the accepted controls");
                click("msgbox_close");
                require(files(home) == saved && encodeSessionRecord(*session.state(), *shared->content) == world,
                        "Welcome preview changed the world or storage");
                key(SDLK_ESCAPE);
            } else {
                const auto body = desktop.buttons().get("messagescreen_message");
                const auto full = shared->content->catalogs()
                                      .lookup(shared->locale, "hacker-elite:remote.test.welcome.body").message.text;
                desktop.update(now += 999);
                require(body->caption.size() > prefix.size() && body->caption != full,
                        "Test welcome reveal stalled or finished before two seconds");
                desktop.update(++now);
                require(body->caption == full, "Test welcome reveal did not finish at two seconds");
                click("messagescreen_click 1 128.185.0.4");
            }
            if (std::string_view(scenario) == "form-failure") {
                fs::rename(parkedImage, userIdImage);
                require(session.state()->connected && !session.remotePrincipal() && desktop.messages().visible() &&
                            desktop.buttons().get("messagescreen_message") &&
                            !desktop.buttons().get("useridscreen_name"),
                        "Failed test form preparation replaced the welcome page or "
                        "published access");
                click("msgbox_close");
                (void)desktop.takeError();
                click("messagescreen_click 1 128.185.0.4");
            }
        }
        require(session.state()->connected && session.state()->route.back() == address && !session.remotePrincipal() &&
                    desktop.buttons().get("useridscreen_name") && desktop.buttons().get("useridscreen_code") &&
                    !desktop.messages().visible(),
                "Real connection did not reach the unauthenticated UserID gate");
        require(desktop.buttons().get("useridscreen_name")->caption.empty() &&
                    desktop.buttons().get("useridscreen_code")->caption.empty(),
                "UserID fields were not initially empty");
        if (reloadLogin) {
            const auto world = encodeSessionRecord(*session.state(), *shared->content);
            click("useridscreen_code 0");
            desktop.update(now += 100);
            reload("replacement.json");
            const auto account = desktop.buttons().get("account");
            require(account && !desktop.buttons().get("useridscreen_code"), "UserID replacement retained old fields");
            desktop.update(now += 1000);
            require(account->caption.empty(), "Retired prefill wrote the new form");
            click("recall");
            desktop.update(now += 49);
            require(account->caption == "gues", "Shortcut ignored the selected pace");
            desktop.update(now += 81);
            require(account->caption == "guest" && desktop.buttons().get("pin")->caption == "administrator" &&
                        !session.remotePrincipal(), "Custom prefill changed the credential source or submitted it");
            reload("invalid.json");
            require(desktop.takeError().value_or("").find("Rejected layout") != std::string::npos &&
                        desktop.messages().visible() && desktop.buttons().contains(account) && !desktop.buttons().get("partial"),
                    "Rejected login layout replaced the live form");
            click("msgbox_close");
            key(SDLK_RETURN);
            require(!session.remotePrincipal() && !desktop.buttons().get("notice")->caption.empty(),
                    "Return missed the replacement's submit control or denial feedback");
            click("bypass");
            require(desktop.takeError().value_or("").find("Invalid UserID command") != std::string::npos &&
                        desktop.messages().visible() && desktop.buttons().contains(account) && !session.remotePrincipal(),
                    "Login replacement opened a service without a grant");
            click("msgbox_close");
            reload("original.json");
            require(!desktop.buttons().contains(account) && desktop.buttons().get("useridscreen_name") &&
                        files(home) == saved && encodeSessionRecord(*session.state(), *shared->content) == world,
                    "UserID reload changed the session or failed to restore the original form");
        }
        if (logs) require(!session.remoteComputerLogs(),"Unauthenticated connection exposed computer logs");
        if (administration) {
            const auto capture = [&](const char *name) {
                desktop.draw();
                auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                    SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
                check(bool(pixels)); check(SDL_SaveBMP(pixels.get(), utf8(root / name).c_str()));
            };
            const auto get = [&](std::string_view id) { return desktop.buttons().get(id); };
            click("useridscreen_name"); type(std::string_view(scenario)=="administration-denied" ? "Agent" : "admin");
            key(SDLK_TAB); type(std::string_view(scenario)=="administration-denied" ? secret : "native-admin");
            click("useridscreen_proceed"); desktop.update(now+=2200);
            const std::string entry = "menuscreentext 7 13 " + address;
            require(session.remotePrincipal() && get(entry), "Uplink login did not publish its main menu");
            const auto loginWorld = encodeSessionRecord(*session.state(), *shared->content);
            click(entry);
            if (std::string_view(scenario)=="administration-denied") {
                require(get(entry) && !desktop.currentCypher() && !desktop.messages().visible(), "Member entered administration cypher");
                continue;
            }
            if (std::string_view(scenario)=="administration-cypher-failure") {
                require(get(entry) && !desktop.currentCypher() && desktop.messages().visible() &&
                    encodeSessionRecord(*session.state(), *shared->content)==loginWorld,
                    "Failed cypher preflight retired the main menu or changed state");
                continue;
            }
            auto *grid = desktop.currentCypher();
            require(grid && grid->unlocked()==420 && get("cypherscreen_proceed") && !get(entry) &&
                get("cypherscreen_maintitle")->caption=="Uplink" &&
                get("cypherscreen_subtitle")->caption=="Enter Elliptic-Curve encryption cypher",
                "Administration cypher geometry/captions/initial cells differ");
            if (std::string_view(scenario)=="administration") capture("uplink-cypher.bmp");
            click("cypherscreen_proceed");
            require(desktop.currentCypher()==grid && session.remotePrincipal()->name=="admin", "Early Proceed bypassed unlocked cells");
            if (std::string_view(scenario)=="administration-stale") {
                auto same=session.prepareAuthentication("admin","native-admin"); session.commitAuthentication(*same);
                desktop.buttons().activate("cypherscreen_proceed");
                require(session.remotePrincipal()->name=="admin", "Equal-principal reauthentication revived a stale cypher");
                continue;
            }
            if (std::string_view(scenario)=="administration") {
                click("hud_software"); desktop.update(now+=500); click("hud_swmenu 4"); desktop.update(now+=250);
                std::string launcher;
                for (const auto &row : desktop.buttons().drawing())
                    if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with("Decypher")) launcher=row.button->id();
                require(!launcher.empty(), "Installed Decypher missing from launcher"); click(launcher);
                const auto task=session.tasks()->first("Decypher"); require(bool(task), "Decypher did not launch");
                click("decypher_border " + std::to_string(task.instance)); click("cypherscreen_cypher");
                require(session.decypher(task) && session.decypher(task)->phase==DecypherPhase::Work, "Administration grid rejected Decypher");
                for (unsigned i=0; i<3000 && grid->unlocked(); ++i) desktop.update(now+=1000);
                require(grid->unlocked()==0, "Live Decypher did not lock the administration grid");
            } else grid->lockCypher(std::string_view(scenario)=="administration-custom" ? 403 : 420);
            const auto beforeProceed=encodeSessionRecord(*session.state(),*shared->content);
            click("cypherscreen_proceed");
            if (std::string_view(scenario)=="administration-menu-failure") {
                require(desktop.currentCypher()==grid && desktop.messages().visible() && session.remotePrincipal()->name=="admin" &&
                    encodeSessionRecord(*session.state(),*shared->content)==beforeProceed,
                    "Failed administration menu preflight published grant or replaced cypher");
                continue;
            }
            desktop.update(now+=1200);
            const std::string logsId="menuscreentext 2 10 " + address, exitId="menuscreentext 3 1 " + address;
            require(!desktop.currentCypher() && session.remotePrincipal()->name==(std::string_view(scenario)=="administration-custom" ? "Lua Admin" : "Admin") &&
                get("menuscreentext 0 14 "+address)->caption=="Access fileserver" &&
                get("menuscreentext 1 9 "+address)->caption=="Access security" && get(logsId)->caption=="Access logs" &&
                get(exitId)->caption=="Main Menu" && encodeSessionRecord(*session.state(),*shared->content)==beforeProceed,
                "Administration menu lost native row/page/caption order, full grant or no-write Proceed");
            if (std::string_view(scenario)=="administration") capture("uplink-administration.bmp");
            if (securityPage) {
                const std::string securityId = "menuscreentext 1 9 " + address;
                const auto principal = *session.remotePrincipal();
                const auto epoch = session.remoteAccessEpoch();
                const auto before = *session.state();
                click(securityId);
                require(get("securityscreen_close") && !get(securityId) && session.state()->sameWorld(before),
                        "Uplink Admin Security did not open read-only under its current grant");
                if (caseName == "administration-security-empty") {
                    require(get("securityscreen_none") && !get("securityscreen_systemstatus 0"),
                            "Empty security page fabricated a device");
                    key(SDLK_ESCAPE);
                    require(get(securityId) && *session.remotePrincipal() == principal, "Empty page lost Admin");
                    continue;
                }
                if (caseName == "administration-security-wide") {
                    const auto last = get("securityscreen_systemstatus 63");
                    require(last && last->bounds.x == 641 && last->bounds.y == 599 &&
                                get("securityscreen_close")->bounds.y == 686, "Full device layout lost the last column");
                    click(last->id());
                    require(last->caption == "Disabled" && !session.securityComputer()->systems.back().enabled &&
                                session.securityComputer()->systems.front().enabled, "Last status changed another slot");
                    auto login = session.prepareAuthentication("admin", "native-admin");
                    require(bool(login), "Cannot replace Security grant");
                    session.commitAuthentication(*login);
                    desktop.buttons().activate(last->id());
                    require(last->caption == "Disabled" && !session.securityComputer()->systems.back().enabled &&
                                !desktop.messages().visible(), "Stale Security callback survived a grant change");
                    continue;
                }
                constexpr std::array systems{"Proxy", "Firewall", "Monitor"};
                for (std::size_t i = 0; i < systems.size(); ++i) {
                    const auto suffix = " " + std::to_string(i);
                    const auto name = get("securityscreen_systemtitle" + suffix);
                    const auto level = get("securityscreen_systemlevel" + suffix);
                    const auto status = get("securityscreen_systemstatus" + suffix);
                    require(name && level && status && name->caption == systems[i] && level->caption == "level 5" &&
                                status->caption == "Enabled",
                            "Uplink Admin Security lost device order, level or enabled state");
                }
                click("securityscreen_systemstatus 1");
                require(desktop.messages().visible() && session.state()->sameWorld(before) &&
                            get("securityscreen_systemstatus 1")->caption == "Enabled",
                        "Running Proxy failed to block the Uplink Security click");
                desktop.messages().close();
                if (reloadSecurity) {
                    reload("replacement.json");
                    const auto control = get("switch");
                    require(control && !get("securityscreen_close"), "Security replacement retained old controls");
                    click("switch");
                    require(desktop.messages().visible() && session.state()->sameWorld(before),
                            "Replacement ignored the Proxy denial");
                    desktop.messages().close();
                    reload("invalid.json");
                    require(desktop.takeError().value_or("").find("Rejected layout") != std::string::npos &&
                                get("switch") == control && !get("partial"), "Rejected security layout leaked controls");
                    desktop.messages().close();
                    key(SDLK_ESCAPE);
                    require(get("switch") == control, "Default Escape overrode the selected Security view");
                    key(SDLK_RETURN);
                } else key(SDLK_ESCAPE);
                require(get(securityId) && !get("securityscreen_close") && *session.remotePrincipal() == principal &&
                            session.remoteAccessEpoch() == epoch,
                        "Uplink Security Escape replaced the committed Admin grant");
                const std::array<std::size_t, 1> proxy{0};
                auto disable = session.prepareSystemDisable({proxy});
                session.commitSecurity(disable);
                desktop.update(now += 1200);
                click(securityId);
                if (reloadSecurity) {
                    const auto control = get("switch");
                    require(control && control->caption == "Enabled", "Reentry lost the selected Security view");
                    const auto snapshot = *session.state();
                    const auto attempt = [&](const char *id, std::string_view reason) {
                        click(id);
                        require(desktop.takeError().value_or("").find(reason) != std::string::npos &&
                                    desktop.messages().visible() && get("switch") == control &&
                                    control->caption == "Enabled" && session.state()->sameWorld(snapshot) &&
                                    session.securityComputer()->systems[1].enabled && session.remoteAccessEpoch() == epoch,
                                "Invalid Security action changed the view, device, grant or world");
                        desktop.messages().close();
                    };
                    attempt("files", "Invalid remote view action");
                    attempt("missing", "Invalid security device index");
                    attempt("switch", "Rejected status update");
                    reload("original.json");
                }
                require(get("securityscreen_systemstatus 0") &&
                            get("securityscreen_systemstatus 0")->caption == "Disabled",
                        "Reopened Uplink Security omitted the simulated Proxy change");
                auto expected = *session.state();
                expected.companyWorld->computers.front().security.systems[1].enabled = false;
                click("securityscreen_systemstatus 1");
                require(!desktop.messages().visible() && session.state()->sameWorld(expected) &&
                            get("securityscreen_systemstatus 1")->caption == "Disabled" &&
                            get("securityscreen_systemstatus 2")->caption == "Enabled",
                        "Uplink Security changed fields beyond the selected Firewall or missed its status update");
                click("securityscreen_close");
                require(get(securityId) && !get("securityscreen_close") && *session.remotePrincipal() == principal &&
                            session.remoteAccessEpoch() == epoch && files(home) == saved,
                        "Uplink Security Close replaced the Admin grant or saved changes implicitly");
                continue;
            }
            if (caseName == "administration" || caseName == "administration-files-failure") {
                const std::string filesId = "menuscreentext 0 14 " + address;
                const std::string closeFiles = "fileserverscreen_click 2 " + address;
                const auto savedMenu = get(filesId);
                const auto principal = *session.remotePrincipal();
                const auto epoch = session.remoteAccessEpoch();
                const auto &host = *session.state()->findHost(address);
                require(host.files && host.files->memory().size() == 100 &&
                            host.files->atMemory(0) && host.files->atMemory(0)->data.title == "Uplink_Agent_List",
                        "Selected initialization did not supply the Internal Services bank");
                const auto remoteBank = *host.files;
                const auto logs = [&]() -> const AccessLogBank & { return *session.state()->findComputer(address)->logs; };
                const auto originalLogs = logs();
                const auto beforeFiles = encodeSessionRecord(*session.state(), *shared->content);
                click(filesId);
                if (caseName == "administration-files-failure") {
                    require(get(filesId) == savedMenu && !get(closeFiles) && desktop.messages().visible() &&
                                encodeSessionRecord(*session.state(), *shared->content) == beforeFiles,
                            "Failed file page preflight changed menu, files or logs");
                    continue;
                }
                require(get(closeFiles) && !get(filesId) &&
                            get("fileserverscreen_file 0")->caption.starts_with("Uplink_Agent_List") &&
                            logs().entries().size() == originalLogs.entries().size() + 1 &&
                            logs().entries().back().visible->data[0] == "Accessed fileserver",
                        "Administration did not open the selected server or append its entry log");
                key(SDLK_ESCAPE);
                require(get(filesId) && !get(closeFiles) && *session.remotePrincipal() == principal &&
                            session.remoteAccessEpoch() == epoch, "File Server Escape replaced the administrator grant");
                desktop.update(now += 1200);
                click(filesId);
                const auto launch = [&](std::string_view category, std::string_view title) {
                    click("hud_software"); desktop.update(now += 1000);
                    click(category); desktop.update(now += 1000);
                    for (const auto &row : desktop.buttons().drawing())
                        if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with(title)) {
                            click(row.button->id());
                            return;
                        }
                    throw std::runtime_error("Installed software missing from launcher");
                };
                launch("hud_swmenu 1", "File_Copier");
                const auto copy = session.tasks()->first("File_Copier");
                require(bool(copy), "File Copier did not launch");
                const auto suffix = std::to_string(copy.instance);
                click("filecopier_progress " + suffix);
                const auto rowLogs = logs().entries().size();
                click("fileserverscreen_file 0");
                require(logs().entries().size() == rowLogs + 1 &&
                            logs().entries().back().visible->data[0].value_or("").find("Uplink_Agent_List") != std::string::npos,
                        "Agent List selection omitted its scoped row log");
                for (unsigned i = 0; i < 200 && session.fileCopier(copy) &&
                         session.fileCopier(copy)->phase != FileCopierPhase::Destination; ++i)
                    desktop.update(now += 110);
                require(session.fileCopier(copy) && session.fileCopier(copy)->phase == FileCopierPhase::Destination,
                        "Agent List download did not complete");
                click("hud_memory");
                const auto &gateway = session.state()->gateway.files;
                const auto slot = gateway.findPlacement(remoteBank.atMemory(0)->data);
                require(slot.has_value(), "Gateway has no free slot for Agent List");
                click("memory_block " + std::to_string(*slot));
                const auto *local = gateway.atMemory(*slot);
                require(local && local->data == remoteBank.atMemory(0)->data &&
                            session.state()->findHost(address)->files == remoteBank,
                        "File Copier changed the source or lost executable metadata");
                click("filecopier_close " + suffix);
                launch("hud_swmenu 10", "Uplink_Agent_List");
                const auto directory = session.tasks()->first("Uplink_Agent_List");
                require(directory && get("agent_directory_title " + std::to_string(directory.instance)),
                        "Copied executable did not launch Agent Directory");
                click("agent_directory_close " + std::to_string(directory.instance));
                click(closeFiles);
                require(get(filesId) && !get(closeFiles) && *session.remotePrincipal() == principal &&
                            session.remoteAccessEpoch() == epoch && files(home) == saved,
                        "File Server Close changed the administrator grant or saved implicitly");
                desktop.update(now += 1200);
            }
            click(logsId);
            if (std::string_view(scenario)=="administration-logs-failure") {
                require(get(logsId) && !get("logscreen_close") && desktop.messages().visible(), "Failed Logs preflight replaced administration");
                continue;
            }
            require(get("logscreen_close") && !get(logsId) && session.remoteComputerLogs(), "Administration did not open scoped computer Logs");
            if (std::string_view(scenario)=="administration") capture("uplink-logs.bmp");
            key(SDLK_ESCAPE); require(get(logsId) && !get("logscreen_close"), "Logs Escape did not return to administration");
            desktop.update(now+=1200); click(logsId); click("logscreen_close");
            require(get(logsId) && session.remotePrincipal(), "Logs Close lost administration access");
            desktop.update(now+=1200); click(exitId); desktop.update(now+=2200); click(entry);
            require(desktop.currentCypher() && desktop.currentCypher()->unlocked()==420, "Main Menu retained a completed cypher view");
            click("worldmap_connect");
            require(!desktop.currentCypher() && !session.remotePrincipal() && !session.state()->connected && files(home)==saved,
                "Disconnect retained cypher/access or navigation saved implicitly");
            require(!desktop.takeError(), "Administration journey retained a controller error");
            continue;
        }
        if (tracker) {
            const auto seed = session.state()->randomSeed;
            const auto beforeLaunch = encodeSessionRecord(*session.state(), *shared->content);
            const auto launch = [&] {
                click("hud_software");
                desktop.update(now += 500);
                click("hud_swmenu 3");
                desktop.update(now += 250);
                click("hud_software 0");
            };
            if (std::string_view(scenario) == "tracker-window-failure" ||
                std::string_view(scenario) == "tracker-caption-failure") {
                const auto path = root / "graphics/software/audioon.tif", parked = root / "parked-audioon.tif";
                if (std::string_view(scenario) == "tracker-window-failure") fs::rename(path, parked);
                (void)desktop.takeSoundCommands();
                launch();
                if (std::string_view(scenario) == "tracker-window-failure") fs::rename(parked, path);
                require(desktop.messages().visible() && session.tasks()->snapshot().empty() &&
                            !desktop.buttons().get("svb_priority 0") && desktop.buttons().get("useridscreen_name") &&
                            encodeSessionRecord(*session.state(), *shared->content) == beforeLaunch,
                        "Failed tracker preparation leaked a task, CPU row or game state");
                for (const auto &command : desktop.takeSoundCommands())
                    if (const auto *cache = std::get_if<CacheSound>(&command))
                        require(cache->resource != "sounds/tracebleep.wav", "Failed tracker published its audio cache");
                require(files(home) == saved, "Failed tracker launch saved implicitly");
                continue;
            }
            launch();
            const auto task = session.tasks()->first("Trace_Tracker");
            require(task && session.traceTracker(task) && !desktop.messages().visible(),
                    "Purchased tracker did not launch");
            const auto suffix = std::to_string(task.instance), body = "tracetracker_display " + suffix;
            desktop.update(now += 501);
            const auto caption = [&](std::string_view key, const MessageArguments &args = {}) {
                return shared->content->catalogs()
                    .format(shared->locale, "hacker-elite:trace-tracker.ui." + std::string(key), args)
                    .message.text;
            };
            const SDL_Rect destination{909, 753, 100, 13};
            require(desktop.buttons().get(body) && SDL_RectsEqual(&desktop.buttons().get(body)->bounds, &destination) &&
                        desktop.buttons().get(body)->caption == caption("status.none") &&
                        desktop.buttons().get("svb_priority 0")->caption == caption("task.title") &&
                        encodeSessionRecord(*session.state(), *shared->content) == beforeLaunch,
                    "Tracker movement, localized caption, CPU row or observer isolation differs");
            frame();
            session.tasks()->deselect();
            click(body);
            require(!session.tasks()->selected(), "Passive tracker display selected a targeting task");
            if (caughtTracker && !bounced) {
                click("hud_software");
                desktop.update(now += 500);
                click("hud_swmenu 4");
                desktop.update(now += 250);
                click("hud_software 0");
                const auto breaker = session.tasks()->first("Password_Breaker");
                require(bool(breaker), "Purchased breaker did not launch for the direct attempt");
                const auto id = std::to_string(breaker.instance);
                click("passwordbreaker " + id);
                click("useridscreen_code");
                require(!session.remotePrincipal() && session.passwordBreaker(breaker)->targeted &&
                            session.security()->progress.tracing,
                        "Direct Password Breaker targeting did not start tracing before authentication");
                click("passwordbreaker_close " + id);
            } else {
                click("useridscreen_name");
                type("admin");
                click("useridscreen_code");
                type("rosebud");
                click("useridscreen_proceed");
                require(session.remotePrincipal() && session.security()->progress.tracing,
                        "Real test-machine login did not start shared tracing");
            }
            (void)desktop.takeSoundCommands();
            desktop.update(now += 101);
            require(session.traceTracker(task)->caption == TraceTrackerCaption::Begun &&
                        desktop.buttons().get(body)->caption == caption("status.begun"),
                    "Tracker did not observe the shared trace trigger");
            auto cues = desktop.takeSoundCommands();
            require(std::ranges::any_of(cues,
                                        [](const auto &command) {
                                            const auto *play = std::get_if<PlaySound>(&command);
                                            return play && play->resource == "sounds/tracebleep.wav" &&
                                                   play->gain == .25f;
                                        }),
                    "Tracker did not stage its native quarter-gain beep");
            click("tracetracker_audio " + suffix);
            require(!session.traceTracker(task)->audio, "Audio control did not mute the observer");
            const auto progress = session.security()->progress;
            if (std::string_view(scenario) == "tracker-pause") {
                session.state()->speed = 0;
                desktop.update(now += 10000);
                require(session.security()->progress == progress &&
                            session.traceTracker(task)->caption == TraceTrackerCaption::Begun,
                        "Pause advanced shared tracing or tracker observation");
                session.state()->speed = 1;
            }
            if (std::string_view(scenario) == "tracker-zero-cpu") {
                (void)session.startTutorial(*shared->content, shared->locale);
                for (int i = 0; i < 20; ++i)
                    session.tasks()->changePriority(task, TaskPriorityChange::Decrease);
                require(session.tasks()->record(task)->cpu.priority == 0, "Priority arrows policy did not reach zero");
            }
            if (std::string_view(scenario) == "tracker-recreate" ||
                std::string_view(scenario) == "tracker-caught-hidden") {
                // Retire Desktop's view after navigation has revealed the task.
                for (const auto &id : {body, "tracetracker_close " + suffix, "tracetracker_audio " + suffix})
                    desktop.buttons().remove(desktop.buttons().get(id));
                desktop.update(++now);
                require(session.traceTracker(task) && !desktop.buttons().get(body) &&
                            session.traceTracker(task)->caption == TraceTrackerCaption::Begun,
                        "Retiring the tracker view removed or advanced its task");
            }
            if (caughtTracker) {
                if (std::string_view(scenario) == "tracker-caught-closed") click("tracetracker_close " + suffix);
                if (std::string_view(scenario) == "tracker-caught-zero-cpu") {
                    (void)session.startTutorial(*shared->content, shared->locale);
                    for (int i = 0; i < 20; ++i)
                        click("svb_decrease 0");
                    require(session.tasks()->record(task)->cpu.priority == 0, "Real CPU arrows did not reach zero");
                }
                const bool stoppedObserver = std::string_view(scenario) == "tracker-caught-hidden" ||
                                             std::string_view(scenario) == "tracker-caught-zero-cpu";
                const bool closedObserver = std::string_view(scenario) == "tracker-caught-closed";
                auto expectedState = *session.state();
                const auto traceSeed = expectedState.randomSeed;
                const auto hostIndex = std::ranges::find_if(expectedState.hosts,
                                                            [&](const auto &host) { return host.address == address; }) -
                                       expectedState.hosts.begin();
                require(hostIndex < static_cast<std::ptrdiff_t>(expectedState.hosts.size()), "Caught target is absent");
                const auto routeSize = expectedState.route.size();
                require(routeSize == (bounced ? 5u : 2u), "Installed test lost its direct/prescribed bounced route");
                for (std::size_t hop = 1; hop < routeSize; ++hop) {
                    auto before = session.security()->progress;
                    session.state()->date = std::max(before.nextUpdate, before.deadline);
                    desktop.update(now += 501);
                    require(session.state()->connected && session.security()->progress.cursor == int(hop - 1),
                            "Equal sweep/hop boundary advanced tracing");
                    before = session.security()->progress;
                    session.state()->date = std::max(before.nextUpdate, before.deadline) + 1;
                    desktop.update(now += 501);
                    if (hop + 1 < routeSize) {
                        require(session.state()->connected && session.security()->progress.cursor == int(hop) &&
                                    session.state()->hosts[hostIndex].recentHacks ==
                                        expectedState.hosts[hostIndex].recentHacks,
                                "Bounced attempt skipped its waiting hop or applied early caught effects");
                    }
                    if (stoppedObserver)
                        require(session.traceTracker(task) &&
                                    session.traceTracker(task)->caption == TraceTrackerCaption::Begun,
                                "Hidden or zero-CPU observer updated while tracing advanced");
                    else if (!closedObserver && hop + 1 < routeSize)
                        require(session.traceTracker(task)->caption == TraceTrackerCaption::Percentage &&
                                    session.traceTracker(task)->value == int(100 * hop / (routeSize - 1)),
                                "Visible tracker did not observe the prescribed route's partial trace");
                    if (closedObserver) require(!session.traceTracker(task), "Closed tracker was resurrected");
                }
                const auto &model = *session.state();
                require(!model.connected && !session.remotePrincipal() && !session.security() &&
                            model.route == std::vector<std::string>{"127.0.0.1"} &&
                            desktop.buttons().get("disconnectedscreen_click 0 127.0.0.1") &&
                            !desktop.buttons().get("useridscreen_name") && !desktop.buttons().get("worldmap_close"),
                        "Caught attempt did not revoke access and publish the home disconnect page");
                if (!stoppedObserver && !closedObserver)
                    require(desktop.buttons().get(body)->caption == caption("status.none"),
                            "Visible tracker retained an active trace after disconnection");
                const int increment = customTrace ? 2 : 1;
                expectedState.hosts[hostIndex].recentHacks.recent += increment;
                expectedState.hosts[hostIndex].recentHacks.currentPeriod += increment;
                expectedState.date = model.date;
                expectedState.randomSeed = model.randomSeed;
                expectedState.worldNextUpdate =
                    WorldSecurity(*shared->content).idle(model.date, expectedState.worldNextUpdate);
                auto expectedTarget = std::ranges::find(expectedState.companyWorld->computers, address,
                                                        &SessionComputer::address);
                require(expectedTarget != expectedState.companyWorld->computers.end() && expectedTarget->logs,
                        "Caught fixture has no canonical target log bank");
                expectedTarget->logs->append({model.date, expectedState.route[routeSize - 2], "PLAYER", 3, 0, {}});
                expectedState.connected = false;
                expectedState.route.resize(1);
                const auto caught = encodeSessionRecord(model, *shared->content);
                require(caught == encodeSessionRecord(expectedState, *shared->content),
                        "Caught action changed passwords, inventory, account, mail, ratings or unrelated hosts");
                require(customTrace ? model.randomSeed == traceSeed : model.randomSeed != traceSeed,
                        "Selected default/custom trace RNG contract differs");
                desktop.update(now += 2001);
                frame();
                require(desktop.buttons().get("disconnectedscreen_message")->caption ==
                            shared->content->catalogs()
                                .lookup(shared->locale, "hacker-elite:desktop.gateway.disconnected.remote.body")
                                .message.text,
                        "Caught attempt lost its localized remote-host caption");
                click("disconnectedscreen_click 0 127.0.0.1");
                desktop.update(now += 1001);
                require(desktop.buttons().get("linksscreen_link 0") &&
                            caught == encodeSessionRecord(*session.state(), *shared->content) && files(home) == saved &&
                            !desktop.messages().visible() && !desktop.takeError(),
                        "Acknowledgement repeated caught effects, saved implicitly or reported an error");
                session.save(*shared->sessions, *shared->content);
                require(closedObserver || session.traceTracker(task), "Saving dropped a live observer");
                const auto savedFiles = files(home);
                auto reload = prepareSession(*shared->sessions, *shared->content, profile, {});
                GameSession restored;
                restored.publish(reload, *shared->content);
                require(restored.tasks()->snapshot().empty() && !restored.security() &&
                            restored.state()->hosts[hostIndex].recentHacks ==
                                session.state()->hosts[hostIndex].recentHacks &&
                            restored.state()->gateway.files == session.state()->gateway.files &&
                            restored.state()->codes == session.state()->codes &&
                            restored.state()->account == session.state()->account && files(home) == savedFiles,
                        "Caught save/reload lost durable effects or retained transient tasks/tracing");
                auto reconnect = restored.prepareConnection({"127.0.0.1", address}, true, *shared->content);
                restored.commitConnection(reconnect);
                auto access = restored.prepareAuthentication("admin", "rosebud");
                require(bool(access), "Test-machine caught action changed the actual administrator credential");
                restored.commitAuthentication(*access);
                require(restored.remotePrincipal() && files(home) == savedFiles,
                        "Post-restore authentication failed or wrote an implicit save");
                continue;
            }
            (void)desktop.takeSoundCommands();
            session.state()->date = customTrace ? progress.deadline + 1 : progress.nextUpdate + 1;
            desktop.update(now += 501);
            require(session.state()->connected && session.security()->progress.cursor == 1,
                    "Bounced trace did not advance independently of tracker work");
            if (std::string_view(scenario) == "tracker-update-failure") {
                require(!session.traceTracker(task) && !desktop.buttons().get(body),
                        "Failed tracker update retained a live task or stale controls");
                desktop.update(++now);
                require(desktop.messages().visible(), "Failed tracker update did not report its error");
                for (const auto &command : desktop.takeSoundCommands())
                    if (const auto *play = std::get_if<PlaySound>(&command))
                        require(play->resource != "sounds/tracebleep.wav",
                                "Failed tracker update published its staged beep");
                require(files(home) == saved, "Failed tracker update saved implicitly");
                continue;
            }
            if (std::string_view(scenario) == "tracker-recreate" || std::string_view(scenario) == "tracker-zero-cpu") {
                require(session.traceTracker(task)->caption == TraceTrackerCaption::Begun,
                        "Hidden or zero-CPU tracker performed observation");
                if (std::string_view(scenario) == "tracker-recreate") {
                    click("svb_priority 0");
                    require(desktop.buttons().get(body) && !session.traceTracker(task)->audio,
                            "CPU row recreation lost the live task or mute state");
                } else session.tasks()->changePriority(task, TaskPriorityChange::Increase);
                desktop.update(now += 501);
            }
            const auto expected = trackerVersion == 1   ? TraceTrackerCaption::Imminent
                                  : trackerVersion == 2 ? TraceTrackerCaption::Percentage
                                  : trackerVersion == 3 ? TraceTrackerCaption::Seconds
                                                        : TraceTrackerCaption::Estimate;
            require(session.traceTracker(task)->caption == expected && !session.traceTracker(task)->audio,
                    "Version caption or retained mute differs after a real trace hop");
            if (trackerVersion == 2)
                require(desktop.buttons().get(body)->caption ==
                            caption("status.percentage", {{"percentage", std::int64_t(50)}}),
                        "Percentage caption lost its named integer argument or locale");
            if (customTrace) require(session.state()->randomSeed == seed, "Custom tracker path consumed default RNG");
            (void)desktop.takeSoundCommands();
            desktop.update(now += 10000);
            for (const auto &command : desktop.takeSoundCommands())
                if (const auto *play = std::get_if<PlaySound>(&command))
                    require(play->resource != "sounds/tracebleep.wav", "Muted tracker emitted a beep");
            frame();
            if (std::string_view(scenario) == "tracker-v2") {
                desktop.draw();
                auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                    SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
                check(bool(pixels));
                check(SDL_SaveBMP(pixels.get(), utf8(root / "trace-tracker.bmp").c_str()));
                if (retail.empty()) {
                    Uint8 red, green, blue, alpha;
                    check(SDL_ReadSurfacePixel(pixels.get(), 891 * pixels->w / 1024, 759 * pixels->h / 768, &red,
                                               &green, &blue, &alpha));
                    const auto background = shared->assets->theme.color("Background").rgb();
                    const auto blended = [](int source, int destination) {
                        return (source * 216 + destination * 39) / 255;
                    };
                    require(std::abs(int(red) - blended(50, background.r)) <= 1 &&
                                std::abs(int(green) - blended(140, background.g)) <= 1 &&
                                std::abs(int(blue) - blended(100, background.b)) <= 1,
                            "Muted audio icon did not use its native clicked/off image and alpha");
                }
            }
            click("tracetracker_close " + suffix);
            require(!session.traceTracker(task) && !desktop.buttons().get(body) && session.security()->progress.tracing,
                    "Closing the observer cancelled tracing or retained its controls");
            require(files(home) == saved && !desktop.takeError(),
                    "Tracker operation saved or reported an unexpected failure");
            if (trackerVersion == 4) {
                const auto live = *session.runInstalledSoftware("Trace_Tracker", 4, *shared->content, shared->locale);
                session.save(*shared->sessions, *shared->content);
                require(session.traceTracker(live) && session.security()->progress.tracing,
                        "Saving dropped the transient tracker or trace");
                const auto inventory = session.state()->gateway.files;
                auto reload = prepareSession(*shared->sessions, *shared->content, profile, {});
                session.publish(reload, *shared->content);
                require(session.tasks()->snapshot().empty() && !session.security() && !session.traceTracker(live) &&
                            session.state()->gateway.files == inventory,
                        "Restore retained tracker/trace or lost purchased software");
            }
            continue;
        }
        if (password) {
            if (custom) {
                click("useridscreen_name");
                type("tester");
            }
            const auto seed = session.state()->randomSeed;
            const std::string code = std::string_view(scenario) == "password-unicode" ? "e\u0301"
                                     : std::string_view(scenario) == "password-long"  ? std::string(63, 'z')
                                     : custom                                         ? "practice"
                                                                                      : "rosebud";
            TaskHandle task;
            std::unique_ptr<PasswordBreakerWindow> hidden;
            std::vector<SoundCommand> hiddenSounds;
            if (std::string_view(scenario) == "password-recreate") {
                task = *session.runInstalledSoftware("Password_Breaker", 1, *shared->content, shared->locale);
                hidden = std::make_unique<PasswordBreakerWindow>(
                    *renderer, shared->data, *shared->content, shared->locale, shared->assets->fonts,
                    shared->assets->theme, *shared->resources, desktop.buttons(), session, task, hiddenSounds,
                    shared->localized);
                desktop.update(now += 100);
            } else {
                const auto launch = [&] {
                    click("hud_software");
                    desktop.update(now += 500);
                    click("hud_swmenu 4");
                    desktop.update(now += 250);
                    click("hud_software 0");
                };
                if (std::string_view(scenario) == "password-window-failure") {
                    const auto path = root / "graphics/close.tif", parked = root / "parked-password-close.tif";
                    fs::rename(path, parked);
                    launch();
                    fs::rename(parked, path);
                    require(desktop.messages().visible() && session.tasks()->snapshot().empty() &&
                                !desktop.buttons().get("svb_priority 0") && session.state()->randomSeed == seed,
                            "Failed window preparation leaked a task/CPU row/RNG");
                    click("msgbox_close");
                    (void)desktop.takeError();
                    click("hud_software"); // Close the retained failed launcher before reopening it.
                }
                launch();
                task = session.tasks()->first("Password_Breaker");
            }
            if (!task || desktop.messages().visible() || !desktop.buttons().get("svb_priority 0"))
                throw std::runtime_error("Installed tool did not launch [" + std::string(currentScenario) +
                                         "]: " + desktop.takeError().value_or("no controller error"));
            const auto body = "passwordbreaker " + std::to_string(task.instance);
            const auto waiting = desktop.buttons().get(body)->caption;
            if (std::string_view(scenario) == "password-translated") {
                require(waiting == "Choisissez la cible du code" &&
                            desktop.buttons().get("passwordbreaker_fill " + std::to_string(task.instance))->caption ==
                                "Décrypteur des mots de passe" &&
                            desktop.buttons().get(body)->bounds.w > 130 &&
                            desktop.buttons().get("svb_priority 0")->caption == "Décrypteur",
                        "Tool did not prepare/widen selected localized captions");
            }
            if (std::string_view(scenario) == "password-zorder") {
                desktop.runTutorial(now);
                const auto tutorial = session.tasks()->first("Tutorial");
                const auto title = "tutorial_title " + std::to_string(tutorial.instance);
                const auto tutorialClose = "tutorial_close " + std::to_string(tutorial.instance);
                const auto above = [&](std::string_view high, std::string_view low) {
                    const auto drawing = desktop.buttons().drawing();
                    const auto position = [&](std::string_view id) {
                        return std::ranges::find_if(drawing, [&](const auto &item) { return item.button->id() == id; });
                    };
                    require(position(high) != drawing.end() && position(low) != drawing.end() &&
                                position(high) > position(low),
                            "Mixed task stacking differs from selected task order");
                    frame();
                };
                click(body);
                above(title, body);
                click(title);
                above(title, body);
                SDL_Event drop{};
                drop.type = SDL_EVENT_MOUSE_BUTTON_UP;
                drop.button.windowID = SDL_GetWindowID(window.get());
                drop.button.button = SDL_BUTTON_RIGHT;
                desktop.event(drop, ++now);
                click(tutorialClose);
                click(body);
            }
            click("useridscreen_image");
            require(!session.tasks()->selected() && session.passwordBreaker(task)->targeted &&
                        desktop.buttons().get(body)->caption == waiting &&
                        desktop.buttons().get("useridscreen_name")->caption == (custom ? "tester" : "admin"),
                    "UserID image did not target with native waiting caption/admin fallback");
            require(session.security() && session.security()->progress.tracing,
                    "Accepted Password Breaker target did not begin shared tracing");
            if (tracing) {
                if (std::string_view(scenario) == "password-trace-order") {
                    session.state()->date = session.security()->progress.nextUpdate + 1;
                    const auto trace = session.prepareSecurity(SecurityEvent::Update);
                    PasswordBreakerRule reference(*shared->content);
                    const auto work = reference.advance("rosebud", session.passwordBreaker(task)->progress,
                                                        {6, true, true}, SessionRandom(trace.state().randomSeed));
                    desktop.update(now += 101);
                    require(session.state()->connected && session.security()->progress.cursor == 1 &&
                                session.passwordBreaker(task) &&
                                session.passwordBreaker(task)->progress == work.progress &&
                                session.state()->randomSeed == work.random.state(),
                            "Live task work did not follow accepted world-security RNG in the same frame");
                    require(files(home) == saved, "Shared RNG dispatch saved implicitly");
                    continue;
                }
                // The observer/tool is unnecessary once the security rule starts tracing.
                click("passwordbreaker_close " + std::to_string(task.instance));
                require(session.tasks()->snapshot().empty(), "Trace check retained an artificial task timer");
                if (std::string_view(scenario) == "password-trace-expanded" || failedTraceView)
                    click("worldmap_smallmap");
                auto &model = *session.state();
                const auto target =
                    std::ranges::find_if(model.hosts, [&](const auto &host) { return host.address == address; });
                require(target != model.hosts.end() && target->recentHacks == RecentHacks{},
                        "Initial caught counters differ");
                const auto seed = model.randomSeed;
                const auto progress = session.security()->progress;
                if (std::string_view(scenario) == "password-trace-pause") {
                    model.speed = 0;
                    desktop.update(now += 10000);
                    require(session.security()->progress == progress && model.randomSeed == seed && model.connected,
                            "Pause advanced tracing without a task");
                    model.speed = 1;
                }
                model.date = progress.nextUpdate;
                desktop.update(++now);
                require(model.connected && session.security()->progress.cursor == 0 && model.randomSeed == seed,
                        "Equal sweep deadline advanced tracing");
                model.date = customTrace ? progress.deadline + 1 : model.date + 1;
                if (bounced) {
                    desktop.update(++now);
                    require(model.connected && session.security()->progress.cursor == 1 &&
                                (customTrace ? model.randomSeed == seed : model.randomSeed != seed) &&
                                target->recentHacks == RecentHacks{},
                            "Bounced trace skipped its waiting hop");
                    model.date = session.security()->progress.deadline;
                    desktop.update(++now);
                    require(model.connected && session.security()->progress.cursor == 1,
                            "Equal hop deadline advanced a bounced trace");
                    model.date += 3;
                }
                const auto before = encodeSessionRecord(model, *shared->content);
                desktop.update(++now);
                frame();
                if (failedTraceView) {
                    require(model.connected && session.security()->progress.cursor == 0 &&
                                encodeSessionRecord(model, *shared->content) == before &&
                                desktop.messages().visible() && desktop.buttons().get("useridscreen_name"),
                            "Failed disconnect presentation published RNG/counters/route or removed the source");
                    require(bool(desktop.buttons().get("worldmap_close")), "Failed caught preparation collapsed the map");
                    for (unsigned retry = 0; retry < 2; ++retry) {
                        desktop.update(++now);
                        require(encodeSessionRecord(model, *shared->content) == before &&
                                    session.security()->progress.cursor == 0,
                                "Repeated failed presentation published a trace outcome");
                    }
                } else {
                    const int increment = customTrace ? 2 : 1;
                    require(!model.connected && model.route == std::vector<std::string>{"127.0.0.1"} &&
                                !session.remotePrincipal() && !session.security() &&
                                target->recentHacks == RecentHacks{increment, increment, 0} &&
                                desktop.buttons().get("disconnectedscreen_click 0 127.0.0.1") &&
                                !desktop.buttons().get("useridscreen_name"),
                            "Caught trace did not atomically publish the real disconnected screen and counters");
                    require(!customTrace || model.randomSeed == seed, "Custom trace consumed default variance RNG");
                    require(!desktop.messages().visible(),
                            "Supported caught action reported an implementation failure");
                    require(!desktop.buttons().get("worldmap_close") && desktop.buttons().get("worldmap_smallmap"),
                            "Remote-host termination retained the expanded map");
                    const auto caught = encodeSessionRecord(model, *shared->content);
                    desktop.update(now += 2001);
                    require(
                        desktop.buttons().get("disconnectedscreen_message")->caption ==
                            shared->content->catalogs()
                                .lookup(shared->locale, "hacker-elite:desktop.gateway.disconnected.remote.body")
                                .message.text,
                        "Caught notice reused the manual-disconnect message or lost localized text");
                    click("disconnectedscreen_click 0 127.0.0.1");
                    require(desktop.buttons().get("linksscreen_link 0") &&
                                !desktop.buttons().get("disconnectedscreen_message") &&
                                encodeSessionRecord(model, *shared->content) == caught,
                            "Caught acknowledgement did not return to Links without repeating consequences");
                }
                require(files(home) == saved, "Trace update wrote an implicit save");
                continue;
            }
            for (const auto field : {"useridscreen_name", "useridscreen_code"}) {
                click(body);
                click(field);
                require(!session.tasks()->selected() && session.passwordBreaker(task),
                        "UserID field did not route the selected tool");
            }
            desktop.update(now += 100);
            if (std::string_view(scenario) == "password-long") {
                const auto &bounds = desktop.buttons().get(body)->bounds;
                require(bounds.w <= 1024 - bounds.x && bounds.h == 90,
                        "Long secret did not keep the tool/close inside the viewport");
            }
            if (std::string_view(scenario) == "password-stale") {
                const auto random = session.state()->randomSeed;
                const auto old = desktop.buttons().get("useridscreen_code");
                desktop.buttons().remove(old);
                auto replacement = desktop.buttons().add("useridscreen_code", old->bounds);
                replacement->caption = "replacement";
                desktop.update(now += 100);
                require(!session.passwordBreaker(task) && session.state()->randomSeed == random &&
                            replacement->caption == "replacement",
                        "Reused field identity accepted a stale completion");
                continue;
            }
            if (hidden) {
                const auto progress = session.passwordBreaker(task)->progress;
                const auto random = session.state()->randomSeed;
                hidden.reset();
                desktop.update(now += 100);
                require(session.passwordBreaker(task)->progress == progress && session.state()->randomSeed == random,
                        "Hidden tool performed cracking work");
                click("svb_priority 0");
                require(desktop.buttons().get(body) && session.passwordBreaker(task)->progress == progress,
                        "CPU row did not recreate the view around accepted work");
            }
            if (std::string_view(scenario) == "password") {
                desktop.draw();
                auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                    SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
                check(bool(pixels));
                const auto visiblePixels = [&](SDL_Rect rect, Uint8 minimum) {
                    unsigned count = 0;
                    for (int y = rect.y; y < rect.y + rect.h; ++y)
                        for (int x = rect.x; x < rect.x + rect.w; ++x) {
                            Uint8 red, green, blue, alpha;
                            check(SDL_ReadSurfacePixel(pixels.get(), x * pixels->w / 1024, y * pixels->h / 768, &red,
                                                       &green, &blue, &alpha));
                            if (red > minimum) ++count;
                        }
                    return count;
                };
                require(visiblePixels({250, 380, 172, 20}, 100) > 0,
                        "Working password glyphs were clipped from the rendered body");
                const auto close = desktop.buttons().get("passwordbreaker_close " + std::to_string(task.instance));
                require(close && visiblePixels(close->bounds, 0) > 0,
                        "Password Close bitmap was clipped from its control");
                check(SDL_SaveBMP(pixels.get(), utf8(root / "password-breaker.bmp").c_str()));
                check(SDL_RenderPresent(renderer.get()));
            }
            unsigned events = 0;
            const auto sounds = [&] {
                for (const auto &command : desktop.takeSoundCommands())
                    if (const auto *play = std::get_if<PlaySound>(&command);
                        play && play->resource == "sounds/done.wav") {
                        require(play->gain == .25f, "Character lock cue has the wrong native gain");
                        ++events;
                    }
            };
            sounds();
            for (int i = 0; i < 200 && session.passwordBreaker(task); ++i) {
                desktop.update(now += 100);
                sounds();
                frame();
                if (session.passwordBreaker(task)) {
                    const auto value = desktop.buttons().get(body)->caption;
                    (void)TextBuffer(shared->data, value);
                    if (std::string_view(scenario) == "password-unicode" &&
                        session.passwordBreaker(task)->progress.locked < 3)
                        require(value != code && value != "e",
                                "Partially locked grapheme was revealed as a secret prefix");
                }
            }
            require(!session.passwordBreaker(task) && !desktop.buttons().get(body) &&
                        !desktop.buttons().get("svb_priority 0") && !session.remotePrincipal(),
                    "Completion did not update the field and retire only the tool");
            require(events == code.size(), "Completion lost character-lock cues");
            if (custom) require(session.state()->randomSeed == seed, "Custom cracking consumed default RNG");
            require(desktop.buttons().get("useridscreen_code")->caption.empty(),
                    "Completion bypassed native field reveal");
            desktop.update(now += static_cast<std::uint32_t>(code.size() * 50 - 1));
            require(desktop.buttons().get("useridscreen_code")->caption != code,
                    "Field reveal finished before its native duration");
            desktop.update(++now);
            require(desktop.buttons().get("useridscreen_code")->caption == code,
                    "Field reveal did not finish at its native duration");
            click("useridscreen_proceed");
            desktop.update(now += 1500);
            require(session.remotePrincipal() && !desktop.messages().visible(),
                    "Proceed did not authenticate discovered credentials");
            require(files(home) == saved, "Cracking wrote storage implicitly");
            require(!desktop.takeError(), "Password route reported a controller error");
            continue;
        }
        const auto world = encodeSessionRecord(*session.state(), *shared->content);
        frame();
        if (std::string_view(scenario) == "default") {
            click("useridscreen_name");
            type(std::string(128, 'a'));
            key(SDLK_TAB);
            type(std::string(64, 'b'));
            key(SDLK_RETURN);
            require(!session.remotePrincipal() && desktop.buttons().get("useridscreen_name")->caption.size() == 127 &&
                        desktop.buttons().get("useridscreen_code")->caption.size() == 63,
                    "Proceed did not apply the native visible field bounds");
            click("useridscreen_name");
            key(SDLK_ESCAPE);
            key(SDLK_TAB);
            key(SDLK_ESCAPE);
        }
        // Wrong case fails through Return; no accepted cue or grant is published.
        click("useridscreen_name");
        type("agent");
        key(SDLK_TAB);
        type(secret);
        key(SDLK_RETURN);
        desktop.update(now += 1500);
        frame();
        require(!session.remotePrincipal() && !desktop.buttons().get("useridscreen_message")->caption.empty(),
                "Wrong credentials bypassed the real gate");
        require(session.security() && !session.security()->progress.tracing, "Denied login began tracing");
        for (const auto &command : desktop.takeSoundCommands())
            if (const auto *sound = std::get_if<PlaySound>(&command))
                require(sound->resource != "sounds/login.wav", "Denied authentication played the accepted cue");
        if (std::string_view(scenario) == "multiple-codes") {
            require(desktop.buttons().get("useridscreen_code 1") && !desktop.buttons().get("useridscreen_code 2"),
                    "Restored same-host codes did not produce distinct rows");
            click("useridscreen_code 1");
            desktop.update(now += 5000);
            require(!session.remotePrincipal() && desktop.buttons().get("useridscreen_name")->caption == "other-account" &&
                        desktop.buttons().get("useridscreen_code")->caption == "wrong-code",
                    "Second remembered account did not prefill without granting access");
        }
        if (!hasKnownCode)
            require(!desktop.buttons().get("useridscreen_codestitle"), "Unknown credentials fabricated a prefill list");
        else {
            click("useridscreen_code 0");
            if (std::string_view(scenario) == "default") {
                key(SDLK_RETURN);
                require(!session.remotePrincipal(), "Early Return completed the known-code animation before "
                                                    "authentication");
                session.state()->speed = 0;
            }
            desktop.update(now += 5000);
            session.state()->speed = 1;
            require(!session.remotePrincipal(), "Known-code prefill authenticated without Proceed");
            if (std::string_view(scenario) == "malformed-code")
                require(desktop.buttons().get("useridscreen_name")->caption == "agent",
                        "Malformed quote count changed the fields");
            else if (std::string_view(scenario) == "admin-code")
                require(desktop.buttons().get("useridscreen_name")->caption == "admin",
                        "Two-quote code did not prefill admin");
            else if (testMachine)
                require(desktop.buttons().get("useridscreen_name")->caption == "admin" &&
                            desktop.buttons().get("useridscreen_code")->caption == "rosebud",
                        "Test known code parsed translated captions or lost native "
                        "prefill");
            else
                require(desktop.buttons().get("useridscreen_name")->caption == "Agent" &&
                            desktop.buttons().get("useridscreen_code")->caption == secret,
                        "Known code parsed translated display text or lost native prefill");
        }
        if (!hasKnownCode || std::string_view(scenario) == "malformed-code" ||
            std::string_view(scenario) == "admin-code") {
            click("useridscreen_name");
            key(SDLK_ESCAPE);
            type(testMachine ? (custom ? "tester" : "admin") : "Agent");
            key(SDLK_TAB);
            key(SDLK_ESCAPE);
            type(testMachine ? (custom ? "practice" : "rosebud") : secret);
        }
        click("useridscreen_proceed");
        if (std::string_view(scenario) == "menu-failure" || std::string_view(scenario) == "permission-error") {
            require(!session.remotePrincipal() && desktop.buttons().get("useridscreen_name") &&
                        !desktop.buttons().get("menuscreen_subtitle") && desktop.messages().visible(),
                    "Failed menu preflight published access or replaced the form");
            require(session.security() && !session.security()->progress.tracing,
                    "Failed menu preparation published the admin trace trigger");
            for (const auto &command : desktop.takeSoundCommands())
                if (const auto *sound = std::get_if<PlaySound>(&command))
                    require(sound->resource != "sounds/login.wav", "Failed menu publication leaked a login cue");
            require(encodeSessionRecord(*session.state(), *shared->content) == world && files(home) == saved,
                    "Failed login changed world or storage");
            continue;
        }
        require(session.remotePrincipal() &&
                    session.remotePrincipal()->security == (testMachine ? (custom ? 7 : 1) : (custom ? 8 : 5)) &&
                    desktop.buttons().get("menuscreen_subtitle") && !desktop.buttons().get("useridscreen_name"),
                "Accepted credentials did not publish the real grant and menu "
                "together");
        require(session.security() && session.security()->progress.tracing == (testMachine && !custom),
                "Accepted admin login did not publish its exact-name trace trigger");
        auto sounds = desktop.takeSoundCommands();
        require(std::ranges::count_if(sounds,
                                      [](const auto &command) {
                                          const auto *sound = std::get_if<PlaySound>(&command);
                                          return sound && sound->resource == "sounds/login.wav" && sound->gain == .25f;
                                      }) == 1,
                "Successful login did not publish exactly one native-gain cue");
        const auto firstMenuId = "menuscreentext 0 " + std::string(testMachine ? "4 " : "11 ") + address;
        if (rankings) {
            desktop.update(now += 1100);
            const std::string menu = "menuscreentext 5 12 128.185.0.8";
            const auto original = session.state()->randomSeed;
            SessionRandom expected(original);
            const auto sample = std::int64_t(expected.draw(0, INT32_MAX));
            const auto principal = *session.remotePrincipal();
            const auto epoch = session.remoteAccessEpoch();
            click(menu);
            if (caseName == "rankings-bad-caption") {
                require(!desktop.buttons().get("rankings-close") && desktop.buttons().get(menu) &&
                            session.state()->randomSeed == original && desktop.messages().visible(),
                        "Failed Rankings presentation changed menu or RNG");
                continue;
            }
            const auto caption = [&](std::string_view id) {
                const auto button = desktop.buttons().get(id);
                if (!button)
                    throw std::runtime_error("Missing Rankings control " + std::string(id) + ": " +
                                             desktop.takeError().value_or("no desktop error"));
                return button->caption;
            };
            require(caption("rankings-agent-1") == "Handle K" && caption("rankings-status-1") == "In jail" &&
                        caption("rankings-agent-2") == "Handle J" && caption("rankings-status-2") == "Deceased" &&
                        caption("rankings-status-3") == "Unknown",
                    "Rankings changed signed tie order, inactive Agents or their public handles");
            const auto rank = caseName == "rankings-custom" ? 77 : 34 + ((sample * 20) >> 31);
            require(caption("rankings-agent-player") == "Agent (you)" &&
                        caption("rankings-status-player") == "Active" &&
                        caption("rankings-rank-player") == std::to_string(rank),
                    "Rankings did not publish the separate Player standing");
            const auto accepted = caseName == "rankings-custom" ? original : expected.state();
            require(session.state()->randomSeed == accepted, "Rankings consumed the wrong saved random draw");
            desktop.draw();
            desktop.draw();
            require(session.state()->randomSeed == accepted, "Drawing Rankings consumed RNG");
            if (reloadRankings) {
                const auto close = desktop.buttons().get("rankings-close");
                session.state()->mail->uplinkScore = -4;
                reload("replacement.json");
                require(!desktop.buttons().contains(close) && caption("first") == "Handle K" &&
                            caption("standing") == std::to_string(rank) && session.state()->randomSeed == accepted,
                        "Replacement recomputed published standings");
                const auto back = desktop.buttons().get("back");
                reload("invalid.json");
                require(desktop.messages().visible() && desktop.buttons().contains(back) &&
                            !desktop.buttons().get("partial") && session.state()->randomSeed == accepted,
                        "Failed reload changed Rankings controls or RNG");
                click("msgbox_close");
                reload("original.json");
                require(!desktop.buttons().contains(back) && caption("rankings-rank-player") == std::to_string(rank) &&
                            session.state()->randomSeed == accepted, "Reload lost the published Player rank");
                session.state()->mail->uplinkScore = -10;
            }
            click("rankings-close");
            require(desktop.buttons().get(menu) && !desktop.buttons().get("rankings-close") &&
                        *session.remotePrincipal() == principal && session.remoteAccessEpoch() == epoch &&
                        session.state()->randomSeed == accepted,
                    "Rankings exit changed the grant, menu or saved random stream");
            if (caseName == "rankings-custom") continue;
            desktop.update(now += 1100);
            session.state()->uplinkRating = 2;
            SessionRandom rankTwo(session.state()->randomSeed);
            const auto rankTwoSample = std::int64_t(rankTwo.draw(0, INT32_MAX));
            click(menu);
            require(caption("rankings-rank-player") == std::to_string(23 + ((rankTwoSample * 10) >> 31)) &&
                        session.state()->randomSeed == rankTwo.state(),
                    "Rank-two Player fallback did not consume exactly one scaled draw");
            click("rankings-close");
            desktop.update(now += 1100);
            session.state()->mail->uplinkScore = -4;
            const auto beforeLeader = session.state()->randomSeed;
            click(menu);
            require(caption("rankings-agent-1") == "Agent (you)" && caption("rankings-status-1") == "Deceased" &&
                        !desktop.buttons().get("rankings-agent-player") && session.state()->randomSeed == beforeLeader,
                    "Player leader row did not show actual status or avoid a random draw");
            session.save(*shared->sessions, *shared->content);
            const auto restored = shared->sessions->load(profile, *shared->content);
            require(restored && restored->state.randomSeed == beforeLeader,
                    "Save/reload lost the post-Rankings random stream");
            key(SDLK_ESCAPE);
            desktop.update(now += 1100);
            require(desktop.buttons().get(menu) && session.remoteAccessEpoch() == epoch,
                    "Rankings Escape lost the authenticated menu");

            session.state()->mail->uplinkScore = -10;
            const auto operation = RemoteOperation::ReadRankings;
            ButtonManager::Replacement previewControls(desktop.buttons(), {});
            RemoteView stale(*renderer, {*shared, *shared->content}, desktop.buttons(), desktop.messages(),
                             session, now, operation, RemoteView::lookup(*shared->content, operation));
            require(session.state()->randomSeed == beforeLeader, "Preparing Rankings committed a random draw");
            SessionRandom later(beforeLeader);
            later.draw(0, INT32_MAX);
            later.draw(0, INT32_MAX);
            session.state()->randomSeed = later.state();
            bool rejected = false;
            try {
                stale.commitEntry();
            } catch (const std::logic_error &) {
                rejected = true;
            }
            require(rejected && session.state()->randomSeed == later.state(),
                    "Stale Rankings publication replaced a newer random seed");
            continue;
        }
        if (reloadMenu) {
            const auto started = now;
            const auto first = desktop.buttons().get(firstMenuId);
            const auto icon = desktop.buttons().get("menuscreenimage 0 11 " + address);
            const auto admin = desktop.buttons().get("menuscreentext 7 13 " + address);
            require(first && icon && admin && !first->tooltip.empty() && first->tooltip == icon->tooltip &&
                        first->bounds.x == -300 && icon->bounds.x == -350, "Menu origin or tooltip changed");
            desktop.update(now = started + 124);
            require(first->bounds.x < 140 && icon->bounds.x < 100, "Menu arrived early");
            desktop.update(now = started + 125);
            require(first->bounds.x == 140 && icon->bounds.x == 100 && icon->bounds.y == 130,
                    "First menu option missed its arrival");
            desktop.update(now = started + 999);
            require(admin->bounds.x < 140, "Denied row arrived early");
            desktop.update(now = started + 1000);
            require(admin->bounds.x == 140, "Denied row did not arrive");
            const auto principal = *session.remotePrincipal();
            const auto epoch = session.remoteAccessEpoch();
            reload("replacement.json");
            const auto original = desktop.buttons().get("read");
            require(original && original->bounds.x == 120 && !desktop.buttons().contains(first),
                    "Menu replacement retained old controls or lost module layout");
            const auto editModule = [&](const char *source) {
                fs::copy_file(preview / source, preview / "src/ui/metrics.lua", fs::copy_options::overwrite_existing);
                key(SDLK_F5);
            };
            editModule("move.lua");
            const auto read = desktop.buttons().get("read");
            require(read && read->bounds.x == 137 && !desktop.buttons().contains(original),
                    "Module edit did not replace the active menu");
            const auto rejectModule = [&](const char *source, const char *reason) {
                editModule(source);
                const auto error = desktop.takeError().value_or("");
                require(error.find(reason) != std::string::npos && desktop.messages().visible() &&
                            desktop.buttons().contains(read), ("Module failure did not preserve the menu: " + error).c_str());
                click("msgbox_close");
            };
            rejectModule("invalid.lua", "metrics.lua");
            rejectModule("multiple.lua", "one exports table");
            rejectModule("side-effect.lua", "host calls require");
            rejectModule("loop.lua", "instruction");
            fs::copy_file(preview / "move.lua", preview / "src/ui/metrics.lua", fs::copy_options::overwrite_existing);
            key(SDLK_RETURN);
            require(!desktop.takeError() && !desktop.messages().visible() && desktop.buttons().contains(read),
                    "Consuming Return required an operation");
            click("forbidden");
            require(desktop.takeError().value_or("").find("Unavailable menu operation") != std::string::npos &&
                        desktop.messages().visible() && desktop.buttons().contains(read),
                    "Replacement routed through a denied grant");
            click("msgbox_close");
            reload("invalid.json");
            require(desktop.takeError().value_or("").find("Rejected layout") != std::string::npos &&
                        desktop.messages().visible() && !desktop.buttons().get("partial") && desktop.buttons().contains(read),
                    "Rejected menu replacement leaked controls");
            click("msgbox_close");
            click("read");
            require(desktop.buttons().get("news_exit") && !desktop.buttons().contains(read),
                    "Custom menu did not open News");
            click("news_exit");
            require(desktop.buttons().get("read") && !desktop.buttons().get(firstMenuId),
                    "Return to menu discarded the accepted view");
            reload("original.json");
            require(session.remotePrincipal() && *session.remotePrincipal() == principal &&
                        session.remoteAccessEpoch() == epoch && files(home) == saved &&
                        encodeSessionRecord(*session.state(), *shared->content) == world,
                    "Menu reload changed the grant, world or storage");
            desktop.update(now += 1000);
        } else if (testMachine && std::string_view(scenario) == "default") {
            const auto started = now;
            const std::array rowIds{firstMenuId, std::string("menuscreentext 1 3 128.185.0.4"),
                                    std::string("menuscreentext 2 5 128.185.0.4")};
            for (unsigned i = 0; i < rowIds.size(); ++i) {
                const auto arrival = (i + 1) * 333;
                desktop.update(now = started + arrival - 1);
                require(desktop.buttons().get(rowIds[i])->bounds.x < 140,
                        "Test menu row arrived before its native boundary");
                desktop.update(now = started + arrival);
                require(desktop.buttons().get(rowIds[i])->bounds.x == 140,
                        "Test menu row missed its 333/666/999-ms arrival");
            }
        } else desktop.update(now += 1000);
        frame();
        if (logs) {
            const auto get = [&](std::string_view id) { return desktop.buttons().get(id); };
            const auto row = [&](int n) { const auto b=get("logscreen_log "+std::to_string(n)); require(bool(b),"Log row is absent"); return b; };
            const std::string menuId="menuscreentext 1 3 128.185.0.4";
            const auto menu=get(menuId);
            if (std::string_view(scenario)=="logs-denied") {
                const auto before=encodeSessionRecord(*session.state(),*shared->content);
                require(!session.remoteComputerLogs(),"Selected denial exposed a computer log snapshot");
                click(menuId);
                require(get(menuId)==menu && !get("logscreen_close") && !desktop.messages().visible() &&
                    encodeSessionRecord(*session.state(),*shared->content)==before,"Denied Logs row navigated or changed world state");
                continue;
            }
            const auto date=GameDate::fromFields({2010,12,30,23,59,58})->seconds();
            std::vector<AccessLogPair> entries(19);
            for (unsigned i=0; i<entries.size(); ++i) {
                AccessLog log{date,"192.0.2.7","log-owner-private-marker",1,1,
                    {"Event "+std::to_string(i)+(i==18?" é":""),{},"log-data3-private-marker"}};
                entries[i]={log,log};
            }
            entries[0]={}; entries[1].visible.reset(); entries[10].visible.reset();
            const auto set = [&](int slot, int kind, std::array<std::optional<std::string>,3> data) {
                auto log=*entries[slot].visible; log.type=kind; log.data=std::move(data); entries[slot]={log,log};
            };
            set(2,6,{"1.2.3.4 -50","-700","log-data3-private-marker"});
            set(3,7,{"7.8.9.0 0","0","log-data3-private-marker"});
            set(4,-1,{}); set(5,2,{}); set(6,3,{}); set(7,4,{"next-host",{}, {}});
            set(8,5,{"next-host",{}, {}});
            if (caseName == "logs") {
                set(9, 6, {});
                set(11, 7, {"only-one-token", "7", {}});
                set(12, 6, {std::string(24, 'x') + " 1", "7", {}});
                set(13, 7, {"bank " + std::string(16, '0'), "7", {}});
                set(14, 1, {});
                set(15, 6, {"  bank\t-1 extra", "000", "ignored"});
            }
            auto &computer=*std::ranges::find(session.state()->companyWorld->computers,address,&SessionComputer::address);
            if (recovery) entries[18].visible=AccessLog{date,"Unknown"," ",-1,0,{}};
            computer.logs=AccessLogBank::restore(entries);
            auto snapshot=session.remoteComputerLogs(); require(bool(snapshot),"Canonical computer bank was unavailable after login");
            snapshot->logs.setSuspicious(2,0);
            require(computer.logs->entries()[2].visible->suspicious==1,"Copied log observation aliased the canonical bank");
            const auto expected=encodeSessionRecord(*session.state(),*shared->content);
            const auto securityBefore=*session.security();
            click(menuId);
            if (std::string_view(scenario)=="logs-entry-failure") {
                require(get(menuId)==menu && !get("logscreen_close") && desktop.messages().visible() && session.remotePrincipal() &&
                    encodeSessionRecord(*session.state(),*shared->content)==expected && files(home)==saved,
                    "Failed Logs preflight replaced its menu, changed evidence or revoked access");
                continue;
            }
            if (auto error = desktop.takeError()) throw std::runtime_error(*error);
            require(!desktop.messages().visible() && get("logscreen_close") && !desktop.buttons().contains(menu) &&
                get("logscreen_maintitle")->caption=="Uplink Test Machine" && get("logscreen_subtitle")->caption=="Access Logs",
                "Authenticated Logs did not replace its menu with the native titles");
            require((recovery ? row(0)->caption.ends_with("[Log Deleted]") : row(0)->caption=="23:59, 30-12-2010    From 192.0.2.7 : Event 18 é") && row(8)->caption.empty() &&
                row(14)->caption.ends_with("[Log Deleted]") && get("scrolldown logscreen_scroll"),
                "Logs lost reverse physical slots, holes, native date/action text or the visible-span scrollbar");
            if (caseName == "logs") {
                require(row(3)->caption.ends_with("000c transfered to IP bank, acc no. -1") &&
                            row(4)->caption.ends_with("Invalid log") &&
                            row(5)->caption.ends_with("Invalid TransferFROM log") &&
                            row(6)->caption.ends_with("Invalid TransferTO log") &&
                            row(7)->caption.ends_with("Invalid TransferFROM log") &&
                            row(9)->caption.ends_with("Invalid TransferTO log") &&
                            row(10)->caption.ends_with("Connection from 192.0.2.7 routed to next-host") &&
                            row(11)->caption.ends_with("Connection opened to next-host") &&
                            row(12)->caption.ends_with("Connection from 192.0.2.7 closed") &&
                            row(13)->caption.ends_with("Connection established from 192.0.2.7"),
                        "Logs changed action text, transfer bounds or raw amounts");
            }
            if (logModifier) {
                auto stop = session.prepareSecurity(SecurityEvent::EndTrace);
                session.commitSecurity(stop);
                click("hud_software"); desktop.update(now += 600);
                click("hud_swmenu 3"); desktop.update(now += 500);
                click("hud_software 0");
                const auto handle = session.tasks()->first("Log_Modifier");
                require(bool(handle), "Installed modifier did not launch through the HUD");
                const auto suffix = std::to_string(handle.instance);
                const auto original = *computer.logs;
                click("logscreen_log 0");
                if (std::string_view(scenario).ends_with("-proxy")) {
                    require(desktop.messages().visible() && session.tasks()->selected() == handle &&
                                !get("logmodifier_editor " + suffix) && *computer.logs == original &&
                                !session.security()->progress.tracing, "Proxy denial opened a modifier editor");
                    continue;
                }
                require(!session.tasks()->selected() && !session.security()->progress.tracing &&
                            session.logModifier(handle)->phase == LogModifierPhase::Editing,
                        "Modifier target did not open without starting Monitor");
                desktop.update(now += 1050);
                const auto from = "logmodifier_fromip " + suffix;
                const auto data1 = "logmodifier_data1 " + suffix;
                const auto typeButton = "logmodifier_type " + suffix;
                require(get(from) && get(from)->caption == "192.0.2.7" &&
                            get(data1)->caption == "Event 18 é", "Editor loaded the wrong physical row");
                desktop.draw();
                {
                    const auto panel = get("logmodifier_editor " + suffix)->bounds;
                    auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                        SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
                    check(bool(pixels));
                    Uint8 r, g, b, a;
                    check(SDL_ReadSurfacePixel(pixels.get(), (panel.x + 4) * pixels->w / 1024,
                                               (panel.y + 4) * pixels->h / 768, &r, &g, &b, &a));
                    require(r == 28 && g == 30 && b == 49, "Rendered modifier panel does not cover its controls");
                    check(SDL_RenderPresent(renderer.get()));
                }
                click(from); key(SDLK_ESCAPE); type("192.0.2.40");
                click(data1); key(SDLK_ESCAPE); type("192.0.2.55");
                for (int n = 0; n < 4; ++n) click(typeButton);
                require(*computer.logs == original, "Editor changed the bank before Commit");
                click("logmodifier_commit " + suffix);
                const int cost = std::string_view(scenario).ends_with("-custom") ? 2 : 50;
                require(session.logModifier(handle)->phase == LogModifierPhase::Working &&
                            session.logModifier(handle)->required == cost && !get(from) &&
                            *computer.logs == original, "Commit did not lock fields and stage selected work");
                const bool stale = std::string_view(scenario).ends_with("-stale");
                if (stale)
                    computer.logs->setSuspicious(18, 0);
                const auto beforeWork = *computer.logs;
                for (int n = 0; n < 100 && session.logModifier(handle); ++n)
                    desktop.update(now += 100);
                if (stale) {
                    require(*computer.logs == beforeWork && !get("logmodifier_progress " + suffix),
                            "Stale Modifier work overwrote the changed row");
                    continue;
                }
                if (std::string_view(scenario).ends_with("-bad-caption")) {
                    desktop.update(++now);
                    require(*computer.logs == original && !session.logModifier(handle),
                            "Failed caption published a bank change or retained the task");
                    require(desktop.messages().visible(), "Desktop did not surface the task failure");
                    continue;
                }
                auto amended = original.entries();
                auto &pair = amended.back();
                pair.visible->source = "192.0.2.40";
                pair.visible->data[0] = "192.0.2.55";
                pair.visible->type = 5;
                pair.original = pair.visible;
                require(*computer.logs == AccessLogBank::restore(amended) &&
                            row(0)->caption.ends_with("Connection from 192.0.2.40 routed to 192.0.2.55") &&
                            !get("logmodifier_progress " + suffix) && !desktop.messages().visible(),
                        "Modifier did not publish the paired edit, refresh Logs and retire");
                const auto restored = decodeSessionRecord(encodeSessionRecord(*session.state(), *shared->content),
                                                           session.state()->profile, *shared->content);
                require(restored.findComputer(address)->logs == computer.logs,
                        "Save codec changed the modified log pair");
                continue;
            }
            if (logTask) {
                auto stop=session.prepareSecurity(SecurityEvent::EndTrace); session.commitSecurity(stop);
                if (std::string_view(scenario).ends_with("-burst")) session.state()->gateway.cpus={2400};
                click("hud_software"); desktop.update(now+=600); click("hud_swmenu 3"); desktop.update(now+=500); click("hud_software 0");
                const auto handle=session.tasks()->first(recovery ? "Log_UnDeleter" : "Log_Deleter"); require(bool(handle),"HUD did not launch installed Log Deleter");
                const auto suffix=std::to_string(handle.instance),prefix=std::string(recovery ? "logundeleter_" : "logdeleter_"),progress=prefix+"progress "+suffix;
                const auto hasTask=[&] { return recovery ? bool(session.logUndeleter(handle)) : bool(session.logDeleter(handle)); };
                const auto slot=[&] { return recovery ? session.logUndeleter(handle)->slot : session.logDeleter(handle)->slot; };
                const auto completed=[&] { return recovery ? session.logUndeleter(handle)->completed : session.logDeleter(handle)->completed; };
                require(get(progress) && get(progress)->caption=="Select target log" && get(progress)->bounds.h==13 && get(progress)->bounds.w==120 &&
                    get(prefix+"title "+suffix)->tooltip==std::string("Log Deleter v")+(std::string_view(scenario)=="logs-deleter-v4" ? "4.0" : "1.0"),
                    "Log Deleter initial geometry/caption/version differs");
                const auto original=*computer.logs;
                if (reloadLogs) {
                    reload("replacement.json");
                    require(get("history 0") && session.tasks()->selected() == handle && slot() == -1,
                            "Reloading Logs consumed a selected tool");
                    click("history 0");
                    reload("original.json");
                    require(get("logscreen_log 0") && slot() == 18 && completed() == 0 && *computer.logs == original,
                            "Reloading a targeted log lost the physical slot or advanced the task");
                } else click("logscreen_log 0");
                if (logTask && std::string_view(scenario).ends_with("-proxy")) {
                    desktop.update(now+=2000);
                    require(desktop.messages().visible() && desktop.messages().text()=="Denied access by Proxy Server" &&
                        session.tasks()->selected()==handle && !session.security()->progress.tracing && *computer.logs==original,
                        "Proxy denial consumed the task, began tracing or modified evidence");
                    continue;
                }
                require(hasTask() && slot()==18 && !session.tasks()->selected() &&
                    session.security()->progress.tracing,"Log click failed to bind its physical slot and Monitor trace");
                const auto title=get(prefix+"title "+suffix);
                desktop.update(now+=100);
                require(((std::string_view(scenario).ends_with("-burst") || std::string_view(scenario)=="logs-undeleter-custom") ? slot()==-1 :
                    completed()>0 && title->bounds.y!=140),
                    "Log removal waited for its movement instead of consuming visible work");
                for (unsigned i=0;i<100 && hasTask() && slot()!=-1;++i) {
                    desktop.update(now+=100); (void)desktop.takeSoundCommands();
                }
                if (std::string_view(scenario).ends_with("-bad-caption")) {
                    desktop.update(++now);
                    require(!hasTask() && *computer.logs==original && desktop.messages().visible(),
                        "Failed completion caption published evidence or retained the task");
                    if (!recovery) {
                        const auto reference = desktop.messages().errorReference();
                        require(reference.starts_with("HE-"), "Log Deleter dialog lost its diagnostic reference");
                        std::cout << "Log Deleter dialog reference=" << reference << '\n';
                    }
                    continue;
                }
                require(hasTask() && slot()==-1 && get(progress)->bounds.w==120 &&
                    session.tasks()->selected()==handle && session.remotePrincipal(),"Log completion lost reset, progress width, pickup or authority");
                desktop.update(now+=2000);
                SDL_Event drop{}; drop.type=SDL_EVENT_MOUSE_BUTTON_UP;
                drop.button.windowID=SDL_GetWindowID(window.get()); drop.button.button=SDL_BUTTON_RIGHT;
                desktop.event(drop,++now); desktop.draw();
                if (std::string_view(scenario)=="logs-deleter-v4")
                    require(computer.logs->entries().size()==18 && row(0)->caption.ends_with("Event 17"),"Compaction did not publish its new physical tail");
                else if (recovery) {
                    auto restored=original.entries(); restored[18].visible=restored[18].original;
                    require(*computer.logs==AccessLogBank::restore(restored) && row(0)->caption.ends_with("Event 18 é"),
                        "Recovery did not copy the complete original or refresh the Logs row");
                }
                else require(computer.logs->entries()[18].visible->type==-1 &&
                    computer.logs->entries()[18].original==original.entries()[18].original && row(0)->caption.ends_with("[Log Deleted]"),
                    "Marker deletion lost the original or did not refresh the Logs row");
                require(get(progress)->caption=="Finished" && files(home)==saved && !desktop.messages().visible(),"Tool completion or storage changed unexpectedly");
                auto pixels=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);
                check(bool(pixels)); check(SDL_SaveBMP(pixels.get(),utf8(root/(recovery ? "log-undeleter.bmp" : "log-deleter.bmp")).c_str()));
                check(SDL_RenderPresent(renderer.get()));
                const auto border=get(prefix+"border "+suffix)->bounds;
                const auto red=[&](int x,int y) { Uint8 r,g,b,a;
                    check(SDL_ReadSurfacePixel(pixels.get(),x*pixels->w/1024,y*pixels->h/768,&r,&g,&b,&a)); return r; };
                require(red(border.x+4,border.y+14)>red(border.x+116,border.y+14),"Tool border reversed the native corner colors");
                click(prefix+"close "+suffix);
                require(!hasTask() && !get(progress) && session.remotePrincipal(),"Close did not retire Log Deleter independently of its page");
                continue;
            }
            const auto selectedTask=session.tasks()->selected();
            click("logscreen_log 0");
            require(session.tasks()->selected()==selectedTask && !desktop.messages().visible() &&
                encodeSessionRecord(*session.state(),*shared->content)==expected,"Read-only log targeting changed a task, evidence or grant");
            frame();
            auto pixels=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);
            check(bool(pixels));
            const auto blue = [&](int x,int y) { Uint8 r,g,b,a; check(SDL_ReadSurfacePixel(pixels.get(),x*pixels->w/1024,y*pixels->h/768,&r,&g,&b,&a)); return b; };
            require(blue(18,142)>blue(412,142) && blue(18,157)<blue(412,157),"Log gradients followed row/suspicion order instead of physical parity");
            check(SDL_SaveBMP(pixels.get(),utf8(root/"access-logs.bmp").c_str()));
            auto firstRow=row(0), thumb=get("scrollbar logscreen_scroll");
            click("scrolldown logscreen_scroll");
            require(row(0)==firstRow && row(0)->caption.ends_with("Event 17") &&
                row(14)->caption.ends_with("0c deposited from IP 7.8.9.0, acc no. 0"),"Log scrolling compacted holes or misformatted incoming transfer metadata");
            click("scrolldown logscreen_scroll");
            require(row(0)->caption.ends_with("Event 16") && row(14)->caption.ends_with("-700c transfered to IP 1.2.3.4, acc no. -50"),
                "The visible physical span or outgoing transfer wording changed");
            click("scrolldown logscreen_scroll"); require(row(0)->caption.ends_with("Event 16"),"Scrollbar extended into leading holes");
            require(encodeSessionRecord(*session.state(),*shared->content)==expected &&
                session.security()->progress==securityBefore.progress && session.security()->remaining==securityBefore.remaining,
                "Reading or scrolling logs changed evidence/RNG or the active trace");
            computer.logs->append({date,"192.0.2.7","PLAYER",1,0,{"Event 19",{}, {}}});
            const auto appended=encodeSessionRecord(*session.state(),*shared->content);
            desktop.update(++now);
            require(row(0)==firstRow && get("scrollbar logscreen_scroll")==thumb && row(0)->caption.ends_with("Event 16"),
                "Appending replaced the row/scrollbar owner or jumped a scrolled view to newest");
            if (reloadLogs) {
                reload("invalid.json");
                require(desktop.takeError().has_value() && desktop.messages().visible() && !get("partial") &&
                            row(0) == firstRow && get("scrollbar logscreen_scroll") == thumb,
                        "Failed Logs reload lost the row, scrollbar or prior controls");
                click("msgbox_close");
                reload("reset.json");
                require(desktop.takeError().value_or("").find("changed the visible position") != std::string::npos &&
                            desktop.messages().visible() && row(0) == firstRow && get("scrollbar logscreen_scroll") == thumb,
                        "Reload replaced the anchored row with the new tail");
                click("msgbox_close");
                reload("replacement.json");
                require(get("history 0") && get("history 0")->caption.ends_with("Event 16") &&
                            get("history 6")->caption.empty() && !get("logscreen_log 0"),
                        "Replacement Logs jumped to the newest entry or compacted a hole");
                reload("original.json");
                firstRow = row(0);
                thumb = get("scrollbar logscreen_scroll");
                require(firstRow->caption.ends_with("Event 16") && thumb && !get("history 0") &&
                            encodeSessionRecord(*session.state(), *shared->content) == appended,
                        "Logs reload changed evidence or lost the anchored row");
            }
            click("scrolldown logscreen_scroll"); require(row(0)->caption.ends_with("Event 16"),"Native append retained neither base offset nor scroll index");
            click("scrollup logscreen_scroll"); require(row(0)->caption.ends_with("Event 17"),"Scroll callback did not resolve the new physical tail");
            const auto pointer = [&](Uint32 kind,float logicalX,float logicalY) {
                float x,y; check(SDL_RenderCoordinatesToWindow(renderer.get(),logicalX,logicalY,&x,&y));
                SDL_Event input{}; input.type=kind;
                if (kind==SDL_EVENT_MOUSE_MOTION) {
                    input.motion.windowID=SDL_GetWindowID(window.get()); input.motion.x=x; input.motion.y=y;
                } else {
                    input.button.windowID=SDL_GetWindowID(window.get()); input.button.button=SDL_BUTTON_LEFT;
                    input.button.x=x; input.button.y=y;
                }
                desktop.event(input,++now);
            };
            pointer(SDL_EVENT_MOUSE_BUTTON_DOWN,425,250);
            pointer(SDL_EVENT_MOUSE_MOTION,425,140);
            require(row(0)->caption.ends_with("Event 19"),"Thumb grab did not reach the newest physical log");
            pointer(SDL_EVENT_MOUSE_MOTION,425,350);
            require(row(0)->caption.ends_with("Event 16") && get("scrollbar logscreen_scroll")==thumb,
                "Row refresh interrupted a continued thumb grab");
            pointer(SDL_EVENT_MOUSE_BUTTON_UP,425,250);
            require(encodeSessionRecord(*session.state(),*shared->content)==appended,"Row refresh changed saved log fields");
            auto reduced=computer.logs->entries(); reduced.resize(8); computer.logs=AccessLogBank::restore(reduced);
            desktop.update(++now);
            require(!get("scrollbar logscreen_scroll") && row(0)==firstRow && row(0)->caption.ends_with("Connection opened to next-host"),
                "Shrinking below fifteen slots retained scrolling or failed to reset to newest");
            for (auto &pair:reduced) pair.visible.reset(); computer.logs=AccessLogBank::restore(reduced); desktop.update(++now);
            for (int i=0;i<15;++i) require(row(i)->caption.empty(),"Original-only evidence leaked into the visible Logs page");
            const auto viewed=encodeSessionRecord(*session.state(),*shared->content);
            key(SDLK_ESCAPE);
            require(get(menuId) && !get("logscreen_close") && session.remotePrincipal(),"Escape failed to restore the authenticated menu");
            desktop.update(now+=1000);
            computer.logs.reset(); const auto unknown=encodeSessionRecord(*session.state(),*shared->content);
            click(menuId);
            require(get(menuId) && !get("logscreen_close") && desktop.messages().visible() &&
                encodeSessionRecord(*session.state(),*shared->content)==unknown,"Unknown evidence fabricated an empty Logs view");
            click("msgbox_close"); computer.logs=AccessLogBank::restore(reduced); click(menuId);
            require(bool(get("logscreen_close")),"Known bank did not reopen after an unavailable read");
            click("logscreen_close");
            require(get(menuId) && encodeSessionRecord(*session.state(),*shared->content)==viewed && files(home)==saved,
                "Logs Close changed authentication, world state or storage");
            require(!desktop.takeError(),"Logs controller retained an unexpected error");
            const auto retained=session.remoteComputerLogs();
            auto disconnected=session.prepareConnection({"127.0.0.1"},false,*shared->content);
            session.commitConnection(disconnected);
            const auto retired=encodeSessionRecord(*session.state(),*shared->content);
            desktop.buttons().activate(menuId);
            require(!session.remoteComputerLogs() && retained && retained->address==address &&
                retained->logs==AccessLogBank::restore(reduced) &&
                encodeSessionRecord(*session.state(),*shared->content)==retired && files(home)==saved,
                "A retired log snapshot or menu callback followed a later connection scope");
            continue;
        }
        const auto menuRow = desktop.buttons().get(firstMenuId);
        require(menuRow && menuRow->bounds.x == 140 && menuRow->bounds.y == 125,
                "Menu did not reach the native first-row position");
        if (!testMachine) {
            click("menuscreentext 7 13 128.185.0.8");
            require(!desktop.messages().visible(), "Forbidden Admin row retained input callbacks");
        }
        if (custom) {
            click(testMachine ? "menuscreentext 1 3 128.185.0.4" : "menuscreentext 3 7 128.185.0.8");
            require(!desktop.messages().visible(), "Custom denied hardware row remained active");
        }
        const auto principal = *session.remotePrincipal();
        if (reloadMenu) click("menuscreenimage 0 11 " + address);
        else click(firstMenuId);
        if (testMachine) {
            require(!desktop.messages().visible() && session.remotePrincipal() &&
                        desktop.buttons().get("fileserverscreen_file 0") && !desktop.buttons().contains(menuRow),
                    "Permitted file listing did not replace its menu");
            click("fileserverscreen_click 2 128.185.0.4");
            require(desktop.buttons().get(firstMenuId) && !desktop.buttons().get("fileserverscreen_file 0"),
                    "File Server Close did not restore the authorized menu");
        } else {
            require(!desktop.messages().visible() && session.remotePrincipal() && *session.remotePrincipal() == principal &&
                        desktop.buttons().get("news_date") && desktop.buttons().get("news_subject") &&
                        !desktop.buttons().contains(menuRow),
                    "News Server did not replace the authenticated menu with the reader");
            click("news_exit");
            require(session.remotePrincipal() && *session.remotePrincipal() == principal && desktop.buttons().get(firstMenuId) &&
                        !desktop.buttons().get("news_exit"),
                    "Exit News did not restore the same authenticated menu");
        }
        require(!desktop.takeError() && encodeSessionRecord(*session.state(), *shared->content) == world &&
                    files(home) == saved,
                "UserID/menu mutated unrelated world/storage or reported a failure");
        auto old = desktop.buttons().get(firstMenuId);
        click("worldmap_connect");
        require(!session.state()->connected && !session.remotePrincipal() && !desktop.buttons().contains(old),
                "Disconnect retained the grant or remote controls");
        require(files(home) == saved, "Disconnect unexpectedly wrote profile files");
    }
    require(matched, "No matching supported scenario ran");
    std::cout << (testMachine ? "Test-machine" : "Internal Services")
              << " connection, UserID, native prefill, default/custom "
                 "permissions, publication and "
                 "localization passed ("
              << variant << " resources, " << SDL_GetRendererName(renderer.get()) << ")\n";
}
} // namespace
int main(int argc, char *argv[]) {
    try {
        const bool testMachine = argc > 1 && std::string_view(argv[argc - 1]) == "--test-machine";
        if (testMachine) --argc;
        if (argc > 1 && std::string_view(argv[argc - 1]) == "--trace-logging") {
            --argc;
            Debug::configure({2, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Tracing)});
        }
        std::string_view only;
        if (argc > 2 && std::string_view(argv[argc - 2]) == "--scenario") {
            only = argv[argc - 1];
            argc -= 2;
        }
        if (argc != 6 && argc != 8) return 2;
        const auto path = [](const char *text) {
            const std::string_view value(text);
            return fs::path(std::u8string(value.begin(), value.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), path(argv[5]), argc == 8 ? argv[6] : "macos",
            argc == 8 ? path(argv[7]) : fs::path{}, testMachine, only);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
