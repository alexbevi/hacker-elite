// SPDX-License-Identifier: GPL-3.0-or-later
#include "debug/log.h"
#include "inspection_scenario.h"
#include "app/desktop.h"
#include "app/password_breaker_window.h"
#include "game/session_creation.h"
#include "game/task_panel_presentation.h"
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
void logScenario(Test::Scenario::DesktopInput &input, const CatalogLoginData &shared, GameSession &session,
                 const fs::path &root, const std::string &address, std::uint32_t date, bool reload) {
    using namespace Test::Scenario;
    auto host = input.bindings(shared.assets->theme, root, "logbook");
    auto &computer = *std::ranges::find(session.state()->companyWorld->computers, address, &SessionComputer::address);
    const auto security = *session.security();
    const auto selected = session.tasks()->selected();
    Snapshots<std::vector<std::uint8_t>> records;
    Snapshots<RemotePrincipal> principals;
    std::optional<AccessLogBank> detached, beforeDisconnect;
    std::optional<RemoteComputerLogs> snapshot;
    host.insert(host.end(), {
        {"record", {}, Integer, [&](Args) {
            return records.capture(encodeSessionRecord(*session.state(), *shared.content));
        }},
        {"principal", {}, Integer, [&](Args) -> std::int64_t {
            const auto *principal = session.remotePrincipal();
            return principal ? principals.capture(*principal) : 0;
        }},
        {"can_read", {}, Boolean, [&](Args) { return session.remoteComputerLogs().has_value(); }},
        {"same_task", {}, Boolean, [&](Args) { return session.tasks()->selected() == selected; }},
        {"same_trace", {}, Boolean, [&](Args) {
            return session.security()->progress == security.progress && session.security()->remaining == security.remaining;
        }},
        {"append", {String}, Nil, [&](Args a) -> ScriptValue {
            computer.logs.value().append({date, "192.0.2.7", "PLAYER", 1, 0, {text(a[0]), {}, {}}});
            return {};
        }},
        {"shrink", {Integer}, Nil, [&](Args a) -> ScriptValue {
            auto rows = computer.logs.value().entries();
            const auto count = number(a[0]);
            if (count < 0 || std::size_t(count) > rows.size()) throw std::invalid_argument("Invalid log count");
            rows.resize(count);
            computer.logs = AccessLogBank::restore(std::move(rows));
            return {};
        }},
        {"hide_rows", {}, Nil, [&](Args) -> ScriptValue {
            auto rows = computer.logs.value().entries();
            for (auto &row : rows) row.visible.reset();
            computer.logs = AccessLogBank::restore(std::move(rows));
            return {};
        }},
        {"swap_bank", {}, Nil, [&](Args) -> ScriptValue {
            detached.swap(computer.logs);
            return {};
        }},
        {"drag", {String, Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
            float x, y;
            Test::Scenario::check(SDL_RenderCoordinatesToWindow(input.renderer, number(a[1]), number(a[2]), &x, &y));
            SDL_Event event{};
            if (text(a[0]) == "move") {
                event.type = SDL_EVENT_MOUSE_MOTION;
                event.motion.windowID = SDL_GetWindowID(input.window);
                event.motion.x = x;
                event.motion.y = y;
            } else {
                event.type = text(a[0]) == "down" ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
                event.button.windowID = SDL_GetWindowID(input.window);
                event.button.button = SDL_BUTTON_LEFT;
                event.button.x = x;
                event.button.y = y;
            }
            input.desktop->event(event, ++input.now);
            return {};
        }},
        {"disconnect", {}, Nil, [&](Args) -> ScriptValue {
            beforeDisconnect = computer.logs;
            snapshot = session.remoteComputerLogs();
            auto change = session.prepareConnection({"127.0.0.1"}, false, *shared.content);
            session.commitConnection(change);
            return {};
        }},
        {"snapshot_intact", {}, Boolean, [&](Args) {
            return snapshot && snapshot->address == address && snapshot->logs == beforeDisconnect;
        }},
    });
    const auto bytes = Detail::readFile(root / "remote_logs.lua", maxScriptSourceBytes);
    ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "remote logs", std::move(host), {.hostCalls = 1024});
    const std::array<ScriptValue, 3> args{std::string(currentScenario), address, reload};
    std::get<std::monostate>(suite.invoke("run", args));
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
    for (const auto scenario : {"rankings", "rankings-bad-caption", "rankings-custom", "logs", "logs-fallback", "logs-entry-failure", "logs-denied", "logs-deleter", "logs-deleter-burst", "logs-deleter-v4", "logs-deleter-fallback", "logs-deleter-proxy", "logs-deleter-bad-caption", "logs-undeleter", "logs-undeleter-burst", "logs-undeleter-proxy", "logs-undeleter-bad-caption", "logs-undeleter-fallback", "logs-undeleter-custom",
                                "logs-deleter-layout", "logs-undeleter-layout",
                                "logs-deleter-replacement-bad-caption", "logs-deleter-notice-failure-bad-caption",
                               "logs-modifier", "logs-modifier-custom", "logs-modifier-proxy", "logs-modifier-bad-caption", "logs-modifier-bad-progress",
                                "logs-modifier-stale", "logs-modifier-close", "logs-modifier-keep-editor",
                                "logs-modifier-layout", "logs-modifier-retained", "logs-modifier-target-denied",
                                "password",
                                "password-custom",
                                "password-fallback",
                                "password-stale",
                                "password-recreate",
                                "password-unicode",
                                "password-long",
                                "password-window-failure",
                                "password-keep-work",
                                "password-reload",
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
                                "tracker-reload",
                                "tracker-pause",
                                "tracker-zero-cpu",
                                "tracker-window-failure",
                                "tracker-caption-failure",
                                "tracker-update-failure",
                                "tracker-replacement",
                                "tracker-rule-failure",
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
        const bool rankings = caseName.starts_with("rankings");
        if (rankings == testMachine) continue;
        const bool logs = std::string_view(scenario).starts_with("logs");
        const bool recovery=std::string_view(scenario).starts_with("logs-undeleter");
        const bool logTask=recovery || std::string_view(scenario).starts_with("logs-deleter");
        const bool replacementLogPanel = logTask && caseName.ends_with("-layout");
        if (replacementLogPanel && !retail.empty()) continue;
        const bool logModifier=std::string_view(scenario).starts_with("logs-modifier");
        const bool password = std::string_view(scenario).starts_with("password");
        const bool tracker = std::string_view(scenario).starts_with("tracker-");
        const bool caughtTracker = std::string_view(scenario).starts_with("tracker-caught-");
        const float trackerVersion = std::string_view(scenario) == "tracker-v1"   ? 1.f
                                     : std::string_view(scenario) == "tracker-v3" ? 3.f
                                     : std::string_view(scenario) == "tracker-v4" ? 4.f
                                                                                  : 2.f;
        const bool tracing = std::string_view(scenario).starts_with("password-trace-");
        const bool bounced = logTask || logModifier || std::string_view(scenario) == "password-trace-bounced" ||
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
        if (std::string_view(scenario) == "tracker-window-failure" && !retail.empty()) continue;
        if (std::string_view(scenario) == "password-window-failure" && !retail.empty()) continue;
        matched = true;
        const auto home = root / (std::string(scenario) + "-profiles");
        fs::create_directory(home);
        const bool specialPassword = caseName == "password-unicode" || caseName == "password-long";
        const bool replacementPanel = caseName == "password-custom";
        const bool custom = replacementPanel || specialPassword;
        const bool fallback = caseName.ends_with("-fallback");
        std::vector<std::string> args{"test",       "--login",  variant,      utf8(retail.empty() ? root : retail),
                                      utf8(data),   utf8(base), "--profiles", utf8(home),
                                      "--fallback", utf8(font), "--locale",   fallback ? "fr" : "en"};
        if (custom && !specialPassword)
            args.insert(args.end(), {"--pack", utf8(examples / "org.example.authentication")});
        if (specialPassword || caseName == "password-translated" || caseName == "password-keep-work")
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        if (password && custom) args.insert(args.end(), {"--pack", utf8(examples / "org.example.password-breaker")});
        if (replacementPanel) args.insert(args.end(), {"--pack", utf8(root / "password-panel")});
        if (customTrace) args.insert(args.end(), {"--pack", utf8(root / "password-trace-custom")});
        if (failedTraceView || std::string_view(scenario) == "logs-entry-failure" || std::string_view(scenario) == "logs-denied" || std::string_view(scenario)=="logs-deleter-bad-caption" || std::string_view(scenario)=="logs-undeleter-bad-caption" || std::string_view(scenario)=="logs-undeleter-custom")
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        const bool replacementNotice = caseName == "logs-deleter-replacement-bad-caption";
        const bool failedNotice = caseName == "logs-deleter-notice-failure-bad-caption";
        if (replacementNotice || failedNotice)
            args.insert(args.end(), {"--pack", utf8(root / "logs-deleter-bad-caption"), "--pack", utf8(root / scenario)});
        if (logModifier && (caseName.ends_with("-custom") || caseName.ends_with("-bad-caption") ||
                            caseName == "logs-modifier-bad-progress" ||
                            caseName == "logs-modifier-keep-editor" || caseName == "logs-modifier-retained" ||
                            caseName == "logs-modifier-target-denied"))
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        const bool standaloneModifierRule = caseName == "logs-modifier-target-denied" ||
                                            caseName == "logs-modifier-retained";
        if (standaloneModifierRule)
            args.insert(args.end(), {"--pack", utf8(root / "logs-modifier-custom")});
        if (caseName == "tracker-caption-failure" || caseName == "tracker-update-failure" ||
            caseName == "tracker-replacement" || caseName == "tracker-rule-failure")
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        if (caseName == "rankings-custom") args.insert(args.end(), {"--pack", utf8(examples / "standings")});
        if (caseName == "rankings-bad-caption") args.insert(args.end(), {"--pack", utf8(root / scenario)});
        const bool reloadRankings = retail.empty() && caseName == "rankings";
        const bool reloadLogs = retail.empty() && testMachine && (caseName == "logs" || caseName == "logs-deleter");
        fs::path preview;
        if (reloadLogs) preview = root / "logbook";
        if (reloadRankings) preview = root / "podium";
        if (caseName == "tracker-reload") preview = root / "trace-reload";
        if (!preview.empty()) args.insert(args.end(), {"--pack", utf8(preview), "--dev-pack", utf8(base)});
        if (caseName == "logs-modifier-layout")
            args.insert(args.end(), {"--pack", utf8(root / "modifier-service-input")});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (replacementLogPanel) shared->developmentPacks = {base, root / (recovery ? "log-undeleter-layout" : "log-deleter-layout")};
        if (caseName == "logs-modifier-layout")
            shared->developmentPacks = {base, root / "modifier-layout", root / "modifier-service-input"};
        if (caseName == "password-reload") shared->developmentPacks = {base, root / "password-view-reload"};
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
        if (bounced) {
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
        if (testMachine) {
            require(session.state()->connected && session.state()->route.back() == address &&
                        !session.remotePrincipal() && desktop.buttons().get("messagescreen_click 1 128.185.0.4") &&
                        !desktop.buttons().get("useridscreen_name"),
                    "Test connection bypassed its native welcome page");
            if (bounced)
                require(session.state()->route ==
                            (caughtTracker ? std::vector<std::string>{"127.0.0.1", "458.615.48.651", "234.773.0.666",
                                                                      "128.185.0.8", address}
                                           : std::vector<std::string>{"127.0.0.1", "128.185.0.8", address}),
                        "Test-machine connection discarded the chosen bounce route");
            desktop.update(now += 2000);
            click("messagescreen_click 1 128.185.0.4");
        }
        require(session.state()->connected && session.state()->route.back() == address && !session.remotePrincipal() &&
                    desktop.buttons().get("useridscreen_name") && desktop.buttons().get("useridscreen_code") &&
                    !desktop.messages().visible(),
                "Real connection did not reach the unauthenticated UserID gate");
        require(desktop.buttons().get("useridscreen_name")->caption.empty() &&
                    desktop.buttons().get("useridscreen_code")->caption.empty(),
                "UserID fields were not initially empty");
        if (logs) require(!session.remoteComputerLogs(),"Unauthenticated connection exposed computer logs");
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
            Test::Scenario::DesktopInput input{renderer.get(), window.get(), &desktop, now, {}};
            std::optional<ScriptProgram> trackerScenario;
            if (caseName == "tracker-reload") {
                const auto before = *session.traceTracker(task);
                const TaskClock probe = [sample = now + 100] { return sample; };
                constexpr TaskPanelSignalStyle probeStyle{100, .8f, .7f};
                const float phase = before.highlight(probe, true, probeStyle);
                const auto source = Detail::readFile(root / "trace_tracker_reload.lua", maxScriptSourceBytes);
                auto bindings = input.bindings(shared->assets->theme, root, "trace-reload");
                bindings.push_back({"audio_enabled", {}, ScriptKind::Boolean, [&](auto) {
                    const auto *tracker = session.traceTracker(task);
                    require(tracker, "Trace Tracker is no longer live");
                    return tracker->audio;
                }});
                trackerScenario.emplace(std::string(source.begin(), source.end()), "trace_tracker_reload.lua",
                                        std::move(bindings));
                trackerScenario->invoke("reload", std::array<ScriptValue, 1>{suffix});
                now = input.now;
                const auto *after = session.traceTracker(task);
                require(after && !after->audio && after->caption == before.caption && after->value == before.value &&
                            after->estimate == before.estimate && after->highlight(probe, true, probeStyle) == phase,
                        "Tracker reload changed the observer's sampled state or beep phase");
            }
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
            if (caseName == "tracker-update-failure" || caseName == "tracker-rule-failure") {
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
            const auto expected = caseName == "tracker-replacement" ? TraceTrackerCaption::Seconds
                                  : trackerVersion == 1   ? TraceTrackerCaption::Imminent
                                  : trackerVersion == 2 ? TraceTrackerCaption::Percentage
                                  : trackerVersion == 3 ? TraceTrackerCaption::Seconds
                                                        : TraceTrackerCaption::Estimate;
            require(session.traceTracker(task)->caption == expected && !session.traceTracker(task)->audio,
                    "Version caption or retained mute differs after a real trace hop");
            if (caseName == "tracker-replacement")
                require(desktop.buttons().get(body)->caption == caption("status.seconds", {{"seconds", std::int64_t(42)}}),
                        "The live Tracker ignored the replacement caption");
            else if (trackerVersion == 2)
                require(desktop.buttons().get(body)->caption ==
                            caption("status.percentage", {{"percentage", std::int64_t(50)}}),
                        "Percentage caption lost its named integer argument or locale");
            if (customTrace) require(session.state()->randomSeed == seed, "Custom tracker path consumed default RNG");
            (void)desktop.takeSoundCommands();
            desktop.update(now += 10000);
            for (const auto &command : desktop.takeSoundCommands())
                if (const auto *play = std::get_if<PlaySound>(&command))
                    require(play->resource != "sounds/tracebleep.wav" && play->resource != "sounds/trace-reload.wav",
                            "Muted tracker emitted a beep");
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
                    const auto displayBlue = [&](int x) {
                        Uint8 r, g, b, a;
                        check(SDL_ReadSurfacePixel(pixels.get(), x * pixels->w / 1024, 754 * pixels->h / 768,
                                                   &r, &g, &b, &a));
                        return int(b);
                    };
                    require(displayBlue(1006) - displayBlue(911) >= 25,
                            "Tracker display lost its opposed translucent gradient");
                }
            }
            if (trackerScenario) {
                input.now = now;
                trackerScenario->invoke("retire", std::array<ScriptValue, 1>{suffix});
                now = input.now;
            } else {
                click("tracetracker_close " + suffix);
            }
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
                    *renderer, *shared, desktop.buttons(), desktop.messages(), session, task, hiddenSounds,
                    "hacker-elite:password-panel", [](const ContentSet &, TaskWindowAction) { return false; });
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
            const auto inspectPanel = [&](const std::string &phase) {
                const Test::InspectionScenario panel(*renderer, *window, root, "password_panel.lua");
                now = panel(phase, desktop, *shared, now, {
                    {"instance", {}, ScriptKind::String, [&](auto) { return std::to_string(task.instance); }},
                    {"replacement", {}, ScriptKind::Boolean, [&](auto) { return replacementPanel; }},
                });
            };
            if (replacementPanel || caseName == "password") inspectPanel("waiting");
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
            if (replacementPanel || caseName == "password") inspectPanel("targeted");
            if (caseName == "password-reload") {
                const auto reloadPanel = [&](std::string_view phase) {
                    const auto before = *session.passwordBreaker(task);
                    const auto random = session.state()->randomSeed;
                    const auto selected = session.tasks()->selected();
                    const Test::InspectionScenario panel(*renderer, *window, root, "password_panel.lua");
                    now = panel(std::string(phase), desktop, *shared, now, {
                        {"instance", {}, ScriptKind::String, [&](auto) { return std::to_string(task.instance); }},
                        {"same_task", {}, ScriptKind::Boolean, [&](auto) {
                            const auto *current = session.passwordBreaker(task);
                            return current && current->targeted == before.targeted && current->progress == before.progress &&
                                   session.tasks()->selected() == selected && session.state()->randomSeed == random;
                        }},
                    });
                };
                reloadPanel("reload_targeted");
                for (unsigned frame = 0; frame < 10 && desktop.buttons().get(body)->caption == waiting; ++frame)
                    desktop.update(now += 100);
                require(desktop.buttons().get(body)->caption != waiting,
                        "Password panel reload fixture did not publish visible work");
                reloadPanel("reload_working");
                require(files(home) == saved, "Password panel reload wrote profile data");
            }
            if (caseName == "password-keep-work") {
                const auto controls = desktop.buttons().get(body);
                click("passwordbreaker_close " + std::to_string(task.instance));
                require(session.passwordBreaker(task) && session.passwordBreaker(task)->targeted &&
                            desktop.buttons().get(body) == controls && !desktop.takeError(),
                        "Ignored Close lost the active task or its controls");
            }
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
                        require(play->gain == (replacementPanel ? .40f : .25f), "Character lock cue has the wrong selected gain");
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
        click("useridscreen_name");
        type(testMachine ? "admin" : "Agent");
        key(SDLK_TAB);
        type(testMachine ? "rosebud" : secret);
        click("useridscreen_proceed");
        require(session.remotePrincipal() && desktop.buttons().get("menuscreen_subtitle"),
                "Failed to open the authenticated menu");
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
        desktop.update(now += 1000);
        frame();
        if (logs) {
            const auto get = [&](std::string_view id) { return desktop.buttons().get(id); };
            const auto row = [&](int n) { const auto b=get("logscreen_log "+std::to_string(n)); require(bool(b),"Log row is absent"); return b; };
            const std::string menuId="menuscreentext 1 3 128.185.0.4";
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
            if (caseName != "logs-denied") {
                auto snapshot = session.remoteComputerLogs();
                require(bool(snapshot), "Canonical computer bank was unavailable after login");
                snapshot->logs.setSuspicious(2, 0);
                require(computer.logs->entries()[2].visible->suspicious == 1, "Snapshot aliased the canonical bank");
            }
            if (!logTask && !logModifier) {
                Test::Scenario::DesktopInput input{renderer.get(), window.get(), &desktop, now, {}};
                logScenario(input, *shared, session, root, address, date, reloadLogs);
                require(files(home) == saved, "Inspecting Logs wrote storage");
                continue;
            }
            const auto menu = get(menuId);
            click(menuId);
            if (auto error = desktop.takeError()) throw std::runtime_error(*error);
            require(!desktop.messages().visible() && get("logscreen_close") && !desktop.buttons().contains(menu) &&
                get("logscreen_maintitle")->caption=="Uplink Test Machine" && get("logscreen_subtitle")->caption=="Access Logs",
                "Authenticated Logs did not replace its menu with the native titles");
            require((recovery ? row(0)->caption.ends_with("[Log Deleted]") : row(0)->caption=="23:59, 30-12-2010    From 192.0.2.7 : Event 18 é") && row(8)->caption.empty() &&
                row(14)->caption.ends_with("[Log Deleted]") && get("scrolldown logscreen_scroll"),
                "Logs lost reverse physical slots, holes, native date/action text or the visible-span scrollbar");
            if (logModifier) {
                auto stop = session.prepareSecurity(SecurityEvent::EndTrace);
                session.commitSecurity(stop);
                click("hud_software"); desktop.update(now += 600);
                click("hud_swmenu 3"); desktop.update(now += 500);
                click("hud_software 0");
                const auto handle = session.tasks()->first("Log_Modifier");
                require(bool(handle), "Installed modifier did not launch through the HUD");
                const auto suffix = std::to_string(handle.instance);
                const auto inspectModifier = [&](const std::string &step) {
                    const Test::InspectionScenario editor(*renderer, *window, root, "log_modifier_layout.lua");
                    now = editor(step, desktop, *shared, now, {
                        {"instance", {}, ScriptKind::String, [&](auto) { return suffix; }},
                        {"speed", {ScriptKind::Integer}, ScriptKind::Nil, [&](auto args) -> ScriptValue {
                            session.state()->speed = Test::Scenario::number(args[0]);
                            return {};
                        }},
                        {"completed", {}, ScriptKind::Integer, [&](auto) {
                            const auto *work = session.logModifier(handle);
                            require(work, "Log Modifier work disappeared during inspection");
                            return std::int64_t(work->required) - work->remaining;
                        }},
                    });
                };
                if (caseName == "logs-modifier") inspectModifier("opening");
                const auto original = *computer.logs;
                click("logscreen_log 0");
                if (std::string_view(scenario).ends_with("-proxy")) {
                    require(desktop.messages().visible() && session.tasks()->selected() == handle &&
                                !get("logmodifier_editor " + suffix) && *computer.logs == original &&
                                !session.security()->progress.tracing, "Proxy denial opened a modifier editor");
                    continue;
                }
                if (caseName == "logs-modifier-target-denied") {
                    const auto *tool = session.logModifier(handle);
                    require(tool && tool->phase == LogModifierPhase::Target && !session.tasks()->selected() &&
                                !session.security()->progress.tracing && *computer.logs == original,
                            "Selected admission denial changed the task or target world");
                    inspectModifier("target_denied");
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
                if (caseName == "logs-modifier-layout") {
                    inspectModifier("reload");
                    inspectModifier("editor_ids");
                    inspectModifier("service_assignment");
                    inspectModifier("reload_policies");
                    inspectModifier("visibility");
                    require(session.logModifier(handle) && session.logModifier(handle)->phase == LogModifierPhase::Editing &&
                                *computer.logs == original, "Reload changed the accepted draft or its source");
                }
                if (caseName == "logs-modifier-close" || caseName == "logs-modifier-keep-editor") {
                    const bool keepEditor = caseName == "logs-modifier-keep-editor";
                    const Test::InspectionScenario editor(*renderer, *window, root, "log_modifier_close.lua");
                    now = editor(keepEditor ? "keep" : "close", desktop, *shared, now, {
                        {"instance", {}, ScriptKind::String, [&](auto) { return suffix; }},
                    });
                    require(*computer.logs == original, "Closing the editor published a pending draft");
                    if (!keepEditor) {
                        require(!session.logModifier(handle), "Accepted close retained the editor task");
                        continue;
                    }
                    require(session.logModifier(handle) && session.logModifier(handle)->phase == LogModifierPhase::Editing,
                            "Ignored close changed the editing phase");
                }
                if (caseName == "logs-modifier") inspectModifier("keyboard_commit");
                else click("logmodifier_commit " + suffix);
                const int cost = caseName == "logs-modifier-custom" || standaloneModifierRule ? 2 : 50;
                require(session.logModifier(handle)->phase == LogModifierPhase::Working &&
                            session.logModifier(handle)->required == cost && !get(from) &&
                            *computer.logs == original, "Commit did not lock fields and stage selected work");
                if (caseName == "logs-modifier-layout") inspectModifier("working");
                if (caseName == "logs-modifier") inspectModifier("default_working");
                const bool stale = std::string_view(scenario).ends_with("-stale");
                if (stale)
                    computer.logs->setSuspicious(18, 0);
                const auto beforeWork = *computer.logs;
                for (int n = 0; n < 100 && session.logModifier(handle) &&
                     session.logModifier(handle)->phase != LogModifierPhase::Finished; ++n)
                    desktop.update(now += 100);
                if (stale) {
                    require(*computer.logs == beforeWork && !get("logmodifier_progress " + suffix),
                            "Stale Modifier work overwrote the changed row");
                    continue;
                }
                if (caseName.ends_with("-bad-caption") || caseName == "logs-modifier-bad-progress") {
                    desktop.update(++now);
                    require(*computer.logs == original && !session.logModifier(handle),
                            "Failed presentation published a bank change or retained the task");
                    require(desktop.messages().visible(), "Desktop did not surface the task failure");
                    continue;
                }
                require(session.logModifier(handle) &&
                            session.logModifier(handle)->phase == LogModifierPhase::Finished,
                        "Modifier did not keep the finished frame after publishing work");
                if (caseName == "logs-modifier-layout") inspectModifier("finished");
                if (caseName == "logs-modifier-retained") {
                    const auto accepted = *computer.logs;
                    inspectModifier("retained");
                    require(*computer.logs == accepted, "Retained work changed the accepted log pair");
                } else {
                    inspectModifier("retired");
                }
                require(!session.logModifier(handle), "Modifier retained its registered task after retirement or Close");
                auto amended = original.entries();
                auto &pair = amended.back();
                pair.visible->source = "192.0.2.40";
                pair.visible->data[0] = "192.0.2.55";
                pair.visible->type = 5;
                pair.original = pair.visible;
                require(*computer.logs == AccessLogBank::restore(amended) &&
                            row(0)->caption.ends_with("Connection from 192.0.2.40 routed to 192.0.2.55") &&
                            !desktop.messages().visible(),
                        "Modifier did not publish the paired edit, refresh Logs and retire");
                const auto restored = decodeSessionRecord(encodeSessionRecord(*session.state(), *shared->content),
                                                           session.state()->profile, *shared->content);
                require(restored.findComputer(address)->logs == computer.logs,
                        "Save codec changed the modified log pair");
                continue;
            }
            if (logTask) {
                auto stop=session.prepareSecurity(SecurityEvent::EndTrace); session.commitSecurity(stop);
                const bool badCaption = caseName.ends_with("-bad-caption");
                if (caseName.ends_with("-burst") || badCaption) session.state()->gateway.cpus={2400};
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
                    reload("routing.json");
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
                if (badCaption) {
                    desktop.update(++now);
                    require(!hasTask() && *computer.logs==original && desktop.messages().visible(),
                        "Failed intermediate caption published evidence or retained the task");
                    if (!recovery) {
                        const auto reference = desktop.messages().errorReference();
                        require(reference.starts_with("HE-"), "Log Deleter dialog lost its diagnostic reference");
                        const auto noticeTitle = get("msgbox_title");
                        const auto expectedTitle = replacementNotice ? "Deletion paused" :
                            failedNotice ? "Action failed" : "Log Deleter stopped";
                        require(noticeTitle && noticeTitle->caption == expectedTitle, "Incorrect task failure title");
                        desktop.messages().update(now + 10000);
                        const auto expectedBody = replacementNotice ? "Review the saved log before retrying." :
                            failedNotice ? "Check the enabled content packs, then restart the game." :
                                           "Check the target's current logs before retrying.";
                        require(desktop.messages().text() == expectedBody, "Incorrect task failure body");
                        if (failedNotice) {
                            const auto error = desktop.takeError();
                            require(error && error->find("task-failure-notice: Task failure notice selection failed") != error->npos &&
                                        error->find("private-task-notice-marker") == error->npos,
                                    "Failed notice selection did not retain a safe diagnostic");
                        }
                        std::cout << "Log Deleter dialog reference=" << reference << '\n';
                    }
                    continue;
                }
                require(((std::string_view(scenario).ends_with("-burst") || std::string_view(scenario)=="logs-undeleter-custom") ? slot()==-1 :
                    completed()>0 && title->bounds.y!=140),
                    "Log removal waited for its movement instead of consuming visible work");
                const auto inspectPanel = [&](const std::string &phase) {
                    const Test::InspectionScenario panel(*renderer, *window, root, "log_tool_window.lua");
                    now = panel(phase, desktop, *shared, now, {
                        {"instance", {}, ScriptKind::String, [&](auto) { return suffix; }},
                        {"prefix", {}, ScriptKind::String, [&](auto) { return prefix; }},
                        {"completed", {}, ScriptKind::Integer, [&](auto) { return std::int64_t(completed()); }},
                        {"set_speed", {ScriptKind::Integer}, ScriptKind::Nil, [&](auto a) -> ScriptValue {
                            session.state()->speed = Test::Scenario::number(a[0]);
                            return {};
                        }},
                        {"progress_width", {ScriptKind::Integer}, ScriptKind::Integer, [&](auto a) {
                            const auto required = recovery ? session.logUndeleter(handle)->required : session.logDeleter(handle)->required;
                            return std::int64_t(fileTaskProgressWidth(required, completed(), Test::Scenario::number(a[0])));
                        }},
                    });
                };
                if (replacementLogPanel) inspectPanel("reload");
                for (unsigned i=0;i<100 && hasTask() && slot()!=-1;++i) {
                    desktop.update(now+=100); (void)desktop.takeSoundCommands();
                }
                require(hasTask() && slot()==-1 && get(progress)->bounds.w==(replacementLogPanel ? 150 : 120) &&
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
                require(get(progress)->caption==(replacementLogPanel ? "Work ready" : "Finished") && files(home)==saved && !desktop.messages().visible(),"Tool completion or storage changed unexpectedly");
                auto pixels=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);
                check(bool(pixels)); check(SDL_SaveBMP(pixels.get(),utf8(root/(recovery ? "log-undeleter.bmp" : "log-deleter.bmp")).c_str()));
                check(SDL_RenderPresent(renderer.get()));
                const auto border=get(prefix+"border "+suffix)->bounds;
                const auto red=[&](int x,int y) { Uint8 r,g,b,a;
                    check(SDL_ReadSurfacePixel(pixels.get(),x*pixels->w/1024,y*pixels->h/768,&r,&g,&b,&a)); return r; };
                require(red(border.x+4,border.y+14)>red(border.x+116,border.y+14),"Tool border reversed the native corner colors");
                if (replacementLogPanel) inspectPanel("retarget");
                click(prefix+"close "+suffix);
                require(!hasTask() && !get(progress) && session.remotePrincipal(),"Close did not retire Log Deleter independently of its page");
                continue;
            }
        }
    }
    require(matched, "No matching supported scenario ran");
    std::cout << (testMachine ? "Test-machine" : "Internal Services")
              << " controller checks passed ("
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
