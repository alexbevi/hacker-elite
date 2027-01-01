// SPDX-License-Identifier: GPL-3.0-or-later
#include "inspection_scenario.h"
#include "debug/session_encoding.h"
#include "software_market_world_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "sdl_wide_main.h"
#include <algorithm>
#include <iostream>
#include <map>

using namespace HackerElite;
namespace {
void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
std::string utf8(const std::filesystem::path &path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}
using Files = std::map<std::filesystem::path, std::pair<std::vector<std::uint8_t>, std::filesystem::file_time_type>>;
Files diskSnapshot(const std::filesystem::path &root) {
    Files result;
    for (const auto &entry : std::filesystem::recursive_directory_iterator(root))
        if (entry.is_regular_file())
            result[entry.path().lexically_relative(root)] = {Detail::readFile(entry.path(), 4 * 1024 * 1024),
                                                             entry.last_write_time()};
    return result;
}
void run(const std::filesystem::path &root, const std::filesystem::path &data, const std::filesystem::path &base,
         const std::filesystem::path &font, const std::filesystem::path &examples, std::string variant,
         const std::filesystem::path &retail) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Software market", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    Test::InspectionScenario diagram(*renderer, *window, root, "connection_analysis.lua");
    for (const auto scenario :
         {"default", "shop", "custom", "fallback", "translated", "bad-entry", "bad-feedback", "rule-error", "discount", "access",
          "overdraft", "bad-fine-row", "analysis", "bypass-custom", "bypass-transition", "alternate-analysis", "analysis-reload", "dictionary",
          "bypass-window-default", "bypass-window-replacement", "bypass-window-reload", "bypass-target-policy",
          "bypass-window-placement-default", "bypass-window-placement-custom", "bypass-window-motion",
          "bypass-connection-default", "bypass-connection-custom", "toolbar-rejected-purchase", "toolbar-hidden-purchase"}) {
        const std::string test = scenario;
        std::cout << "Checking " << test << '\n';
        const bool bypassWindows = test.starts_with("bypass-window-");
        const bool bypassConnection = test.starts_with("bypass-connection-");
        const bool analysis = test == "analysis" || test == "bypass-custom" || test == "bypass-transition" || test == "alternate-analysis" ||
                              test == "analysis-reload" || test == "bypass-target-policy" || bypassWindows || bypassConnection ||
                              test.starts_with("toolbar-");
        const auto home = root / (test + "-profiles");
        std::filesystem::create_directory(home);
        std::vector<std::string> arguments{"test",       "--login",  variant,      utf8(retail.empty() ? root : retail),
                                           utf8(data),   utf8(base), "--profiles", utf8(home),
                                           "--fallback", utf8(font), "--locale",   test == "fallback" ? "fr" : "en"};
        if (test == "shop")
            arguments.insert(arguments.end(), {"--pack", utf8(root / "shop"), "--dev-pack", utf8(base)});
        if (test == "discount")
            arguments.insert(arguments.end(), {"--pack", utf8(examples / "reserved-slot")});
        if (test == "shop") arguments.insert(arguments.end(), {"--pack", utf8(root / "discount")});
        if (test == "custom")
            arguments.insert(arguments.end(), {"--pack", utf8(examples / "org.example.software-market")});
        if (test == "translated" || test == "bad-entry" || test == "bad-feedback" || test == "rule-error" || test == "discount" ||
            test == "overdraft" || test == "bad-fine-row" || test == "bypass-custom" || test == "bypass-transition" ||
            test == "alternate-analysis" || test.starts_with("toolbar-") ||
            test == "bypass-window-replacement" || test == "bypass-target-policy" ||
            test == "bypass-window-placement-custom" || test == "bypass-window-motion" || test == "bypass-connection-custom")
            arguments.insert(arguments.end(), {"--pack", utf8(root / test)});
        if (test == "bypass-window-replacement")
            arguments.insert(arguments.end(), {"--pack", utf8(root / "bypass-panel")});
        std::vector<char *> argv;
        for (auto &value : arguments)
            argv.push_back(value.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (test == "analysis-reload" || test == "bypass-window-reload" || test == "bypass-window-motion")
            shared->developmentPacks = {base, root / test};
        OnboardingProfile profile{{"Agent", "market-page-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot create shop profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(*shared->content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                          SessionRandom(12345));
        state.bootComplete = true;
        if (test == "default") Test::addFinancialMarketWorld(state);
        if (analysis) {
            Test::addFinancialMarketWorld(state);
            auto market = std::ranges::find(state.companyWorld->computers, "128.185.0.8", &SessionComputer::address);
            market->security.systems = {{1, 5, true, false}, {2, 5, true, false}, {4, 5, true, false}};
            state.account.balance = 25000;
        }
        if (test == "discount") state.account.balance = 1000;
        if (test == "overdraft" || test == "bad-fine-row") {
            Test::addFinancialMarketWorld(state);
            state.account.balance = 1000;
        }
        shared->sessions->save(state, *shared->content);
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        const auto disk = diskSnapshot(home);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        std::uint32_t now = 1000;
        const auto button = [&](std::string_view id) {
            auto b = desktop.buttons().get(id);
            if (!b)
                throw std::runtime_error(test + ": missing " + std::string(id) + ": " +
                                         desktop.takeError().value_or("no controller error"));
            return b;
        };
        const auto click = [&](std::string_view id, int dx = 1, int dy = 1) {
            const auto b = button(id);
            float x, y;
            check(SDL_RenderCoordinatesToWindow(renderer.get(), float(b->bounds.x + dx), float(b->bounds.y + dy), &x, &y));
            SDL_Event e{};
            e.type = SDL_EVENT_MOUSE_MOTION;
            e.motion.windowID = SDL_GetWindowID(window.get());
            e.motion.x = x;
            e.motion.y = y;
            desktop.event(e, ++now);
            e = {};
            e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
            e.button.windowID = SDL_GetWindowID(window.get());
            e.button.button = SDL_BUTTON_LEFT;
            e.button.x = x;
            e.button.y = y;
            desktop.event(e, ++now);
            e.type = SDL_EVENT_MOUSE_BUTTON_UP;
            desktop.event(e, ++now);
        };
        const auto advance = [&](std::uint32_t elapsed) {
            desktop.update(now += elapsed);
            desktop.draw();
            check(SDL_RenderPresent(renderer.get()));
        };
        const auto snapshot = [&] { return encodeSessionRecord(*session.state(), *shared->content); };
        const auto memoryRed = [&] {
            desktop.draw();
            auto surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
            check(bool(surface));
            Uint8 red, green, blue, alpha;
            check(SDL_ReadSurfacePixel(surface.get(), 800 * surface->w / 1024, 237 * surface->h / 768, &red, &green,
                                       &blue, &alpha));
            return red;
        };
        click("okbutton 0 0 127.0.0.1");
        advance(1000);
        const auto link = std::ranges::find(session.state()->links, "128.185.0.8");
        require(link != session.state()->links.end(), "Missing real Internal Services link");
        click("linksscreen_link " + std::to_string(link - session.state()->links.begin()));
        for (unsigned i = 0; i < 15 && desktop.buttons().get("dialler.number"); ++i)
            advance(110);
        click("useridscreen_code 0");
        advance(5000);
        click("useridscreen_proceed");
        advance(1500);
        require(session.remotePrincipal() && session.permitsRemote(RemoteOperation::PurchaseSoftware),
                "Real login did not grant shop access");
        const auto menu = button("menuscreentext 2 6 128.185.0.8");
        const auto beforeEntry = snapshot();
        click(menu->id());
        if (test == "bad-entry") {
            require(desktop.messages().visible() && desktop.buttons().get(menu->id()) == menu &&
                        !desktop.buttons().get("swsales_accept") && snapshot() == beforeEntry,
                    "Failed market preflight replaced its menu or changed state");
            click("msgbox_close");
            (void)desktop.takeError();
            click("menuscreentext 0 11 128.185.0.8");
            require(desktop.buttons().get("news_exit") && !desktop.messages().visible() && session.remotePrincipal(),
                    "Failed market entry blocked the News reader");
            require(diskSnapshot(home) == disk, "Failed market entry wrote storage");
            continue;
        }
        if (desktop.messages().visible() || desktop.buttons().get(menu->id()))
            throw std::runtime_error("Market entry failed: " + desktop.takeError().value_or("no diagnostic"));
        if (test == "shop") {
            const auto key = [&](SDL_Keycode code) {
                SDL_Event event{};
                event.type = SDL_EVENT_KEY_DOWN;
                event.key.windowID = SDL_GetWindowID(window.get());
                event.key.key = code;
                desktop.event(event, ++now);
            };
            const auto original = button("SWsale 22");
            std::filesystem::copy_file(root / "replacement.json", root / "shop/manifest.json",
                                       std::filesystem::copy_options::overwrite_existing);
            key(SDLK_F5);
            const auto offer = button("offer_0");
            require(!desktop.buttons().contains(original) && offer->bounds.x == 32 && offer->bounds.y == 80 &&
                        offer->caption.starts_with("1500c    Password_Breaker") && !desktop.buttons().get("offer_1"),
                    "Replacement did not control visible range, columns and layout");
            click("offer_0");
            advance(20);
            require(button("details")->caption == "Password_Breaker", "Edited description or reveal timing was ignored");
            click("reject");
            desktop.takeSoundCommands();
            key(SDLK_RETURN);
            const auto error = desktop.takeError().value_or("no error");
            if (error.find("rejected checkout preview") == error.npos)
                throw std::runtime_error("Unexpected checkout error: " + error);
            require(desktop.messages().visible() && desktop.buttons().contains(offer) &&
                        button("details")->caption == "Password_Breaker" && desktop.takeSoundCommands().empty() &&
                        snapshot() == beforeEntry && diskSnapshot(home) == disk,
                    "Rejected preview published feedback, debit, sound or storage");
            click("msgbox_close");
            std::filesystem::copy_file(root / "routing.json", root / "shop/manifest.json",
                                       std::filesystem::copy_options::overwrite_existing);
            key(SDLK_F5);
            key(SDLK_SPACE);
            require(snapshot() == beforeEntry, "Reload retained a purchase selection");
            click("offer_0");
            key(SDLK_RETURN);
            require(snapshot() == beforeEntry, "Reload retained the previous checkout key");
            session.state()->gateway.upgrades.push_back("HUD_MapShowTrace");
            advance(1);
            advance(1);
            require(button("offer_0")->caption.starts_with("1500c") && !desktop.messages().visible(),
                    "Replacement did not defer the software quote refresh");
            const auto beforeRequote = snapshot();
            desktop.takeSoundCommands();
            key(SDLK_SPACE);
            require(button("offer_0")->caption.starts_with("700c") && !desktop.messages().visible() &&
                        desktop.takeSoundCommands().empty() && snapshot() == beforeRequote && diskSnapshot(home) == disk,
                    "A stale software quote charged or installed the offer instead of refreshing");
            key(SDLK_SPACE);
            require(session.state()->account.balance == 2300 && session.state()->account.logs.size() == 1 &&
                        button("details")->caption == "Item purchased" && !desktop.takeError() && diskSnapshot(home) == disk,
                    "Confirming the refreshed software quote did not buy exactly once");
            key(SDLK_ESCAPE);
            require(desktop.buttons().get(menu->id()) && !desktop.buttons().get("details"),
                    "Replacement did not return to the menu");
            continue;
        }
        if (test == "dictionary") {
            const auto balance = session.state()->account.balance;
            click("SWsale 2");
            click("swsales_accept");
            require(session.state()->account.balance == balance - 1000 &&
                        std::ranges::any_of(session.state()->gateway.files.entries(), [](const auto &file) {
                            return file && file->data.title == "Dictionary_Hacker" && file->data.version == 1;
                        }),
                    "Dictionary Hacker purchase did not charge and install version one");
            click("swsales_exit");
            advance(1500);
            click("hud_software");
            advance(500);
            click("hud_swmenu 4");
            advance(250);
            const auto beforeLaunch = snapshot();
            click("hud_software 0");
            const auto task = session.tasks()->first("Dictionary_Hacker");
            require(task && desktop.buttons().get("svb_priority 0") && !desktop.messages().visible() &&
                        snapshot() == beforeLaunch,
                    "Installed Dictionary Hacker failed to open a live CPU task");
            const auto suffix = std::to_string(task.instance);
            require(button("dictionaryhacker " + suffix)->caption == "Select target",
                    "Installed Dictionary Hacker did not display its target prompt");
            click("dictionaryhacker_close " + suffix);
            require(session.tasks()->snapshot().empty() && !desktop.buttons().get("dictionaryhacker " + suffix),
                    "Dictionary Hacker Close left its task or controls active");
            require(diskSnapshot(home) == disk, "Dictionary Hacker wrote storage during purchase or launch");
            continue;
        }
        if (analysis) {
            using enum ScriptKind;
            using Test::Scenario::number;
            using Test::Scenario::text;
            const auto files = session.state()->gateway.files;
            const auto links = session.state()->links;
            const auto route = session.state()->route;
            const auto &address = route.back();
            const auto canonical = [&] { return session.state()->findComputer(address)->security; };
            auto expected = canonical();
            WorldSecurity access(*shared->content);
            const auto task = [&](auto a) { return session.tasks()->first(text(a[0])); };
            Test::Scenario::Snapshots<std::vector<std::uint8_t>> records;
            const std::vector<ScriptHostFunction> bindings{
                {"retail", {}, Boolean, [&](auto) { return !retail.empty(); }},
                {"set_speed", {Integer}, Nil, [&](auto a) -> ScriptValue {
                    session.state()->speed = number(a[0]);
                    return {};
                }},
                {"same_world", {}, Boolean, [&](auto) { return snapshot() == beforeEntry; }},
                {"record", {}, Integer, [&](auto) { return records.capture(snapshot()); }},
                {"balance", {}, Integer, [&](auto) { return std::int64_t(session.state()->account.balance); }},
                {"set_balance", {Integer}, Nil, [&](auto a) -> ScriptValue {
                    session.state()->account.balance = number(a[0]);
                    return {};
                }},
                {"files_unchanged", {}, Boolean, [&](auto) { return session.state()->gateway.files == files; }},
                {"links_unchanged", {}, Boolean, [&](auto) { return session.state()->links == links; }},
                {"owns", {String}, Boolean, [&](auto a) {
                    const auto &upgrades = session.state()->gateway.upgrades;
                    return std::ranges::find(upgrades, text(a[0])) != upgrades.end();
                }},
                {"buy", {String, Integer}, Boolean, [&](auto a) {
                    auto order = session.prepareSoftwarePurchase(text(a[0]), number(a[1]), *shared->content);
                    if (order.outcome() != SoftwarePurchaseOutcome::Purchased) return false;
                    session.commitSoftwarePurchase(order, *shared->content);
                    return true;
                }},
                {"task", {String}, Integer, [&](auto a) { return std::int64_t(task(a).instance); }},
                {"selected", {}, Integer, [&](auto) { return std::int64_t(session.tasks()->selected().instance); }},
                {"stacked_above", {String, String}, Boolean, [&](auto a) {
                    const auto drawing = desktop.buttons().drawing();
                    const auto position = [&](std::string_view id) {
                        return std::ranges::find_if(drawing, [id](const auto &row) { return row.button->id() == id; });
                    };
                    const auto upper = position(text(a[0])), lower = position(text(a[1]));
                    return upper != drawing.end() && lower != drawing.end() && upper > lower;
                }},
                {"custom_window_policy", {}, Boolean, [&](auto) { return test == "bypass-window-replacement"; }},
                {"custom_placement", {}, Boolean, [&](auto) { return test == "bypass-window-placement-custom"; }},
                {"phase", {String}, String, [&](auto a) -> std::string {
                    const auto *state = session.securityBypass(task(a));
                    if (!state) return "";
                    if (state->phase == SecurityBypassPhase::Idle) return "idle";
                    return state->phase == SecurityBypassPhase::Paused ? "paused" : "active";
                }},
                {"effective", {String}, Boolean, [&](auto a) {
                    const auto *state = session.securityBypass(task(a));
                    return state && state->effective;
                }},
                {"bypassed", {Integer}, Boolean, [&](auto a) {
                    return session.securityComputer()->systems.at(number(a[0])).bypassed;
                }},
                {"file_access", {}, Boolean, [&](auto) { return access.fileTargetAllowed(*session.securityComputer()); }},
                {"log_access", {}, Boolean, [&](auto) { return access.logTargetAllowed(*session.securityComputer()); }},
                {"password_trace", {Boolean}, Boolean, [&](auto a) {
                    const auto &computer = std::get<bool>(a[0]) ? expected : *session.securityComputer();
                    const SecurityContext context{computer, {-1, -1}, session.state()->date, {}};
                    return access.evaluate(SecurityEvent::PasswordTarget, context, {}, SessionRandom(12345)).state.tracing;
                }},
                {"unchanged_security", {}, Boolean, [&](auto) { return canonical() == expected; }},
                {"saved_security", {}, Boolean, [&](auto) {
                    auto decoded = decodeSessionRecord(snapshot(), profile, *shared->content);
                    return decoded.findComputer(address)->security == expected;
                }},
                {"disable", {Integer}, Nil, [&](auto a) -> ScriptValue {
                    const std::array index{std::size_t(number(a[0]))};
                    auto change = session.prepareSystemDisable({index});
                    session.commitSecurity(change);
                    expected.systems.at(index.front()).enabled = false;
                    return {};
                }},
                {"probe", {String}, Boolean, [&](auto a) { return bool(session.ipProbe(task(a))); }},
                {"messages", {}, Integer, [&](auto) { return std::int64_t(session.state()->messages.size()); }},
                {"latest", {}, String, [&](auto) {
                    return formatSessionText(*shared->content, "en", session.state()->messages.back().body);
                }},
                {"connected", {}, Boolean, [&](auto) { return session.state()->connected; }},
                {"custom_connection_policy", {}, Boolean, [&](auto) { return test == "bypass-connection-custom"; }},
                {"change_connection", {Boolean}, Nil, [&](auto a) -> ScriptValue {
                    const auto connected = std::get<bool>(a[0]);
                    auto change = session.prepareConnection(
                        connected ? route : std::vector<std::string>{"127.0.0.1"}, connected, *shared->content);
                    session.commitConnection(change);
                    return {};
                }},
            };
            const auto inspect = [&](const std::string &name) {
                try {
                    now = diagram(name, desktop, *shared, now, bindings);
                } catch (const std::exception &error) {
                    if (auto cause = desktop.takeError())
                        throw std::runtime_error(std::string(error.what()) + "\n" + *cause);
                    throw;
                }
                if (auto error = desktop.takeError()) throw std::runtime_error(*error);
            };
            if (test.starts_with("toolbar-")) {
                inspect(test == "toolbar-rejected-purchase" ? "toolbar_rejected_purchase" : "toolbar_hidden_purchase");
                require(diskSnapshot(home) == disk, "Toolbar purchase wrote storage implicitly");
                continue;
            }
            inspect("purchase");
            if (test == "analysis-reload") {
                inspect("reload");
                require(diskSnapshot(home) == disk, "Analysis reload wrote storage implicitly");
                continue;
            }
            if (test == "alternate-analysis") {
                inspect("replacement");
                continue;
            }
            inspect("scan");
            if (test == "bypass-custom") {
                inspect("custom");
                continue;
            }
            if (test == "bypass-transition") {
                inspect("transition_policy");
                require(diskSnapshot(home) == disk, "Bypass phase transitions wrote storage implicitly");
                continue;
            }
            if (test == "bypass-target-policy") {
                inspect("target_policy");
                require(diskSnapshot(home) == disk, "Connection Analysis targeting wrote storage implicitly");
                continue;
            }
            if (bypassConnection) {
                inspect("connection_policy");
                require(diskSnapshot(home) == disk, "Bypass retirement wrote storage implicitly");
                continue;
            }
            if (bypassWindows) {
                if (test == "bypass-window-motion") inspect("motion_reload");
                else if (test.starts_with("bypass-window-placement-")) inspect("placement_policy");
                else inspect(test == "bypass-window-reload" ? "window_reload" : "window_policy");
                require(diskSnapshot(home) == disk, "Task window routing wrote storage implicitly");
                continue;
            }
            inspect("upgrades");
            inspect("devices");
            inspect("report");
            inspect("disconnect");
            require(diskSnapshot(home) == disk, "Analysis or purchase wrote storage implicitly");
            session.save(*shared->sessions, *shared->content);
            auto restored = prepareSession(*shared->sessions, *shared->content, profile, {});
            GameSession replay;
            replay.publish(restored, *shared->content);
            Desktop reopened(*renderer, *shared, replay, *replay.state(), now, Desktop::Entry::Restored);
            diagram("restored", reopened, *shared, now);
            continue;
        }
        const SDL_Rect firstRow{20, 50, 624, 17};
        require(SDL_RectsEqual(&button("SWsale 0")->bounds, &firstRow), "Native sale row geometry changed");
        (void)desktop.takeSoundCommands();
        const bool singleOffer = test == "rule-error" || test == "overdraft" || test == "bad-fine-row";
        click(singleOffer ? "SWsale 0" : "SWsale 22");
        advance(2000);
        require(button("swsales_details")->caption.find("PASSWORD BREAKER") != std::string::npos,
                "Description did not reveal through real selection");
        if (test == "translated")
            require(button("swsales_details")->caption.find("texte localisé") != std::string::npos,
                    "Description reveal lost the selected translation");
        const auto beforePurchase = snapshot();
        if (test == "overdraft" || test == "bad-fine-row") {
            const auto before = *session.state();
            click("swsales_accept");
            if (test == "bad-fine-row") {
                require(snapshot() == beforePurchase && desktop.messages().visible(),
                    "Failed fine notification preflight charged money or installed software");
                require(diskSnapshot(home) == disk, "Failed fine preflight wrote storage");
                continue;
            }
            const auto &after = *session.state();
            require(after.account.balance == -500 && after.account.logs.size() == before.account.logs.size()+1 &&
                    after.missions.size() == before.missions.size()+1 && after.missions.back().type == 20 &&
                    desktop.buttons().get("hud_mission " + std::to_string(after.missions.size()-1)),
                "Overdraft purchase did not publish its fine notification with software and debit");
            click("hud_mission " + std::to_string(after.missions.size()-1));
            advance(4000);
            require(!desktop.messages().visible() && button("mission_description")->caption.find("500") != std::string::npos &&
                    desktop.buttons().get("mission_details box"), "Overdraft fine did not open its mission details");
            click("mission_close");
            session.save(*shared->sessions, *shared->content);
            auto restored = prepareSession(*shared->sessions, *shared->content, profile, {});
            GameSession replay; replay.publish(restored, *shared->content);
            require(replay.state()->account == after.account && replay.state()->missions == after.missions &&
                    replay.state()->gateway.files == after.gateway.files && replay.state()->randomSeed == after.randomSeed &&
                    replay.state()->worldSchedule == after.worldSchedule,
                "Live overdraft software/fine changed on reopening");
            require(diskSnapshot(home) != disk, "Explicit fine save did not write the slot");
            continue;
        }
        if (test == "discount") {
            const auto rowUses = [&](Rgb color) {
                desktop.draw();
                const SDL_Rect region{25, 50 + 22 * 20, 230, 17};
                auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                    SDL_RenderReadPixels(renderer.get(), &region), SDL_DestroySurface);
                check(bool(pixels));
                unsigned count = 0;
                for (int y = 0; y < pixels->h; ++y)
                    for (int x = 0; x < pixels->w; ++x) {
                        Uint8 r, g, b, a;
                        check(SDL_ReadSurfacePixel(pixels.get(), x, y, &r, &g, &b, &a));
                        if (std::abs(int(r) - color.r) <= 3 && std::abs(int(g) - color.g) <= 3 &&
                            std::abs(int(b) - color.b) <= 3) ++count;
                    }
                return count > 8;
            };
            require(button("SWsale 22")->caption.find("1500") != std::string::npos &&
                    rowUses(shared->assets->theme.color("DimmedText").rgb()), "Unaffordable list price missing");
            auto &upgrades = session.state()->gateway.upgrades;
            upgrades.push_back("HUD_MapShowTrace");
            advance(1);
            require(button("SWsale 22")->caption.find("700") != std::string::npos &&
                        rowUses(shared->assets->theme.color("DefaultText").rgb()),
                    "Stock software view did not refresh the discounted offer");
            upgrades.pop_back();
            advance(1);
            require(button("SWsale 22")->caption.find("1500") != std::string::npos &&
                        rowUses(shared->assets->theme.color("DimmedText").rgb()),
                    "Stock software view did not restore the listed price");
            upgrades.push_back("HUD_MapShowTrace");
            require(!session.state()->gateway.files.atMemory(12) &&
                        !session.state()->gateway.files.atMemory(13), "Reserved placement must start empty");
            const auto beforeRefresh = snapshot();
            click("swsales_accept");
            require(snapshot() == beforeRefresh && button("SWsale 22")->caption.find("700") != std::string::npos &&
                    rowUses(shared->assets->theme.color("DefaultText").rgb()),
                    "Price change did not refresh the offer before charging");
            click("swsales_accept");
            const auto &account = session.state()->account;
            const auto &files = session.state()->gateway.files;
            const auto *installed = files.atMemory(12);
            require(account.balance == 300 && account.logs.size() == 1 && installed &&
                    installed->data.title == "Password_Breaker" && installed == files.atMemory(13) &&
                    std::ranges::count_if(files.entries(), [](const auto &file) {
                        return file && file->data.title == "Password_Breaker";
                    }) == 1, "Discounted purchase did not debit and deliver exactly once");
            session.save(*shared->sessions, *shared->content);
            auto restored = prepareSession(*shared->sessions, *shared->content, profile, {});
            GameSession replay;
            replay.publish(restored, *shared->content);
            require(replay.state()->account == account && replay.state()->gateway.files == files,
                    "Discounted debit, ledger or inventory changed on reload");
            continue;
        }
        if (test == "access") {
            auto disconnect = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
            session.commitConnection(disconnect);
            const auto disconnected = snapshot();
            desktop.buttons().activate("swsales_accept");
            require(snapshot() == disconnected, "Stale market callback bought after disconnect");
            require(diskSnapshot(home) == disk, "Stale market callback wrote storage");
            continue;
        }
        click("hud_memory");
        advance(1);
        const auto emptyRed = memoryRed();
        click("swsales_accept");
        if (test == "bad-feedback" || test == "rule-error") {
            require(snapshot() == beforePurchase && desktop.messages().visible() &&
                        desktop.buttons().get("swsales_accept"),
                    "Failed feedback/rule charged, installed or retired the accepted page");
            click("msgbox_close");
            (void)desktop.takeError();
            click("swsales_exit");
            advance(1500);
            require(desktop.buttons().get(menu->id()) && session.remotePrincipal(),
                    "Failed purchase trapped its page or revoked unrelated access");
            require(diskSnapshot(home) == disk, "Failed purchase wrote storage");
            continue;
        }
        require(session.state()->account.balance == (test == "custom" ? 2300 : 1500) &&
                    session.state()->account.logs.size() == 1,
                "Password Breaker was not purchased once");
        advance(1000);
        require(memoryRed() > emptyRed + 40, "Live Memory did not display the installed program");
        require(button("swsales_details")->caption.find("Item purchased") != std::string::npos,
                "Purchase feedback did not finish");
        for (const auto &command : desktop.takeSoundCommands())
            if (const auto *play = std::get_if<PlaySound>(&command))
                require(play->resource != "sounds/failure.wav", "Successful purchase played the failure cue");
        click("memory_title");
        click("hud_finance");
        advance(6001);
        click("SWsale 25");
        const auto nextEncodes = Debug::sessionRecordEncodes();
        click("swsales_nextver");
        advance(2000);
        require(Debug::sessionRecordEncodes() == nextEncodes, "Next Version encoded the session");
        require(button("SWsale 25")->caption.find("v2.0") != std::string::npos,
                "Version controls did not select Trace Tracker v2");
        click("swsales_accept");
        advance(1000);
        require(session.state()->account.balance == (test == "custom" ? 2100 : 900) &&
                    session.state()->account.logs.size() == 2,
                "Tracker version or selected price was ignored");
        bool breaker = false, tracker = false;
        for (const auto &file : session.state()->gateway.files.entries())
            if (file) {
                breaker |= file->data.title == "Password_Breaker" && file->data.version == 1;
                tracker |= file->data.title == "Trace_Tracker" && file->data.version == 2;
            }
        require(breaker && tracker, "Market did not publish both real installed tools");
        click("scrolldown swsales_scroll");
        require(button("SWsale 24")->caption.find("v2.0") != std::string::npos &&
                    button("SWsale 25")->caption.find("Voice") != std::string::npos,
                "Scrolling changed the selected version or omitted the final product");
        click("scrollup swsales_scroll");
        const auto prevEncodes = Debug::sessionRecordEncodes();
        click("swsales_prevver");
        require(Debug::sessionRecordEncodes() == prevEncodes, "Prev Version encoded the session");
        require(button("SWsale 25")->caption.find("v1.0") != std::string::npos, "Previous version did not restore v1");
        click("SWsale 0");
        click("swsales_nextver");
        click("scrolldown swsales_scroll");
        click("swsales_nextver");
        advance(2000);
        require(button("SWsale 0")->caption.find("v1.0") != std::string::npos &&
                    button("swsales_details")->caption.find("DECRYPTER V3.0") != std::string::npos,
                "Offscreen selection/version moved to a visible product");
        click("scrollup swsales_scroll");
        require(button("SWsale 0")->caption.find("v3.0") != std::string::npos,
                "Scrolling back lost the offscreen selected version");
        click("SWsale 5");
        const auto insufficient = snapshot();
        (void)desktop.takeSoundCommands();
        click("swsales_accept");
        advance(5000);
        require(snapshot() == insufficient && button("swsales_details")->caption.find("credits") != std::string::npos,
                "Insufficient funds changed saved state or wrong feedback");
        bool failure = false;
        for (const auto &command : desktop.takeSoundCommands())
            if (const auto *play = std::get_if<PlaySound>(&command))
                failure |= play->resource == "sounds/failure.wav" && play->gain == .25f;
        require(failure, "Native declined purchase did not emit quarter-gain failure cue");
        advance(6001);
        require(button("finance_balance")->caption.find(test == "custom" ? "2100" : "900") != std::string::npos,
                "Live Finance did not refresh the purchased balance");
        if (test == "default") {
            desktop.draw();
            auto surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
            check(bool(surface));
            check(SDL_SaveBMP(surface.get(), utf8(root / "software-market.bmp").c_str()));
        }
        SDL_Event escape{};
        escape.type = SDL_EVENT_KEY_DOWN;
        escape.key.windowID = SDL_GetWindowID(window.get());
        escape.key.key = SDLK_ESCAPE;
        desktop.event(escape, ++now);
        advance(1500);
        require(!desktop.buttons().get("swsales_accept") && desktop.buttons().get(menu->id()) &&
                    session.remotePrincipal(),
                "Escape did not return to the authenticated menu");
        click("hud_software");
        advance(500);
        click("hud_swmenu 4");
        advance(250);
        const auto label = shared->content
                               ->lookup(softwareMarketTarget, shared->locale,
                                        "hacker-elite:software.market.product.password-breaker.name")
                               .message.text;
        require(button("hud_software 0")->caption.find(label) != std::string::npos,
                "Launcher did not use the selected catalogue's installed-program label");
        const auto beforeLaunch = snapshot();
        click("hud_software 0");
        const auto task = session.tasks()->first("Password_Breaker");
        require(!desktop.messages().visible() && task && session.passwordBreaker(task) && snapshot() == beforeLaunch &&
                    desktop.buttons().get("svb_priority 0"),
                "Purchased tool did not launch its real task/window/CPU row");
        const auto suffix = std::to_string(task.instance);
        require(button("passwordbreaker " + suffix)->caption ==
                    shared->content->catalogs()
                        .lookup(shared->locale, "hacker-elite:password-breaker.ui.waiting")
                        .message.text,
                "Password tool did not show its selected waiting caption");
        click("passwordbreaker_close " + suffix);
        require(session.tasks()->snapshot().empty() && !desktop.buttons().get("passwordbreaker " + suffix),
                "Close did not retire the purchased task and controls");
        require(diskSnapshot(home) == disk, "Market browsing/purchases saved implicitly");
        session.save(*shared->sessions, *shared->content);
        auto account = session.state()->account;
        auto bank = session.state()->gateway.files;
        auto restore = prepareSession(*shared->sessions, *shared->content, profile, {});
        GameSession replay;
        replay.publish(restore, *shared->content);
        require(replay.state()->account == account && replay.state()->gateway.files == bank,
                "UI purchases did not persist across restart");
        require(!desktop.takeError(), "Market tour reported an unexpected controller error");
    }
    std::cout
        << "Real authenticated market, versions, default/custom purchases, localization, failures and restart pass\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
    SDL_SetMainReady();
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 6 && argc != 8) return 2;
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]), std::filesystem::path(argv[3]),
            std::filesystem::path(argv[4]), std::filesystem::path(argv[5]),
            argc == 8 ? std::filesystem::path(argv[6]).string() : "macos",
            argc == 8 ? std::filesystem::path(argv[7]) : std::filesystem::path{});
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
