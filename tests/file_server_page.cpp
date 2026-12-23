// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/file_mission.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cstdlib>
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
struct UnmodeledTask final : Task {
    void tick(std::int32_t) override {}
    void cancel() noexcept override {}
};
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected stale or unsupported file-target rejection");
}
void run(const std::filesystem::path &root, const std::filesystem::path &data, const std::filesystem::path &base,
         const std::filesystem::path &font, std::string variant, const std::filesystem::path &retail) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("File server", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    for (const std::string scenario :
         {"default", "observations", "fallback", "translated", "firewall", "override", "permission-error", "bad-entry",
          "bad-denial", "scroll", "missing-bank", "access", "file-denied", "entry-log-error", "row-log-error"}) {
        const bool full = scenario == "default" || scenario == "observations";
        std::cout << "Checking " << scenario << std::endl;
        const auto home = root / (scenario + "-profiles");
        std::filesystem::create_directory(home);
        std::vector<std::string> args{"test",       "--login",  variant,      utf8(retail.empty() ? root : retail),
                                      utf8(data),   utf8(base), "--profiles", utf8(home),
                                      "--fallback", utf8(font), "--locale",   scenario == "fallback" ? "fr" : "en"};
        const auto preview = root / "storage";
        const bool reloadFiles = retail.empty() && (scenario == "scroll" || scenario == "default");
        if (reloadFiles) args.insert(args.end(), {"--pack", utf8(preview), "--dev-pack", utf8(base)});
        if (scenario == "firewall" || scenario == "override" || scenario == "permission-error" ||
            scenario == "translated" || scenario == "bad-entry" || scenario == "file-denied" ||
            scenario == "entry-log-error" || scenario == "row-log-error")
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        if (scenario == "observations") args.insert(args.end(), {"--pack", utf8(root / "observations")});
        if (scenario == "bad-denial")
            args.insert(args.end(), {"--pack", utf8(root / "firewall"), "--pack", utf8(root / "bad-denial")});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        OnboardingProfile profile{{"Agent", "file-page-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot create file page profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(*shared->content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                          SessionRandom(12345));
        state.companyWorld.emplace();
        state.companyWorld->companies.push_back({"Uplink", "internal@Uplink.net", {}, 1});
        SessionComputer test{"128.185.0.4", "Uplink Test Machine", "Uplink", {0, 30, 1, {{4, 1, true, false}}},
                             30, true, true, {}};
        test.records.append({{"Name", "admin"}, {"Password", "rosebud"}, {"Security", "1"}});
        if (scenario == "firewall" || scenario == "override" || scenario == "permission-error" || scenario == "bad-denial")
            test.security.systems.push_back({2, 1, true, false});
        SessionComputer internal{"128.185.0.8", "Uplink Internal Services System", "Uplink", {0, 5, 9, {}},
                                 300, true, true, {}};
        internal.records.append({{"Name", profile.registration.name}, {"Password", profile.registration.password},
                                 {"Security", "5"}});
        state.companyWorld->computers = {std::move(test), std::move(internal)};
        state.initializedWorld.emplace();
        state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkTest, "128.185.0.4");
        state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkInternal, "128.185.0.8");
        for (auto &host : state.hosts)
            if (state.initializedWorld->role(host.address)) host.targetable = false;
        state.bootComplete = true;
        state.codes.push_back({"128.185.0.4", "CODE:'rosebud'"});
        shared->sessions->save(state, *shared->content);
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        const auto host = [&]() -> SessionHost & {
            return *std::ranges::find_if(session.state()->hosts,
                                         [](const auto &h) { return h.address == "128.185.0.4"; });
        };
        if (scenario == "missing-bank") host().files.reset();
        if (scenario == "scroll") {
            host().files = FileBank(40);
            for (int i = 0; i < 20; ++i)
                require(host().files->insert({"Repeated title", 0, 1, 0, 0, 1, 0}, 2 * i).has_value(),
                        "Cannot prepare fragmented bank");
        }
        if (full) {
            auto connection = session.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, *shared->content);
            session.commitConnection(connection);
            auto auth = session.prepareAuthentication("Agent", "file-page-private-key");
            require(bool(auth), "Cannot authenticate real purchases");
            session.commitAuthentication(*auth);
            for (const auto offer : {"password-breaker", "trace-tracker"}) {
                auto purchase = session.prepareSoftwarePurchase(offer, 1, *shared->content);
                require(purchase.outcome() == SoftwarePurchaseOutcome::Purchased, "Cannot purchase target test tool");
                session.commitSoftwarePurchase(purchase, *shared->content);
            }
            auto disconnect = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
            session.commitConnection(disconnect);
        }
        rejects([&] { session.prepareRemoteFileTarget(std::nullopt); });
        const auto disk = diskSnapshot(home);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        std::uint32_t now = 1000;
        const auto button = [&](std::string_view id) {
            auto b = desktop.buttons().get(id);
            if (!b)
                throw std::runtime_error(scenario + ": missing " + std::string(id) + ": " +
                                         desktop.takeError().value_or("no controller error"));
            return b;
        };
        const auto click = [&](std::string_view id) {
            const auto b = button(id);
            float x, y;
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &x, &y));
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
        const auto reload = [&](const char *manifest) {
            std::filesystem::copy_file(preview / manifest, preview / "manifest.json",
                                       std::filesystem::copy_options::overwrite_existing);
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.windowID = SDL_GetWindowID(window.get());
            event.key.key = SDLK_F5;
            desktop.event(event, ++now);
        };
        const auto advance = [&](std::uint32_t elapsed) {
            desktop.update(now += elapsed);
            desktop.draw();
            check(SDL_RenderPresent(renderer.get()));
        };
        const auto snapshot = [&] { return encodeSessionRecord(*session.state(), *shared->content); };
        const auto withFileLog = [&](std::string detail) {
            auto candidate = *session.state();
            auto &computers = candidate.companyWorld->computers;
            const auto computer = std::ranges::find(computers, "128.185.0.4", &SessionComputer::address);
            require(computer != computers.end() && computer->logs, "The File Server fixture lacks a paired log bank");
            computer->logs->append({candidate.date, candidate.route[candidate.route.size() - 2], "PLAYER", 1, 0,
                                    {std::move(detail)}});
            return encodeSessionRecord(candidate, *shared->content);
        };
        TaskHandle observer;
        const auto observed = [&](std::int64_t present, std::int64_t absent = 0) {
            if (scenario != "observations") return;
            click("tutorial_next " + std::to_string(observer.instance));
            const auto *facts = session.tutorial(observer);
            if (!facts || (facts->state & present) != present || (facts->state & absent))
                throw std::runtime_error("Tutorial facts expected " + std::to_string(present) + " without " +
                                         std::to_string(absent) + ", received " +
                                         (facts ? std::to_string(facts->state) : "retired"));
        };

        click("okbutton 0 0 127.0.0.1");
        advance(1000);
        if (scenario == "observations") {
            desktop.runTutorial(now);
            observer = session.tasks()->first("Tutorial");
            session.tasks()->deselect();
            observed(8192 | 1024, 1 | 2);
        }
        const auto link = std::ranges::find(session.state()->links, "128.185.0.4");
        require(link != session.state()->links.end(), "Test machine is absent from real links");
        click("linksscreen_link " + std::to_string(link - session.state()->links.begin()));
        for (unsigned i = 0; i < 15 && desktop.buttons().get("dialler.number"); ++i)
            advance(110);
        advance(1000);
        observed(1 | 2 | 32768);
        click("messagescreen_click 1 128.185.0.4");
        advance(1000);
        observed(1 | 2 | 65536);
        click("useridscreen_code 0");
        advance(5000);
        click("useridscreen_proceed");
        advance(1500);
        observed(1 | 2 | 131072);
        require(session.remotePrincipal() != nullptr, "Real test login did not publish its principal");
        if (scenario == "file-denied") {
            const auto before = snapshot();
            const auto menu = button("menuscreentext 0 4 128.185.0.4");
            require(!session.permitsRemote(RemoteOperation::ListFiles), "Replacement did not deny file access");
            click(menu->id());
            rejects([&] { session.prepareRemoteFileTarget(std::nullopt); });
            rejects([&] {
                FileServerPage rejected(*renderer, *shared, desktop.buttons(), desktop.messages(), session, now);
            });
            require(desktop.buttons().get(menu->id()) == menu && !desktop.buttons().get("fileserverscreen_file 0") &&
                        snapshot() == before && diskSnapshot(home) == disk,
                    "Denied file operation opened a page, targeted or changed storage");
            continue;
        }
        require(session.permitsRemote(RemoteOperation::ListFiles), "Real test login did not permit file listing");
        session.state()->speed = 0;
        const auto beforeEntry = snapshot();
        const auto afterEntry = withFileLog("Accessed fileserver");
        const auto menu = button("menuscreentext 0 4 128.185.0.4");
        click(menu->id());
        if (scenario == "bad-entry" || scenario == "missing-bank" || scenario == "entry-log-error") {
            require(desktop.messages().visible() && desktop.buttons().get(menu->id()) == menu &&
                        !desktop.buttons().get("fileserverscreen_file 0") && snapshot() == beforeEntry,
                    "Failed page preparation replaced menu or changed state");
            click("msgbox_close");
            require(desktop.takeError().has_value(), "Failed entry hid its diagnostic");
            require(diskSnapshot(home) == disk, "Failed entry wrote storage");
            continue;
        }
        if (desktop.messages().visible() || desktop.buttons().get(menu->id()))
            throw std::runtime_error("File Server did not replace its menu: " +
                                     desktop.takeError().value_or("no controller error"));
        require(snapshot() == afterEntry, "Opening Files did not append exactly one paired access log");
        if (scenario == "default") {
            click("fileserverscreen_click 2 128.185.0.4");
            advance(0);
            advance(1000);
            require(button(menu->id())->bounds.x >= 0, "Files menu did not return after Close");
            require(snapshot() == afterEntry, "Closing Files changed its access log");
            const auto reopened = withFileLog("Accessed fileserver");
            click(menu->id());
            require(snapshot() == reopened, "Reopening Files did not append exactly one new access log");
        }
        const SDL_Rect firstBounds{15, 140, 400, 14};
        require(SDL_RectsEqual(&button("fileserverscreen_file 0")->bounds, &firstBounds),
                "Native file row geometry differs");
        const auto caption = button("fileserverscreen_file 0")->caption;
        if (scenario != "scroll") {
            require(caption.find(scenario == "translated" ? "Données e\u0301" : "Uplink test data") !=
                            std::string::npos &&
                        caption.find("6 GigaQuads") != std::string::npos,
                    "Real file metadata or selected display alias is missing");
            require(button("fileserverscreen_file 1")->caption.find("Level 4") != std::string::npos &&
                        button("fileserverscreen_file 1")->caption.find("Level 1") != std::string::npos &&
                        button("fileserverscreen_file 3")->caption.find("9 GigaQuads") != std::string::npos,
                    "Remote encryption/compression/free interval differs");
        }
        if (const auto directory = std::getenv("HE_FILE_SERVER_CAPTURE");
            directory && (scenario == "default" || scenario == "fallback" || scenario == "scroll")) {
            desktop.draw();
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
                SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
            check(bool(surface));
            const auto path = std::string(directory) + "/" + scenario + ".bmp";
            check(SDL_SaveBMP(surface.get(), path.c_str()));
        }
        if (full) {
            const auto expected = withFileLog("Accessed file " + host().files->atMemory(0)->data.title);
            auto staleLog = session.prepareRemoteFileTarget(
                FileSelection{.file = host().files->atMemory(0)->id, .memoryStart = 0, .serverRow = 0});
            click("fileserverscreen_file 0");
            rejects([&] { session.commitFileTarget(staleLog); });
            require(snapshot() == expected && !session.tasks()->selected(),
                    "A bank click without a selected task lost or duplicated its access log");
            const auto fake = session.tasks()->add("Tutorial", 1, std::make_unique<UnmodeledTask>());
            session.tasks()->select(fake);
            rejects([&] { session.prepareRemoteFileTarget(FileSelection{host().files->atMemory(0)->id, 0}); });
            require(session.tasks()->selected() == fake, "An unmodeled task consumed selection by its title");
            session.tasks()->remove(fake);
        }
        TaskHandle tutorial;
        if (scenario == "observations") tutorial = observer;
        else tutorial = session.startTutorial(*shared->content, "en");
        session.tasks()->select(tutorial);
        advance(0);
        observed(1 | 2 | 4, 32);
        const auto beforeClick = snapshot();
        const auto afterClick = withFileLog("Accessed file " + host().files->atMemory(0)->data.title);
        click("fileserverscreen_file 0");
        if (scenario == "firewall" || scenario == "bad-denial" || scenario == "permission-error" || scenario == "row-log-error") {
            require(desktop.messages().visible() && session.tasks()->selected() == tutorial &&
                        snapshot() == beforeClick,
                    "Denied/failed target consumed selection or changed world state");
            if (scenario == "firewall") {
                advance(2000);
                require(desktop.messages().text().find("Denied access by Firewall") != std::string::npos,
                        "Wrong firewall feedback");
            } else require(desktop.takeError().has_value(), "Permission/dialog failure hid its diagnostic");
            click("msgbox_close");
            if (scenario == "firewall") {
                click("fileserverscreen_file 14");
                require(desktop.messages().visible() && session.tasks()->selected() == tutorial,
                        "Invalid row bypassed the firewall-before-row check");
                click("msgbox_close");
            }
        } else {
            require(!session.tasks()->selected() && session.tasks()->isLastTarget(tutorial) &&
                        snapshot() == afterClick,
                    "Ignored bank target lost its access log or retained selection");
            session.tasks()->select(tutorial);
            click("fileserverscreen_file 14");
            if (scenario != "scroll")
                require(session.tasks()->selected() == tutorial, "Invalid row consumed selection");
            if (full) {
                for (const auto title : {"Password_Breaker", "Trace_Tracker"}) {
                    const auto task = session.runInstalledSoftware(title, 1, *shared->content, "en");
                    require(bool(task), "Purchased tool launch failed");
                    session.tasks()->select(*task);
                    const auto expected = withFileLog("Accessed free space at row 3");
                    click("fileserverscreen_file 3");
                    require(!session.tasks()->selected() && session.tasks()->isLastTarget(*task) &&
                                snapshot() == expected,
                            "Unsupported tool bank target lost its free-space log or started work");
                    session.tasks()->select(*task);
                    auto retired = session.prepareRemoteFileTarget(FileSelection{{}, 11});
                    session.tasks()->remove(*task);
                    rejects([&] { session.commitFileTarget(retired); });
                }
                click("hud_software");
                advance(600);
                observed(8);
                const auto category = button("hud_swmenu 1");
                SDL_Event hover{};
                hover.type = SDL_EVENT_MOUSE_MOTION;
                hover.motion.windowID = SDL_GetWindowID(window.get());
                check(SDL_RenderCoordinatesToWindow(renderer.get(), category->bounds.x + 1.f, category->bounds.y + 1.f,
                                                    &hover.motion.x, &hover.motion.y));
                desktop.event(hover, ++now);
                advance(500);
                click("hud_software 0");
                const auto copier = session.tasks()->first("File_Copier");
                if (!copier)
                    throw std::runtime_error("Copier launch: " + desktop.takeError().value_or("no controller error"));
                require(bool(copier) && desktop.buttons().get("filecopier_progress " + std::to_string(copier.instance)),
                        "File server did not retain a real launched copier");
                observed(1 | 2 | 4 | 512, 32 | 128 | 256);
                const auto afterCopy = withFileLog("Accessed file " + host().files->atMemory(0)->data.title);
                if (reloadFiles) {
                    const auto before = snapshot();
                    reload("replacement.json");
                    require(button("block 0")->bounds.x == 34 && !desktop.buttons().get("fileserverscreen_file 0") &&
                                session.tasks()->selected() == copier && snapshot() == before,
                            "Reload consumed the File Copier selection or replayed page entry");
                    click("block 0");
                    reload("original.json");
                } else click("fileserverscreen_file 0");
                require(session.fileCopier(copier)->phase == FileCopierPhase::Source &&
                            session.fileCopier(copier)->required == 270 && session.tasks()->isLastTarget(copier) &&
                            snapshot() == afterCopy,
                        "Real file click did not bind and log its source before the copy");
                session.state()->speed = 1;
                advance(101);
                advance(1);
                require(session.fileCopier(copier)->phase == FileCopierPhase::Downloading &&
                            button("filecopier_progress " + std::to_string(copier.instance))->caption ==
                                "Downloading...",
                        "Real file target did not start the native download presentation");
                if (scenario == "observations") {
                    session.state()->speed = 0;
                    GatewayDefinitions definitions;
                    definitions.load(*shared->resources);
                    const auto second =
                        session.runInstalledSoftware("File_Copier", 1, *shared->content, "en", &definitions);
                    require(second.has_value(), "Cannot launch the duplicate copier observation fixture");
                    observed(1 | 2 | 4 | 128, 32 | 256 | 512 | 1024);
                    session.tasks()->remove(*second);
                    observed(128 | 1024, 512);
                    // The duplicate's explicit selection cleared last-target
                    // eligibility. Resume this fixture with the first selected.
                    session.tasks()->select(copier);
                    session.state()->speed = 1;
                }
                desktop.draw();
                std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> frame(
                    SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
                check(bool(frame));
                const auto ink = [&](SDL_Rect box) {
                    unsigned count = 0;
                    for (int y = box.y; y < box.y + box.h; ++y)
                        for (int x = box.x; x < box.x + box.w; ++x) {
                            Uint8 r, g, b, a;
                            check(SDL_ReadSurfacePixel(frame.get(), x, y, &r, &g, &b, &a));
                            if (r > 200 && g > 200 && b > 200) ++count;
                        }
                    return count;
                };
                const auto bar = button("filecopier_progress " + std::to_string(copier.instance))->bounds;
                const auto records = session.tasks()->snapshot();
                const auto row = std::ranges::find(records, copier, &TaskRecord::handle) - records.begin();
                require(ink({bar.x + 5, bar.y, 110, 13}) >= 8 && ink({335, 23 + int(row) * 15, 100, 10}) >= 8,
                        "Rendered File Copier caption or CPU task row is missing");
                if (const auto directory = std::getenv("HE_FILE_SERVER_CAPTURE")) {
                    const auto path = std::string(directory) + "/copier.bmp";
                    check(SDL_SaveBMP(frame.get(), path.c_str()));
                }
                for (unsigned tick = 0;
                     tick < 1000 && session.fileCopier(copier)->phase != FileCopierPhase::Destination; ++tick)
                    advance(100);
                require(session.fileCopier(copier)->phase == FileCopierPhase::Destination &&
                            session.tasks()->selected() == copier,
                        "Real download did not become ready");
                observed(1 | 2 | 4 | 256 | 512, 32 | 128);
                session.state()->speed = 0;
                click("hud_memory");
                advance(1000);
                const auto data = host().files->atMemory(0)->data;
                const auto slot = session.state()->gateway.files.findPlacement(data);
                require(slot && *slot < 48, "No visible memory placement for the test file");
                const auto sourceBank = *host().files;
                if (scenario == "observations") {
                    auto pending = session.prepareGatewayFileTarget({{}, *slot});
                    observed(256 | 512, 32);
                }
                click("memory_block " + std::to_string(*slot));
                const auto *stored = session.state()->gateway.files.atMemory(*slot);
                require(stored && stored->data == data && *host().files == sourceBank &&
                            session.fileCopier(copier)->phase == FileCopierPhase::Stored,
                        "Real Memory click did not publish copied Data exactly once");
                observed(32, 128 | 256);
                advance(1000);
                require(session.fileCopier(copier)->phase == FileCopierPhase::Stored,
                        "Paused placement advanced the copier reset");
                session.state()->speed = 1;
                advance(1000);
                require(*session.fileCopier(copier) == FileCopierState{}, "Stored task did not return to source phase");
                // Move the following tool off Memory before checking the stored label.
                SDL_Event move{};
                move.type = SDL_EVENT_MOUSE_MOTION;
                move.motion.windowID = SDL_GetWindowID(window.get());
                check(SDL_RenderCoordinatesToWindow(renderer.get(), 240, 400, &move.motion.x, &move.motion.y));
                desktop.event(move, ++now);
                SDL_Event drop{};
                drop.type = SDL_EVENT_MOUSE_BUTTON_UP;
                drop.button.windowID = SDL_GetWindowID(window.get());
                drop.button.button = SDL_BUTTON_RIGHT;
                desktop.event(drop, ++now);
                require(!session.tasks()->selected(), "Right release did not drop the reset copier");
                desktop.draw();
                frame.reset(SDL_RenderReadPixels(renderer.get(), nullptr));
                check(bool(frame));
                require(ink({763, 237 + *slot * 10, 210, 10}) >= 8,
                        "Stored file label is missing from the Memory view");
                if (const auto directory = std::getenv("HE_FILE_SERVER_CAPTURE")) {
                    const auto path = std::string(directory) + "/stored.bmp";
                    check(SDL_SaveBMP(frame.get(), path.c_str()));
                }
                click("filecopier_close " + std::to_string(copier.instance));
                require(!session.fileCopier(copier), "File Copier Close retained its task");
                session.state()->speed = 0;
                session.tasks()->select(tutorial);
                auto pending = session.prepareRemoteFileTarget(FileSelection{host().files->atMemory(0)->id, 0});
                const auto moved = host().files->atMemory(0)->data;
                const auto oldId = host().files->atMemory(0)->id;
                require(host().files->erase(oldId) && host().files->insert(moved, 0).has_value(),
                        "Cannot replace target fixture");
                const auto replacement = snapshot();
                rejects([&] { session.commitFileTarget(pending); });
                require(snapshot() == replacement && session.tasks()->selected() == tutorial,
                        "Stale target consumed selection or changed replacement");
                const auto oldRow = button("fileserverscreen_file 0");
                click("fileserverscreen_file 0");
                require(session.tasks()->selected() == tutorial && desktop.buttons().get(oldRow->id()) != oldRow,
                        "Changed row targeted a replacement before rebuilding");
                click("fileserverscreen_file 0");
                require(!session.tasks()->selected(), "Rebuilt row did not accept the live identity");
                auto consumed = session.prepareRemoteFileTarget(std::nullopt);
                auto movedCommand = std::move(consumed);
                rejects([&] { session.commitFileTarget(consumed); });
                session.commitFileTarget(movedCommand);
                rejects([&] { session.commitFileTarget(movedCommand); });
                rejects([&] { session.prepareRemoteFileTarget(FileSelection{oldId, 0}); });
                rejects([&] { session.prepareRemoteFileTarget(FileSelection{{}, 1}); });
                session.tasks()->select(tutorial);
                auto changedSelection = session.prepareRemoteFileTarget(FileSelection{{}, 11});
                session.tasks()->deselect();
                rejects([&] { session.commitFileTarget(changedSelection); });
                const auto mission = session.state()->missions.front();
                click("hud_mission 0");
                advance(1000);
                click("mission_reply");
                advance(10000);
                require(button("sendmail_to")->caption == mission.contact &&
                            button("sendmail_subject")->caption == "Mission completed",
                        "Copied-file mission reply lost its native recipient or subject");
                click("sendmail_file");
                advance(1000);
                std::string attachmentRow;
                for (unsigned i = 0; i < session.state()->gateway.files.entries().size(); ++i) {
                    const auto id = "sendmail_file " + std::to_string(i);
                    const auto row = desktop.buttons().get(id);
                    if (row && row->caption == data.title) attachmentRow = id;
                }
                require(!attachmentRow.empty(), "Copied non-program Data is absent from the attachment picker");
                const auto bankBeforeAttach = session.state()->gateway.files;
                const auto accountBeforeAttach = session.state()->account;
                click(attachmentRow);
                desktop.storeState();
                require(session.state()->draft.attachment == data &&
                            session.state()->gateway.files == bankBeforeAttach &&
                            session.state()->account == accountBeforeAttach && session.state()->missions.size() == 1 &&
                            session.state()->missions.front().contact == mission.contact,
                        "Attaching copied Data lost metadata, moved the file or completed the mission");
                const auto &draft = session.state()->draft;
                require(draft.claims == std::vector<MissionClaim>{{mission.id,
                            formatSessionText(*shared->content, shared->locale, mission.description)}},
                        "Attaching copied Data dropped the actual mission reply claim");
                FileMissionRule evaluator(*shared->content);
                require(evaluator.evaluate(mission, draft, draft.claims[0]) == FileMissionOutcome::Completed,
                        "The selected evaluator rejected the real copied Data and composed claim");
                const auto copyId = session.state()->gateway.files.atMemory(*slot)->id;
                session.state()->gateway.files.erase(copyId);
                require(session.state()->draft.attachment == data, "Draft attachment borrowed deleted gateway Data");
                click("sendmail_title");
            }
            if (scenario == "scroll") {
                require(bool(desktop.buttons().get("scrolldown fileserverscreen_scroll")),
                        "Native scrollbar is absent for 40 intervals");
                click("scrolldown fileserverscreen_scroll");
                require(button("fileserverscreen_file 0")->caption.starts_with("Free space"),
                        "Scrollbar did not advance memory intervals");
                const auto expected = withFileLog("Accessed free space at row 1");
                if (reloadFiles) {
                    const auto before = snapshot();
                    const auto first = button("fileserverscreen_file 0");
                    const auto thumb = button("scrollbar fileserverscreen_scroll");
                    session.tasks()->select(tutorial);
                    for (const auto *bad : {"invalid.json", "reset.json"}) {
                        reload(bad);
                        const auto error = desktop.takeError();
                        if (std::string_view(bad) == "reset.json")
                            require(error && error->find("changed the visible window") != std::string::npos,
                                    "Reload did not detect the reset offset");
                        require(error && desktop.messages().visible() &&
                                    !desktop.buttons().get("partial") && button(first->id()) == first &&
                                    button(thumb->id()) == thumb && snapshot() == before &&
                                    session.tasks()->selected() == tutorial,
                                "Failed reload lost file controls, selection or bank state");
                        click("msgbox_close");
                    }
                    reload("replacement.json");
                    require(button("block 0")->caption == "Free space" && button("block 1")->caption == "Repeated title" &&
                                !desktop.buttons().get(first->id()) && session.tasks()->selected() == tutorial,
                            "Replacement lost the visible free run or selected tool");
                    click("block 0");
                    reload("original.json");
                    require(button(first->id())->caption.starts_with("Free space") && !desktop.buttons().get("block 0"),
                            "Restoring the default view reset the file offset");
                } else click("fileserverscreen_file 0");
                require(snapshot() == expected, "Scrolled free-space log used a visible row index");
                host().files = FileBank(15);
                for (int i = 0; i < 15; ++i)
                    require(host().files->insert({"Row", 0, 1, 0, 0, 1, 0}).has_value(), "Cannot prepare 15 rows");
                advance(0);
                require(desktop.buttons().get("scrolldown fileserverscreen_scroll") &&
                            button("fileserverscreen_file 14")->caption.starts_with("Row"),
                        "Exactly fifteen rows lost native scrollbar");
                host().files = FileBank(2);
                advance(0);
                require(!desktop.buttons().get("scrolldown fileserverscreen_scroll") &&
                            button("fileserverscreen_file 0")->caption.starts_with("Free space"),
                        "Shrinking bank retained scroll/offset");
                host().files = FileBank();
                advance(0);
                require(button("fileserverscreen_file 0")->caption.empty(), "Zero capacity invented a free row");
            }
            if (scenario == "access") {
                session.tasks()->select(tutorial);
                auto pending = session.prepareRemoteFileTarget(FileSelection{host().files->atMemory(0)->id, 0});
                auto disconnect = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
                session.commitConnection(disconnect);
                rejects([&] { session.commitFileTarget(pending); });
                auto reconnect = session.prepareConnection({"127.0.0.1", "128.185.0.4"}, true, *shared->content);
                session.commitConnection(reconnect);
                auto auth = session.prepareAuthentication("admin", "rosebud");
                session.commitAuthentication(*auth);
                const auto reconnected = snapshot();
                desktop.buttons().activate("fileserverscreen_file 0");
                require(session.tasks()->selected() == tutorial && snapshot() == reconnected,
                        "Stale page reused a new matching grant");
                require(diskSnapshot(home) == disk, "Stale page wrote storage");
                continue;
            }
        }
        SDL_Event escape{};
        escape.type = SDL_EVENT_KEY_DOWN;
        escape.key.windowID = SDL_GetWindowID(window.get());
        escape.key.key = SDLK_ESCAPE;
        desktop.event(escape, ++now);
        advance(1500);
        require(desktop.buttons().get(menu->id()) && !desktop.buttons().get("fileserverscreen_file 0"),
                "Escape did not retire rows and return to the authorized menu");
        if (scenario != "permission-error" && scenario != "bad-denial")
            require(!desktop.takeError(), "File-server tour reported a controller error");
        require(diskSnapshot(home) == disk, "File-server browsing saved implicitly");
        if (full) {
            // The synthetic host has no canonical caught consequences. End the remote
            // connection before advancing the world for mail delivery.
            click("worldmap_connect");
            require(!session.state()->connected, "Remote connection remained active after disconnect");
            click("disconnectedscreen_click 0 127.0.0.1");
            advance(1000);
            if (scenario == "observations") {
                click("hud_sendmail");
                const auto attachment = session.state()->draft.attachment;
                observed(16 | 2048, 32);
                session.state()->draft.attachment.reset();
                observed(2048, 16 | 32);
                session.state()->draft.attachment = attachment;
                observed(16 | 2048, 32);
                click("sendmail_close");
            }
            const auto draft = session.state()->draft;
            session.save(*shared->sessions, *shared->content);
            const auto restored = shared->sessions->load(session.state()->profile, *shared->content);
            require(restored && restored->state.draft.attachment == draft.attachment && draft.attachment &&
                        restored->state.draft.to == draft.to && restored->state.draft.subject == draft.subject &&
                        restored->state.draft.body == draft.body,
                    "Saved copied-Data attachment or mission reply fields did not survive reload");
            const auto cursor = session.state()->worldNextUpdate;
            const auto account = session.state()->account;
            const auto savedFiles = diskSnapshot(home);
            click("hud_sendmail");
            click("sendmail_send");
            require(!desktop.buttons().get("sendmail_title") && session.state()->draft == SessionDraft{} &&
                        session.state()->mail->pending.size() == 1 &&
                        session.state()->mail->pending[0].draft.attachment == draft.attachment &&
                        session.state()->worldNextUpdate == cursor,
                    "Copied Data was not admitted by the actual Send control");
            session.state()->speed = 1;
            session.state()->date = std::max(session.state()->date, cursor + 1);
            advance(0);
            if (const auto error = desktop.takeError())
                throw std::runtime_error("Copied-Data delivery failed: " + *error);
            require(session.state()->mail->pending.empty() && session.state()->missions.empty() &&
                        session.state()->account.logs.size() == account.logs.size() + 1 &&
                        session.state()->messages.size() == 3 && session.state()->account.balance == account.balance &&
                        session.state()->uplinkRating == 2 && diskSnapshot(home) == savedFiles &&
                        !desktop.messages().visible(),
                    "The real copy/Memory/Reply/attachment/Send path did not complete the test mission");
            session.save(*shared->sessions, *shared->content);
            GameSession completed;
            auto accepted = prepareSession(*shared->sessions, *shared->content, profile, {});
            completed.publish(accepted, *shared->content);
            require(completed.state()->mail->pending.empty() && completed.state()->missions.empty() &&
                        completed.state()->draft == SessionDraft{} &&
                        completed.state()->account == session.state()->account,
                    "Completed copied-Data Send did not survive session reload");
        }
    }
    std::cout << "Authorized file server, native rows, default/custom firewall, targeting, stale lifetimes, scrolling "
                 "and failures passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5 && argc != 7) return 2;
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]), std::filesystem::path(argv[3]),
            std::filesystem::path(argv[4]), argc == 7 ? std::filesystem::path(argv[5]).string() : "macos",
            argc == 7 ? std::filesystem::path(argv[6]) : std::filesystem::path{});
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
