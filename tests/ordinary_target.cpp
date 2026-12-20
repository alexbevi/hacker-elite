// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/company_world.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr auto target = "192.2.1.1", relay = "192.1.1.1";
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
std::string utf8(const fs::path &path) {
    const auto value = path.u8string();
    return {value.begin(), value.end()};
}
auto storedFiles(const fs::path &root) {
    std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>> files;
    for (const auto &entry : fs::directory_iterator(root)) if (entry.is_regular_file())
        files[entry.path().filename()] = {Detail::readFile(entry.path(), maxSessionRecordBytes), entry.last_write_time()};
    return files;
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit { ~Quit() { SDL_Quit(); } } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Ordinary target", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    for (const std::string scenario : {"copy", "reader", "limited", "custom-denial", "private", "trusted",
                                       "offline", "bad-menu", "bad-files", "missing-bank", "admin", "admin-denied",
                                       "admin-logs-denied", "admin-bad-menu", "admin-bad-logs", "admin-stale", "admin-deletion",
                                       "admin-toggle", "admin-toggle-proxy", "admin-toggle-custom",
                                       "host-pages", "host-pages-custom"}) {
        std::cout << "Checking ordinary target " << scenario << std::endl;
        const auto home = root / (scenario + "-profiles");
        fs::create_directory(home);
        const auto population = scenario == "private" || scenario == "trusted" ? "companies-private" :
                                scenario == "offline" ? "companies-offline" : "companies";
        std::vector<std::string> args{"test", "--login", "macos", utf8(root), utf8(data), utf8(base),
            "--profiles", utf8(home), "--fallback", utf8(font), "--pack", utf8(root / population),
            "--pack", utf8(root / "ordinary-administrators")};
        if (scenario == "custom-denial" || scenario == "bad-menu" || scenario == "bad-files" || scenario == "reader" ||
            scenario == "admin-denied" || scenario == "admin-logs-denied" || scenario == "admin-bad-menu" ||
            scenario == "admin-bad-logs" || scenario == "host-pages-custom" || scenario == "admin-toggle-custom")
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        std::vector<char *> argv;
        for (auto &arg : args) argv.push_back(arg.data());
        auto shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
        OnboardingProfile profile{{"Agent", "ordinary-ui-agent-code"}, {3, true},
            OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot prepare ordinary target profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        CompanyWorldSource source{[] { return Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; },
            [](std::string_view name) -> std::vector<std::uint8_t> {
                if (name != "data/wordlist.txt") throw std::runtime_error("Unexpected ordinary-target resource");
                constexpr std::string_view words = "alpha\nbeta\ngamma\n";
                return {words.begin(), words.end()};
            }};
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, [&](ScriptCancellation token) {
            auto state = createSession(*shared->content, profile, source.mask(), SessionRandom(12345), token);
            state.population.emplace();
            state.financial.emplace();
            auto world = prepareCompanyWorld(*shared->content, state, source, token);
            if (scenario == "admin-toggle-proxy") {
                auto computer = std::ranges::find(world.companyWorld->computers, std::string(target), &SessionComputer::address);
                require(computer != world.companyWorld->computers.end(), "Missing toggle test endpoint");
                computer->security.systems.push_back({1, 1, true, false});
            }
            return world;
        }, {}, &source, shared->resources->reader());
        session.publish(opening, *shared->content);
        session.state()->bootComplete = true;
        if (scenario == "admin-deletion")
            require(bool(session.state()->gateway.files.insert({"Log_Deleter", 2, 1, 0, 0, 1, 3})), "Cannot install Log Deleter");
        auto &host = *std::ranges::find(session.state()->hosts, std::string(target), &SessionHost::address);
        host.files.emplace(16);
        const FileData evidence{"Evidence file", 1, 2, 0, 0, 1.0f, 0};
        require(host.files && host.files->insert(evidence, 0), "Cannot prepare objective data in generated bank");
        require(bool(host.files->insert({"Uplink test data", 1, 1, 0, 0, 1.0f, 0}, 4)), "Cannot prepare raw-name collision");
        if (scenario == "missing-bank") host.files.reset();
        session.state()->links.push_back(target);
        if (scenario.starts_with("host-pages")) {
            auto &publicHost = *std::ranges::find(session.state()->hosts, std::string(relay), &SessionHost::address);
            publicHost.listed = false;
            publicHost.display = 0;
        }
        if (scenario == "trusted") session.state()->links.push_back(relay);
        if (scenario == "copy") {
            const auto &account = session.state()->account;
            auto &financial = *session.state()->financial;
            financial.banks.push_back({account.bank, FinancialBank::restore({{account.number, CurrentFinancialAccount{}}}, {})});
            financial.playerAccounts = std::vector{FinancialAccountReference{account.bank, account.number}};
            auto connection = session.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, *shared->content);
            session.commitConnection(connection);
            auto auth = session.prepareAuthentication("Agent", profile.registration.password);
            require(bool(auth), "Cannot authenticate tool purchase");
            session.commitAuthentication(*auth);
            auto purchase = session.prepareSoftwarePurchase("password-breaker", 1, *shared->content);
            require(purchase.outcome() == SoftwarePurchaseOutcome::Purchased, "Cannot purchase Password Breaker");
            session.commitSoftwarePurchase(purchase, *shared->content);
            auto disconnect = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
            session.commitConnection(disconnect);
        }
        std::uint32_t now = 0;
        auto desktop = std::make_unique<Desktop>(*renderer, *shared, session, *session.state(), now, Desktop::Entry::Restored);
        desktop->start(now);
        const auto button = [&](std::string_view id) {
            const auto value = desktop->buttons().get(id);
            if (!value) throw std::runtime_error(scenario + ": missing " + std::string(id) + ": " +
                desktop->takeError().value_or("no controller error"));
            return value;
        };
        const auto advance = [&](std::uint32_t elapsed) {
            desktop->update(now += elapsed);
            desktop->draw();
            check(SDL_RenderPresent(renderer.get()));
        };
        const auto click = [&](std::string_view id) {
            const auto b = button(id);
            SDL_Event event{};
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.windowID = SDL_GetWindowID(window.get());
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f,
                                                  &event.motion.x, &event.motion.y));
            desktop->event(event, ++now);
            event = {};
            event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
            event.button.windowID = SDL_GetWindowID(window.get());
            event.button.button = SDL_BUTTON_LEFT;
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f,
                                                  &event.button.x, &event.button.y));
            desktop->event(event, ++now);
            event.type = SDL_EVENT_MOUSE_BUTTON_UP;
            desktop->event(event, ++now);
        };
        const auto type = [&](const std::string &value) {
            SDL_Event event{};
            event.type = SDL_EVENT_TEXT_INPUT;
            event.text.windowID = SDL_GetWindowID(window.get());
            event.text.text = value.c_str();
            desktop->event(event, ++now);
        };
        const auto capture = [&](std::string_view stage) {
            if (const auto directory = std::getenv("HE_ORDINARY_TARGET_CAPTURE"); directory && scenario == "copy") {
                desktop->draw();
                std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
                    SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
                check(bool(surface));
                const auto path = fs::path(directory) / (std::string(stage) + ".bmp");
                check(SDL_SaveBMP(surface.get(), utf8(path).c_str()));
            }
        };
        click("okbutton 0 0 127.0.0.1");
        advance(1000);
        if (scenario == "trusted") {
            click("worldmap_smallmap");
            advance(1000);
            click(std::string("worldmap ") + relay);
            click(std::string("worldmap ") + target);
            click("worldmap_connect");
        } else {
            const auto row = std::ranges::find(session.state()->links, std::string(target));
            click("linksscreen_link " + std::to_string(row - session.state()->links.begin()));
        }
        for (int i = 0; i < 15 && desktop->buttons().get("dialler.number"); ++i) advance(110);
        advance(1000);
        if (scenario == "private" || scenario == "offline") {
            require(!session.state()->connected && session.state()->route == std::vector<std::string>{"127.0.0.1"} &&
                button("messagescreen_maintitle")->caption == (scenario == "offline" ? "Error 404" : "Failed to establish connection"),
                "Ordinary rejected target did not reset to its native gateway error");
            continue;
        }
        require(session.state()->connected && session.state()->route.back() == target &&
                button("useridscreen_maintitle")->caption == "Example {Labs}" &&
                button("useridscreen_subtitle")->caption == "Log in" && !session.remotePrincipal(),
                "Generated ordinary address bypassed its company UserID gate");
        capture("userid");
        const auto launch = [&](int category, std::string_view title) {
            click("hud_software");
            advance(600);
            click("hud_swmenu " + std::to_string(category));
            advance(500);
            click("hud_software 0");
            const auto task = session.tasks()->first(title);
            require(bool(task), "Installed tool did not launch through the HUD");
            return task;
        };
        if (scenario == "copy") {
            const auto task = launch(4, "Password_Breaker");
            click("useridscreen_image");
            require(session.security()->progress.tracing, "Canonical monitor did not start a password-target trace");
            for (int i = 0; i < 5000 && button("useridscreen_code")->caption != "fixture-password"; ++i) advance(100);
            advance(1000);
            require(button("useridscreen_name")->caption == "admin" &&
                    button("useridscreen_code")->caption == "fixture-password" && !session.remotePrincipal(),
                    "Password tool did not discover canonical credentials without granting access");
            if (session.passwordBreaker(task)) click("passwordbreaker_close " + std::to_string(task.instance));
        } else {
            const bool reader = scenario == "reader" || scenario == "host-pages-custom";
            click("useridscreen_name");
            type(reader ? "reader" : scenario == "limited" ? "limited" : "admin");
            click("useridscreen_code");
            type(reader ? "read-code" : scenario == "limited" ? "limited-code" : "fixture-password");
        }
        click("useridscreen_proceed");
        if (scenario == "bad-menu") {
            require(!session.remotePrincipal() && desktop->messages().visible() && desktop->buttons().get("useridscreen_name"),
                    "Failed ordinary menu preparation published a grant or removed UserID");
            continue;
        }
        const std::array pages{2, 4, 6, 7};
        for (unsigned i = 0; i < pages.size(); ++i) {
            const auto id = "menuscreentext " + std::to_string(i) + " " + std::to_string(pages[i]) + " " + target;
            advance(249);
            require(button(id)->bounds.x < 140, "Ordinary menu row arrived before its native boundary");
            advance(1);
            require(button(id)->bounds.x == 140, "Ordinary menu row missed its native 250ms boundary");
        }
        require(session.remotePrincipal() && button("menuscreen_maintitle")->caption == "Example {Labs}" &&
                button("menuscreen_subtitle")->caption == "Internal Services Main Menu" &&
                !desktop->buttons().get("menuscreentext 4 8 " + std::string(target)),
                "Ordinary menu used Uplink's service capabilities");
        capture("menu");
        for (unsigned i = 0; i < pages.size(); ++i) {
            const auto row = button("menuscreentext " + std::to_string(i) + " " + std::to_string(pages[i]) + " " + target);
            require(row->bounds.x == 140 && row->bounds.y == 125 + int(i) * 30, "Ordinary menu motion or row identity differs");
        }
        if (scenario.starts_with("admin")) {
            const auto main = button("menuscreentext 3 7 " + std::string(target));
            const auto principal = *session.remotePrincipal();
            const auto before = encodeSessionRecord(*session.state(), *shared->content);
            auto expected = *session.state();
            const auto disk = storedFiles(home);
            click(main->id());
            if (scenario == "admin-denied" || scenario == "admin-bad-menu") {
                require(desktop->buttons().get(main->id()) == main &&
                    desktop->messages().visible() == (scenario == "admin-bad-menu") &&
                    encodeSessionRecord(*session.state(), *shared->content) == before && *session.remotePrincipal() == principal,
                    "Denied/failed administration entry replaced its menu or changed authority/world");
                continue;
            }
            const std::array adminPages{3, 5, 8, 1};
            for (unsigned i = 0; i < adminPages.size(); ++i) {
                const auto id = "menuscreentext " + std::to_string(i) + " " + std::to_string(adminPages[i]) + " " + target;
                advance(249); require(button(id)->bounds.x < 140, "Admin row arrived before its native boundary");
                advance(1); require(button(id)->bounds.x == 140, "Admin row missed its native boundary");
            }
            require(!desktop->buttons().contains(main) && button("menuscreen_subtitle")->caption == "Admin menu" &&
                button("menuscreen_maintitle")->caption == "Example {Labs}" &&
                button("menuscreentext 0 3 " + std::string(target))->caption == "View logs",
                "Company administration used the wrong menu/title or retained its main callbacks");
            const auto logs = button("menuscreentext 0 3 " + std::string(target));
            if (scenario == "admin-stale") {
                ButtonManager staleButtons;
                MessageBox staleMessages(shared->data, staleButtons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
                RemoteComputerPage stale(*renderer, *shared, staleButtons, staleMessages, session, *session.state(), now,
                    RemoteMenuAccess{principal, {true, true, true}}, RemoteComputerPage::Entry::Administration);
                stale.start();
                auto renewal = session.prepareAuthentication("admin", "fixture-password");
                require(bool(renewal), "Cannot renew the same admin principal"); session.commitAuthentication(*renewal);
                const auto renewed = encodeSessionRecord(*session.state(), *shared->content);
                staleButtons.activate(logs->id());
                require(!stale.takeRequest() && encodeSessionRecord(*session.state(), *shared->content) == renewed,
                    "An old admin view acted through a replacement grant with the same principal");
                continue;
            }
            click("menuscreentext 1 5 " + std::string(target));
            require(!desktop->messages().visible() && !desktop->buttons().contains(logs) &&
                        button("securityscreen_systemtitle 0")->caption == "Monitor" &&
                        button("securityscreen_systemlevel 0")->caption == "level 1" &&
                        button("securityscreen_systemstatus 0")->caption == "Enabled" &&
                        encodeSessionRecord(*session.state(), *shared->content) == before &&
                        *session.remotePrincipal() == principal,
                    "Security did not show the canonical monitor level or changed authority/world");
            if (scenario.starts_with("admin-toggle")) {
                const auto status = button("securityscreen_systemstatus 0");
                if (scenario != "admin-toggle") {
                    click(status->id());
                    require(desktop->messages().visible() && status->caption == "Enabled" &&
                                encodeSessionRecord(*session.state(), *shared->content) == before,
                            "Denied device toggle changed the page or world");
                    continue;
                }
                auto stopTrace = session.prepareSecurity(SecurityEvent::EndTrace);
                session.commitSecurity(stopTrace);
                require(!session.security()->progress.tracing, "Toggle fixture failed to clear its login trace");
                click("securityscreen_systemlevel 0");
                require(status->caption == "Enabled", "Passive device level became actionable");
                auto staleToggle = session.prepareSystemToggle(0, session.securityComputer()->systems[0]);
                require(staleToggle.has_value(), "Cannot stage competing device toggle");
                click(status->id());
                require(status->caption == "Disabled" && !session.securityComputer()->systems[0].enabled &&
                            !session.security()->progress.tracing,
                        "Disabling the last running Monitor started a trace or left its status enabled");
                const auto disabled = encodeSessionRecord(*session.state(), *shared->content);
                bool rejected = false;
                try { session.commitSecurity(*staleToggle); }
                catch (const std::logic_error &) { rejected = true; }
                require(rejected && encodeSessionRecord(*session.state(), *shared->content) == disabled,
                        "Stale toggle changed an already-published device");
                session.save(*shared->sessions, *shared->content);
                const auto stored = shared->sessions->load(profile, *shared->content);
                require(stored && !stored->state.findComputer(target)->security.systems[0].enabled,
                        "Ordinary save/reload lost the disabled device flag");
                click(status->id());
                require(status->caption == "Enabled" && session.securityComputer()->systems[0].enabled &&
                            session.security()->progress.tracing,
                        "Enabling the Monitor did not trace from the post-toggle state");
                require(*session.remotePrincipal() == principal, "Device toggle changed the authenticated grant");
                continue;
            }
            const auto level = button("securityscreen_systemlevel 0");
            click("securityscreen_close");
            advance(1000);
            const auto returnedLogs = button(logs->id());
            require(!desktop->buttons().contains(level) && returnedLogs != logs &&
                        button("menuscreen_subtitle")->caption == "Admin menu",
                    "Security did not return to the administrative menu");
            click(returnedLogs->id());
            if (scenario == "admin-logs-denied" || scenario == "admin-bad-logs") {
                require(desktop->buttons().get(logs->id()) == returnedLogs &&
                    desktop->messages().visible() == (scenario == "admin-bad-logs") &&
                    encodeSessionRecord(*session.state(), *shared->content) == before,
                    "Denied/failed Logs entry replaced administration or changed evidence");
                continue;
            }
            require(button("logscreen_maintitle")->caption == "Example {Labs}" &&
                button("logscreen_subtitle")->caption == "Access Logs" && !desktop->buttons().contains(returnedLogs),
                "Company Logs used the computer name or retained admin callbacks");
            if (scenario == "admin-deletion") {
                const auto original = *session.state()->findComputer(target)->logs;
                const auto task = launch(3, "Log_Deleter");
                click("logscreen_log 0");
                for (unsigned i = 0; i < 100 && session.logDeleter(task) && session.logDeleter(task)->slot != -1; ++i) advance(100);
                const auto &bank = *session.state()->findComputer(target)->logs;
                auto pairs = original.entries();
                pairs.back().visible = AccessLog{pairs.back().visible->date, "Unknown", " ", -1, 0, {}};
                const auto edited = AccessLogBank::restore(pairs);
                std::ranges::find(expected.companyWorld->computers, std::string(target), &SessionComputer::address)->logs = edited;
                require(session.logDeleter(task) && session.logDeleter(task)->slot == -1 &&
                    bank == edited && session.state()->sameWorld(expected) &&
                    button("logscreen_log 0")->caption.ends_with("[Log Deleted]"), "Company admin route failed live log deletion");
                SDL_Event drop{}; drop.type = SDL_EVENT_MOUSE_BUTTON_UP; drop.button.windowID = SDL_GetWindowID(window.get());
                drop.button.button = SDL_BUTTON_RIGHT; desktop->event(drop, ++now);
                click("logdeleter_close " + std::to_string(task.instance));
            }
            for (unsigned turn = 0; turn < 2; ++turn) {
                if (!turn) click("logscreen_close");
                else {
                    SDL_Event escape{}; escape.type = SDL_EVENT_KEY_DOWN; escape.key.key = SDLK_ESCAPE;
                    escape.key.windowID = SDL_GetWindowID(window.get()); desktop->event(escape, ++now);
                }
                advance(1000);
                require(button("menuscreen_subtitle")->caption == "Admin menu" && session.remotePrincipal() &&
                    *session.remotePrincipal() == principal, "Logs Close/Escape returned to the wrong menu or lost the grant");
                if (!turn) click("menuscreentext 0 3 " + std::string(target));
            }
            click("menuscreentext 3 1 " + std::string(target)); advance(1000);
            require(button("menuscreen_subtitle")->caption == "Internal Services Main Menu" &&
                session.state()->sameWorld(expected) &&
                storedFiles(home) == disk && !desktop->takeError(), "Admin navigation changed evidence/storage or lost its parent menu");
            continue;
        }
        const auto filesRow = "menuscreentext 0 2 " + std::string(target);
        const auto recordsRow = "menuscreentext 1 4 " + std::string(target);
        const auto linksRow = "menuscreentext 2 6 " + std::string(target);
        if (scenario == "limited" || scenario == "custom-denial") {
            require(!session.permitsRemote(RemoteOperation::ListFiles), "Selected ordinary file denial was ignored");
            const auto row = button(filesRow);
            click(filesRow);
            require(desktop->buttons().get(filesRow) == row && !desktop->messages().visible() &&
                    !desktop->buttons().get("fileserverscreen_file 0"), "Denied ordinary row remained clickable");
            if (scenario == "limited") {
                click(recordsRow);
                click(linksRow);
                require(!desktop->messages().visible() && !desktop->buttons().get("recordscreen_subtitle") &&
                        !desktop->buttons().get("linksscreen_close"), "Limited account opened Records or Links");
            }
            continue;
        }
        if (scenario == "reader") {
            click("menuscreentext 3 7 " + std::string(target));
            require(!desktop->messages().visible(), "Ordinary reader's disabled Admin row retained callbacks");
        }
        if (scenario.starts_with("host-pages")) {
            const auto principal = *session.remotePrincipal();
            const auto route = session.state()->route;
            const auto &computer = *session.state()->findComputer(target);
            const auto originalRecords = computer.records;
            const auto logCount = computer.logs->entries().size();
            const auto paired = [&](std::string_view entry) {
                const auto &pair = computer.logs->entries().back();
                return pair.visible && pair.visible == pair.original && pair.visible->type == 1 &&
                    pair.visible->source == route.front() && pair.visible->data[0] == entry;
            };
            click(recordsRow);
            require(button("recordscreen_maintitle")->caption == "Example {Labs}" &&
                    button("recordscreen_subtitle")->caption == "Records" &&
                    button("recordscreen_title 0")->caption == "Name" && button("recordscreen_value 0")->caption == "admin" &&
                    button("recordscreen_title 1")->caption == "Password" &&
                    button("recordscreen_value 1")->caption == "fixture-password" &&
                    button("recordscreen_title 2")->caption == "Security" &&
                    computer.logs->entries().size() == logCount + 1 && paired("Accessed logs"),
                "Company Records did not open its own data with paired access evidence");
            click("recordscreen_scrollleft");
            require(button("recordscreen_value 0")->caption == "admin", "Company Records wrapped at the first record");
            click("recordscreen_scrollright");
            require(button("recordscreen_value 0")->caption == "reader" &&
                    computer.logs->entries().size() == logCount + 1, "Company Records Next changed the bank or wrote evidence");
            click("recordscreen_value 0");
            type("Uncommitted input");
            require(button("recordscreen_value 0")->caption == "reader", "Company record value became editable");
            click("recordscreen_commit");
            if (scenario == "host-pages-custom") {
                require(desktop->messages().visible() && computer.logs->entries().size() == logCount + 1,
                    "Selected company Commit denial published evidence");
                click("msgbox_close");
            } else {
                require(!desktop->messages().visible() && computer.logs->entries().size() == logCount + 2 &&
                        paired("Changed Record #1"), "Company Commit missed its selected record evidence");
            }
            require(computer.records == originalRecords, "Company Commit changed a noneditable record");
            click(std::string("recordscreen_click 1 ") + target);
            advance(1000);
            require(!desktop->buttons().get("recordscreen_subtitle") && session.remotePrincipal() &&
                    *session.remotePrincipal() == principal, "Company Records Close lost its authenticated menu");
            const auto beforeLinks = *session.state();
            click(linksRow);
            require(button("linksscreen_maintitle")->caption == "Example {Labs}" &&
                    button("linksscreen_subtitle")->caption == "Links" && button("linksscreen_comptitle")->caption == "Location name" &&
                    !desktop->buttons().get("linksscreen_deletelink 0") && !desktop->buttons().get("linksscreen_showlink 0"),
                "Company Links lost its title, headings or remote row controls");
            require(session.state()->sameWorld(beforeLinks), "Company Links opening changed the saved world or route");
            std::optional<unsigned> publicRow;
            bool foundInternal = false;
            for (unsigned row = 0; row < 33; ++row) {
                const auto &address = button("linksscreen_link " + std::to_string(row))->caption;
                if (address.empty()) break;
                require(address != "192.1.1.2" && address != "192.2.1.2", "Company Links included another company's locations");
                if (address == target) foundInternal = true;
                if (address == relay) publicRow = row;
            }
            require(publicRow && foundInternal, "Company Links excluded its unlisted public host or current Internal Services host");
            const auto addLink = "linksscreen_addlink " + std::to_string(*publicRow);
            if (scenario == "host-pages") {
                click(addLink);
                require(session.state()->links.front() == relay && session.state()->findHost(relay)->display == 1 &&
                        session.state()->route == route && session.remotePrincipal() && *session.remotePrincipal() == principal,
                    "Company Links Add did not discover the selected location in place");
                const auto added = session.state()->links;
                click(addLink);
                require(session.state()->links == added, "Company Links added a duplicate");
            }
            const auto storedLinks = session.state()->links;
            click("linksscreen_close");
            advance(1000);
            require(button("menuscreen_subtitle")->caption == "Internal Services Main Menu" && session.remotePrincipal() &&
                    *session.remotePrincipal() == principal && session.state()->route == route,
                "Company Links Close lost its authenticated menu");
            click(linksRow);
            click("linksscreen_link " + std::to_string(*publicRow));
            for (int i = 0; i < 15 && desktop->buttons().get("dialler.number"); ++i) advance(110);
            advance(1000);
            require(session.state()->route == std::vector<std::string>{"127.0.0.1", relay} &&
                    session.state()->connected && !session.remotePrincipal() && session.state()->links == storedLinks &&
                    !desktop->takeError(), "Company Links dial retained the old grant/route or changed stored links");
            continue;
        }
        click(filesRow);
        if (scenario == "bad-files" || scenario == "missing-bank") {
            require(desktop->messages().visible() && desktop->buttons().get(filesRow) &&
                !desktop->buttons().get("fileserverscreen_file 0"), "Failed ordinary file page replaced its menu");
            continue;
        }
        require(button("fileserverscreen_maintitle")->caption == "Example {Labs}" &&
                button("fileserverscreen_subtitle")->caption == "File server" &&
                button("fileserverscreen_file 0")->caption.find("Evidence file") != std::string::npos &&
                button("fileserverscreen_file 2")->caption.find("Uplink test data") != std::string::npos,
                "Ordinary file screen did not use its actual bank and company header");
        capture("files");
        if (scenario == "copy") {
            const auto before = *host.files;
            const auto task = launch(1, "File_Copier");
            click("fileserverscreen_file 0");
            for (int i = 0; i < 1000 && session.fileCopier(task)->phase != FileCopierPhase::Destination; ++i) advance(100);
            require(session.fileCopier(task)->phase == FileCopierPhase::Destination, "Ordinary file download did not complete");
            click("hud_memory");
            advance(1000);
            const auto slot = session.state()->gateway.files.findPlacement(evidence);
            require(slot && *slot < 48, "Copied file has no visible destination");
            click("memory_block " + std::to_string(*slot));
            const auto *copied = session.state()->gateway.files.atMemory(*slot);
            require(copied && copied->data == evidence && *host.files == before, "Ordinary copy changed its source or lost Data");
            click("hud_memory");
        }
        click("fileserverscreen_click 1 " + std::string(target));
        advance(1000);
        require(desktop->buttons().get(filesRow) && session.remotePrincipal(), "Ordinary file return lost the menu or authority");
        click("worldmap_connect");
        if (session.state()->connected || session.remotePrincipal() || session.security())
            throw std::runtime_error("Ordinary disconnect retained access: " + desktop->takeError().value_or("no controller error"));
        require(!desktop->takeError(), "Ordinary target journey retained an unexpected controller error");
        if (scenario == "copy") {
            const auto inventory = session.state()->gateway.files;
            session.save(*shared->sessions, *shared->content);
            desktop.reset();
            auto restore = prepareSession(*shared->sessions, *shared->content, profile, {}, {}, nullptr, shared->resources->reader());
            session.publish(restore, *shared->content);
            require(session.state()->gateway.files == inventory && session.state()->findComputer(target) &&
                    !session.remotePrincipal() && session.tasks()->snapshot().empty(), "Restore lost ordinary copy or retained transient access");
        }
    }
}
}
int main(int argc, char **argv) {
    try {
        if (argc != 5) throw std::invalid_argument("Expected ROOT DATA BASE FONT");
        run(fs::path(argv[1]), fs::path(argv[2]), fs::path(argv[3]), fs::path(argv[4]));
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
