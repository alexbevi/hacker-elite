// SPDX-License-Identifier: GPL-3.0-or-later
#include "file_bank_fixture.h"
#include "company_world_fixture.h"
#include "game/game_date.h"
#include "desktop_arrival_sounds.h"
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "ui/task_windows.h"
#include <SDL3/SDL_main.h>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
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
void taskWindowOrdering() {
    struct Window : TaskWindow {
        Window(TaskHandle handle, std::vector<TaskHandle> &drawn, std::vector<TaskHandle> &raised)
            : handle(handle), drawn(drawn), raised(raised) {}
        TaskHandle task() const override { return handle; }
        bool active() const override { return live; }
        void draw() override { drawn.push_back(handle); }
        void raise() override { raised.push_back(handle); }

        TaskHandle handle;
        std::vector<TaskHandle> &drawn, &raised;
        bool live = true;
    };
    struct Tool : Window { using Window::Window; };
    struct Tracker : Window { using Window::Window; };

    constexpr TaskHandle first{1, 1}, middle{1, 2}, last{1, 3};
    std::vector<TaskHandle> drawn, raised, serviced;
    TaskWindows windows;
    windows.add(std::make_unique<Tool>(first, drawn, raised));
    windows.add(std::make_unique<Tracker>(middle, drawn, raised));
    windows.add(std::make_unique<Tool>(last, drawn, raised));
    for (auto *tool : windows.ofType<Tool>()) {
        serviced.push_back(tool->task());
        if (tool->task() == first)
            windows.raiseToFront(first);
    }
    windows.draw();
    windows.raise();
    require(serviced == std::vector{first, last} && drawn == std::vector{middle, last, first} && raised == drawn,
            "Task window stacking changed specialist service order or diverged between draw and raise");

    auto *firstTool = dynamic_cast<Tool *>(windows.find(first));
    require(firstTool, "Raised Tool disappeared from lookup");
    firstTool->live = false;
    windows.removeInactive<Tracker>();
    require(windows.find(first), "Tracker retirement removed a Tool before its service pass");
    windows.removeInactive<Tool>();
    windows.remove(last);
    drawn.clear();
    raised.clear();
    windows.draw();
    windows.raise();
    require(!windows.find(first) && !windows.find(last) && drawn == std::vector{middle} && raised == drawn,
            "Removed task window survived in lookup or stacking order");
}
void run(const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &font) {
    taskWindowOrdering();
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Software", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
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
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        shared->locale = std::move(locale);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("software-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Software" + std::to_string(++serial), "software-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create software checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        auto &model = *session.state();
        model.bootComplete = true;
        model.gateway.memory = 128;
        Test::resizeBank(model.gateway.files, model.gateway.memory);
        model.speed = 1;
        model.route = {"127.0.0.1"};
        model.connected = false;
        model.links = {model.account.bank, "234.773.0.666"};
        model.validate(*shared.content);
        // Settle the initial world sweep before checking UI-only state changes.
        auto sweep = session.prepareSecurity(SecurityEvent::Update);
        session.commitSecurity(sweep);
    };
    const auto click = [&](Desktop &desktop, std::string_view id, std::uint32_t now,
                           Uint32 type = SDL_EVENT_MOUSE_BUTTON_UP) {
        auto b = desktop.buttons().get(id);
        if (!b)
            throw std::runtime_error("Missing software control: " + std::string(id));
        SDL_Event e{};
        e.type = type;
        e.button.windowID = SDL_GetWindowID(window.get());
        e.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                            &e.button.y));
        if (type == SDL_EVENT_MOUSE_MOTION) {
            const auto x = e.button.x, y = e.button.y;
            e.motion.windowID = SDL_GetWindowID(window.get());
            e.motion.x = x;
            e.motion.y = y;
        }
        desktop.event(e, now);
    };
    const auto open = [&](Desktop &desktop) {
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_software", 1001);
    };
    const auto capture = [&] {
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> p(SDL_RenderReadPixels(renderer.get(), nullptr),
                                                                      SDL_DestroySurface);
        check(bool(p));
        check(SDL_RenderPresent(renderer.get()));
        return p;
    };
    const auto frame = [&](Desktop &desktop) {
        desktop.draw();
        return capture();
    };
    const auto caption = [&](Desktop &desktop, std::string_view id) {
        const auto b = desktop.buttons().get(id);
        require(bool(b), "Software caption is absent");
        return b->caption;
    };
    const auto send = [&](Desktop &desktop, float x, float y, Uint32 type, std::uint32_t now) {
        SDL_Event e{};
        e.type = type;
        float wx = 0, wy = 0;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), x, y, &wx, &wy));
        if (type == SDL_EVENT_MOUSE_MOTION) {
            e.motion.windowID = SDL_GetWindowID(window.get());
            e.motion.x = wx;
            e.motion.y = wy;
        } else {
            e.button.windowID = SDL_GetWindowID(window.get());
            e.button.button = SDL_BUTTON_LEFT;
            e.button.x = wx;
            e.button.y = wy;
        }
        desktop.event(e, now);
    };
    const auto cue = [&](Desktop &desktop, unsigned count = 1) {
        auto commands = desktop.takeSoundCommands();
        require(commands.size() == count, "Wrong software cue count");
        for (const auto &command : commands) {
            const auto *play = std::get_if<PlaySound>(&command);
            require(play && play->resource == "sounds/softwaremenu.wav" && play->gain == 1,
                    "Wrong menu sound or fabricated run cue");
        }
    };
    const auto settle = [&](Desktop &desktop) {
        desktop.update(1501);
        cue(desktop);
    };
    for (const std::string_view variant : {"program", "version", "rounded", "removed", "missing-art"}) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.files = Test::placedFiles(model.gateway.memory, {{{"Tutorial",2,4,0,0,variant == "rounded" ? 2.04f : 1.0f,10},17}});
        if (variant == "version")
            model.gateway.files.insert({"Tutorial",2,4,0,0,2,10},40);
        model.validate(*shared->content);
        const auto record = encodeSessionRecord(model, *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 10", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        std::string control = "hud_software 0";
        std::uint32_t now = 2003;
        if (variant == "version") {
            click(desktop, control, now, SDL_EVENT_MOUSE_MOTION);
            desktop.update(3004);
            cue(desktop);
            desktop.update(3504);
            control = "hud_version 0";
            now = 3505;
        }
        if (variant == "removed")
            model.gateway.files.format();
        const auto image = root / "graphics/close_h.tif", parked = root / "parked-software-tutorial-close.tif";
        if (variant == "missing-art")
            fs::rename(image, parked);
        const auto selected = desktop.buttons().get(control);
        click(desktop, control, now);
        if (variant == "missing-art")
            fs::rename(parked, image);
        if (variant == "program" || variant == "version") {
            const auto task = session.tasks()->first("Tutorial");
            const auto registered = session.tasks()->record(task);
            const auto error = desktop.takeError();
            require(registered && registered->version == 1 && session.tasks()->snapshot().size() == 1 &&
                        desktop.buttons().get("tutorial_title " + std::to_string(task.instance)) &&
                        desktop.buttons().get("svb_priority 0") && !desktop.buttons().get("hud_swmenu 10") &&
                        !desktop.messages().visible() && !error,
                    ("Software selection failed for " + std::string(variant) + ": " +
                     error.value_or(registered ? "task exists, presentation differs" : "no task")).c_str());
            const auto commands = desktop.takeSoundCommands();
            const auto *play = commands.size() == 1 ? std::get_if<PlaySound>(&commands.front()) : nullptr;
            require(play && play->resource == "sounds/runsoftware.wav" && play->gain == 1,
                    "Accepted launch did not request the native run cue");
            click(desktop, "tutorial_close " + std::to_string(task.instance), now + 1);
            desktop.update(now + 2);
            require(session.tasks()->snapshot().empty() && !desktop.buttons().get("svb_priority 0"),
                    "Software-launched task survived Close");
            require(encodeSessionRecord(model, *shared->content) == record,
                    "Launching Tutorial changed saved world state");
        } else {
            require(session.tasks()->snapshot().empty() && !desktop.buttons().get("svb_priority 0") &&
                        !desktop.buttons().get("tutorial_title 1"),
                    "Rejected software selection left a task running");
            if (variant == "missing-art")
                require(desktop.messages().visible() && desktop.takeError() &&
                            desktop.buttons().get(control) == selected,
                        "Failed task view did not retain the launcher and report failure");
            else
                require(!desktop.messages().visible() && !desktop.buttons().get("hud_swmenu 10"),
                        "Unmatched Tutorial selection did not close silently");
            cue(desktop, 0);
        }
        require(snapshot(root / "active") == files, "Software launch wrote profile data");
        frame(desktop);
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.files = Test::placedFiles(model.gateway.memory, {{{"File_Copier",2,1,0,0,1,1},40}, {{"Tutorial",2,4,0,0,1,10},17}, {{"File_Deleter",2,1,0,0,1,1},15}, {{"File_Copier",2,1,0,0,2.04f,1},14}, {{"File_Copier",2,1,0,0,2,1},50}, {{"File_Copier",2,1,0,0,2,1},55}});
        model.validate(*shared->content);
        const auto record = encodeSessionRecord(model, *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        const auto category = desktop.buttons().get("hud_swmenu 1");
        if (!category)
            throw std::runtime_error("Software menu failed: " + desktop.takeError().value_or("no error reported"));
        require(category && category->bounds.x == 3 && category->bounds.y == 678 && category->bounds.w == 100,
                "Software menu did not begin at the native anchor");
        desktop.update(1498);
        require(category->bounds.y == 577, "Category slide completed early");
        desktop.update(1499);
        require(category->bounds.y == 576 && desktop.buttons().get("hud_swmenu 10")->bounds.y == 678,
                "Category slide final geometry changed");
        cue(desktop);
        unsigned presses = 0;
        desktop.buttons().setPressFeedback([&] { ++presses; });
        click(desktop, "hud_swmenu 1", 1500, SDL_EVENT_MOUSE_BUTTON_DOWN);
        click(desktop, "hud_swmenu 2", 1500, SDL_EVENT_MOUSE_BUTTON_DOWN);
        click(desktop, "hud_swmenu 10", 1500, SDL_EVENT_MOUSE_BUTTON_DOWN);
        require(presses == 1, "Category availability/File Utilities press callbacks changed");
        click(desktop, "hud_swmenu 1", 1501, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        const auto copier = desktop.buttons().get("hud_software 0"), deleter = desktop.buttons().get("hud_software 1");
        require(copier && deleter && copier->caption == "File_Copier v2.0" && deleter->caption == "File_Deleter v1.0" &&
                    !desktop.buttons().get("hud_software 2") && copier->bounds.x == 105 && deleter->bounds.y == 576,
                "Program grouping, maximum version, file order or anchor changed");
        desktop.update(1751);
        require(deleter->bounds.y == 559, "Program rows did not fan upward");
        click(desktop, "hud_software 0", 1800, SDL_EVENT_MOUSE_MOTION);
        send(desktop, 600, 730, SDL_EVENT_MOUSE_MOTION, 1801);
        require(desktop.buttons().getCurrentButton() == copier && !desktop.buttons().highlighted(),
                "Blank motion lost retained program name");
        desktop.update(2800);
        require(!desktop.buttons().get("hud_version 0"), "Version menu lost its strict deadline");
        desktop.update(2801);
        cue(desktop);
        require(desktop.buttons().get("hud_version 0")->bounds.x == 247 &&
                    desktop.buttons().get("hud_version 0")->bounds.w == 120 &&
                    caption(desktop, "hud_version 0") == "File_Copier v1.0" &&
                    caption(desktop, "hud_version 1") == "File_Copier v2.0" &&
                    caption(desktop, "hud_version 2") == "File_Copier v2.0" &&
                    caption(desktop, "hud_version 3") == "File_Copier v2.0" && !desktop.buttons().get("hud_version 4"),
                "Version copies were sorted/deduplicated or used the wrong anchor");
        desktop.update(3301);
        frame(desktop);
        click(desktop, "hud_swmenu 1", 3302, SDL_EVENT_MOUSE_MOTION);
        require(bool(desktop.buttons().get("hud_version 0")), "Same-category hover removed an existing version menu");
        cue(desktop, 0);
        click(desktop, "hud_swmenu 2", 3303, SDL_EVENT_MOUSE_MOTION);
        require(!desktop.buttons().get("hud_software 0") && !desktop.buttons().get("hud_version 0"),
                "Empty category retained submenus");
        cue(desktop, 0);
        click(desktop, "hud_swmenu 1", 3304, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(3804);
        click(desktop, "hud_software 0", 3805, SDL_EVENT_MOUSE_BUTTON_UP);
        require(!desktop.buttons().get("hud_swmenu 1") && !desktop.messages().visible() &&
                    session.tasks()->first("File_Copier"),
                "Matching rounded File Copier version did not launch");
        desktop.update(10000);
        require(desktop.buttons().get("filecopier_progress 1") &&
                    session.tasks()->record(session.tasks()->first("File_Copier"))->version == 2,
                "Launched File Copier lost its native view or selected version");
        const auto commands = desktop.takeSoundCommands();
        require(commands.size() == 1 && std::get<PlaySound>(commands.front()).resource == "sounds/runsoftware.wav",
                "File Copier launch did not publish its run cue");
        require(encodeSessionRecord(model, *shared->content) == record && snapshot(root / "active") == files,
                "Software browsing/selection changed records or files");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.files.insert({"File_Copier",2,1,0,0,1,1},40);
        model.validate(*shared->content);
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 1", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        click(desktop, "hud_software 0", 2003, SDL_EVENT_MOUSE_MOTION);
        click(desktop, "hud_status", 2004, SDL_EVENT_MOUSE_MOTION);
        desktop.update(3004);
        require(!desktop.buttons().get("hud_version 0"), "Foreign current control opened versions");
        click(desktop, "hud_software 0", 3005, SDL_EVENT_MOUSE_MOTION);
        desktop.update(5000);
        require(!desktop.buttons().get("hud_version 0"), "One-shot deadline restarted on the same row");
        click(desktop, "hud_software 1", 5001, SDL_EVENT_MOUSE_MOTION);
        click(desktop, "hud_software 0", 5002, SDL_EVENT_MOUSE_MOTION);
        const auto passive = desktop.buttons().add("software-passive", {600, 730, 10, 10});
        passive->on(PointerAction::Move, {});
        passive->on(PointerAction::Up, {});
        send(desktop, 601, 731, SDL_EVENT_MOUSE_MOTION, 5003);
        send(desktop, 601, 731, SDL_EVENT_MOUSE_BUTTON_UP, 5004);
        require(bool(desktop.buttons().get("hud_swmenu 1")), "Passive release dismissed software");
        model.speed = 0;
        desktop.update(7000);
        require(!desktop.buttons().get("hud_version 0"), "Paused HUD advanced version policy");
        model.speed = 1;
        desktop.update(7001);
        require(bool(desktop.buttons().get("hud_version 0")), "Resume lost UI-time deadline/passive name");
        cue(desktop);
        desktop.buttons().remove(passive);
        send(desktop, 600, 730, SDL_EVENT_MOUSE_BUTTON_DOWN, 7002);
        require(bool(desktop.buttons().get("hud_swmenu 1")), "Outside down dismissed software");
        SDL_Event ignored{};
        ignored.type = SDL_EVENT_KEY_DOWN;
        ignored.key.key = SDLK_ESCAPE;
        desktop.event(ignored, 7002);
        ignored = {};
        ignored.type = SDL_EVENT_MOUSE_BUTTON_UP;
        ignored.button.windowID = SDL_GetWindowID(window.get()) + 100;
        ignored.button.button = SDL_BUTTON_LEFT;
        desktop.event(ignored, 7002);
        ignored.button.windowID = SDL_GetWindowID(window.get());
        ignored.button.button = SDL_BUTTON_RIGHT;
        desktop.event(ignored, 7002);
        require(bool(desktop.buttons().get("hud_swmenu 1")), "Escape/right/foreign release dismissed software");
        send(desktop, 600, 730, SDL_EVENT_MOUSE_BUTTON_UP, 7003);
        require(!desktop.buttons().get("hud_swmenu 1"), "Blank release did not dismiss software");
        cue(desktop, 0);
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        Test::editFile(session.state()->gateway.files, 0, [](FileData &file) { file.version = 2.04f; });
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 1", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        click(desktop, "hud_software 0", 2003);
        require(!desktop.buttons().get("hud_swmenu 1") && !desktop.messages().visible(),
                "Unmatched rounded version fabricated a task result");
        cue(desktop, 0);
        click(desktop, "hud_software", 2004);
        desktop.update(2604);
        cue(desktop);
        click(desktop, "hud_swmenu 1", 2605, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(3105);
        session.state()->gateway.files.format();
        click(desktop, "hud_software 0", 3106);
        require(!desktop.buttons().get("hud_swmenu 1") && !desktop.messages().visible(),
                "Removed program fabricated a task result");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        send(desktop, 600, 730, SDL_EVENT_MOUSE_MOTION, 1502);
        const auto color = [&](SDL_Surface &surface) {
            Uint8 r, g, b, a;
            check(SDL_ReadSurfacePixel(&surface, 4, 577, &r, &g, &b, &a));
            return std::array{r, g, b};
        };
        auto normal = frame(desktop);
        const auto normalColor = color(*normal);
        for (const auto &file : model.gateway.files.entries())
            if (file && file->data.title != "Tutorial") model.gateway.files.erase(file->id);
        click(desktop, "hud_swmenu 1", 1503, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        require(!desktop.buttons().get("hud_software 0"), "Empty available category fabricated programs");
        send(desktop, 600, 730, SDL_EVENT_MOUSE_MOTION, 1504);
        auto selected = frame(desktop);
        require(color(*selected) != normalColor, "Empty available category lost native selected drawing");
        click(desktop, "hud_swmenu 2", 1505, SDL_EVENT_MOUSE_MOTION);
        cue(desktop, 0);
        send(desktop, 600, 730, SDL_EVENT_MOUSE_MOTION, 1506);
        auto retained = frame(desktop);
        require(color(*retained) == color(*selected), "Unavailable hover cleared the native empty-menu selection");
        click(desktop, "hud_swmenu 1", 1507, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        click(desktop, "hud_swmenu 1", 1508, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        model.gateway.files.insert({"File_Copier",2,1,0,0,1,1},14);
        click(desktop, "hud_swmenu 1", 1509, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        require(bool(desktop.buttons().get("hud_software 0")),
                "Empty submenu visibility blocked a fresh inventory scan");
    }
    for (const auto variant : {"bad-category", "bad-tooltip"}) {
        auto shared = sharedData(variant);
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        require(!desktop.buttons().get("hud_swmenu 1") && desktop.buttons().get("linksscreen_link 0") &&
                    desktop.messages().visible() && desktop.takeError(),
                "Software text preparation published a partial menu or retired its remote");
        cue(desktop, 0);
    }
    for (const auto variant : {"bad-label", "bad-version"}) {
        auto shared = sharedData(variant);
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        const auto category = desktop.buttons().get("hud_swmenu 1");
        click(desktop, "hud_swmenu 1", 1502, SDL_EVENT_MOUSE_MOTION);
        require(desktop.buttons().get("hud_swmenu 1") == category && !desktop.buttons().get("hud_software 0") &&
                    desktop.messages().visible() && desktop.takeError(),
                "Failed software browse published controls or lost accepted menu");
        require(desktop.buttons().findAt({4, 577})->id() == "msgbox_background",
                "Launcher raising exposed controls above its modal");
        cue(desktop, 0);
        desktop.update(10000);
        require(!desktop.takeError(), "Failed software browse retried");
    }
    {
        auto shared = sharedData("bad-version-row");
        GameSession session;
        prepare(*shared, session);
        session.state()->gateway.files = Test::placedFiles(session.state()->gateway.memory, {{{"File_Copier",2,1,0,0,1,1},14}, {{"File_Copier",2,1,0,0,2,1},40}});
        session.state()->validate(*shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 1", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        click(desktop, "hud_software 0", 2003, SDL_EVENT_MOUSE_MOTION);
        const auto program = desktop.buttons().get("hud_software 0");
        desktop.update(3004);
        require(desktop.buttons().get("hud_software 0") == program && !desktop.buttons().get("hud_version 0") &&
                    desktop.messages().visible() && desktop.takeError(),
                "Failed deadline preparation published versions or retired programs");
        cue(desktop, 0);
        desktop.update(10000);
        require(!desktop.takeError(), "Failed deadline retried");
    }
    for (const auto variant : {"bad-notice-title", "bad-notice-body", "translation"}) {
        auto shared = sharedData(variant);
        GameSession session;
        prepare(*shared, session);
        if (variant == std::string_view("translation"))
            require(ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                    "Translation changed gameplay identity");
        const auto catalog = root / "software-translation/locales/en.json";
        std::vector<std::uint8_t> original;
        if (variant == std::string_view("translation")) {
            original = Detail::readFile(catalog, 65536);
            std::ofstream changed(catalog);
            changed << "changed after content load";
        }
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 1", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2102);
        frame(desktop);
        const bool translated = variant == std::string_view("translation");
        const auto id = translated ? "hud_software 0" : "hud_software 1";
        const auto program = desktop.buttons().get(id);
        if (translated)
            require(program->caption == "Copieur e\u0301 v1.0", "Translated program label failed from frozen catalogs");
        click(desktop, id, 2103);
        if (!translated) {
            require(desktop.buttons().get(id) == program && desktop.messages().visible() && desktop.takeError(),
                    "Failed selection preparation committed close or lost error");
        } else {
            require(!desktop.buttons().get("hud_swmenu 1") && !desktop.messages().visible() &&
                        session.tasks()->first("File_Copier"),
                    "Translated row did not resolve raw identity");
            desktop.update(10000);
            require(session.tasks()->record(session.tasks()->first("File_Copier"))->title == "File_Copier",
                    "Translated selection used a display label as protocol identity");
            std::ofstream restored(catalog, std::ios::binary);
            restored.write(reinterpret_cast<const char *>(original.data()), static_cast<std::streamsize>(original.size()));
        }
        if (translated) {
            const auto sounds = desktop.takeSoundCommands();
            require(sounds.size() == 1 && std::get<PlaySound>(sounds.front()).resource == "sounds/runsoftware.wav",
                    "Translated File Copier launch lost its run cue");
        } else cue(desktop, 0);
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        const auto menu = desktop.buttons().get("hud_swmenu 1");
        click(desktop, "hud_status", 1502);
        require(desktop.buttons().get("status_title") && desktop.buttons().get("hud_swmenu 1") == menu,
                "Status retired software");
        click(desktop, "worldmap_smallmap", 1503);
        require(desktop.buttons().get("worldmap_largemap") && desktop.buttons().get("hud_swmenu 1") == menu,
                "Map expansion retired software");
        desktop.takeSoundCommands();
        click(desktop, "hud_hardware", 1504);
        click(desktop, "hw_showgateway", 1505);
        require(desktop.buttons().get("gateway_background") && desktop.buttons().get("hud_swmenu 1") == menu,
                "Layout retired software");
        click(desktop, "hud_software", 1506);
        require(!desktop.buttons().get("hud_swmenu 1") && desktop.buttons().get("gateway_background"),
                "Software toggle retired sibling layout");
        session.state()->gateway.files.insert({"Unknown_App",2,1,0,0,1,1},40);
        click(desktop, "hud_software", 1507);
        require(desktop.buttons().get("hud_swmenu 1") && !desktop.messages().visible(),
                "File metadata did not admit an additional program");
        desktop.update(2107);
        click(desktop, "hud_swmenu 1", 2500, SDL_EVENT_MOUSE_MOTION);
        require(caption(desktop, "hud_software 2") == "Unknown_App v1.0",
                "Additional program lost its canonical title or category");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &initial = *session.state();
        Test::addCompanyWorld(initial);
        initial.setCampaignProgramVersion("revelation", 2.5f);
        auto &computers = initial.companyWorld->computers;
        computers[0].revelationVersion = 1.5f;
        auto infectionTime = GameDate(initial.date - 86400).fields();
        infectionTime.hour = 16;
        infectionTime.minute = 4;
        computers[0].revelationDate = GameDate::fromFields(infectionTime)->seconds();
        computers[0].running = false;
        computers[1].revelationVersion = 1.25f;
        initial.plotInfections = std::vector<std::string>{Test::companyInternal, Test::companyPublic};
        initial.gateway.files = Test::placedFiles(initial.gateway.memory,
            {{{"Revelation_Tracker", 2, 3, 0, 0, 1.0f, 10}, 17}});

        session.save(*shared->sessions, *shared->content);
        auto opening = prepareSession(*shared->sessions, *shared->content, initial.profile, {}, {}, nullptr,
                                      shared->resources->reader());
        session.publish(opening, *shared->content);
        auto &model = *session.state();
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 10", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        require(caption(desktop, "hud_software 0") == "Revelation_Tracker v1.0",
                "The saved Revelation Tracker was not available through Software");
        click(desktop, "hud_software 0", 2003);
        const auto task = session.tasks()->first("Revelation_Tracker");
        require(task && session.revelationTracker(task) && session.tasks()->record(task)->version == 1.0f &&
                    desktop.buttons().get("svb_priority 0") && !desktop.takeError(),
                "The saved executable did not publish its Tracker task");
        const auto suffix = " " + std::to_string(task.instance);
        const auto body = "revelation_tracker_list" + suffix + " box";
        require(caption(desktop, body) == "Listening...", "The tracker lost its listening screen");
        model.speed = 0;
        const auto before = encodeSessionRecord(model, *shared->content);
        desktop.update(5999);
        require(caption(desktop, body) == "Listening...", "Tracker revealed results before the whole-second gate");
        const auto captureTracker = [&] {
            desktop.draw();
            const auto bounds = desktop.buttons().get(body)->bounds;
            auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(renderer.get(), &bounds), SDL_DestroySurface);
            check(bool(pixels));
            check(SDL_RenderPresent(renderer.get()));
            return pixels;
        };
        auto listening = captureTracker();
        desktop.update(6000);
        require(caption(desktop, body) == "Infected systems\n10.20.30.41 (time unavailable)\n10.20.30.40 at 16:4" &&
                    encodeSessionRecord(model, *shared->content) == before,
                "The first tracker scan changed order, timestamps or saved state");
        auto populated = captureTracker();
        require(std::memcmp(listening->pixels, populated->pixels, listening->pitch * listening->h) != 0,
                "The tracker changed its caption without drawing the results");

        auto &sites = model.companyWorld->computers;
        sites[1].revelationVersion = 0.0f;
        model.plotInfections->erase(model.plotInfections->begin());
        desktop.update(6001);
        require(caption(desktop, body) == "Infected systems\n10.20.30.40 at 16:4",
                "Tracker did not update immediately after a cleanup");
        sites[0].revelationVersion = 0.0f;
        sites[0].revelationDate.reset();
        desktop.update(6002);
        require(caption(desktop, body) == "Infected systems",
                "A retained clean address must keep the heading without a timestamp row");
        model.plotInfections->clear();
        desktop.update(6003);
        require(caption(desktop, body) == "No infected systems", "Tracker lost the empty result");
        model.plotInfections.reset();
        desktop.update(6004);
        require(caption(desktop, body) == "Infection history unavailable", "Tracker treated an unknown list as clean");
        click(desktop, "revelation_tracker_title" + suffix, 6005);
        require(session.tasks()->selected() == task, "Tracker title did not select its task");
        click(desktop, "revelation_tracker_close" + suffix, 6006);
        desktop.update(6007);
        require(!session.revelationTracker(task) && !desktop.buttons().get(body) &&
                    !desktop.buttons().get("scrollbar revelation_tracker_list" + suffix) &&
                    !desktop.buttons().get("svb_priority 0"),
                "Closing Tracker retained task, scrollbar or CPU controls");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto token = std::make_shared<std::atomic_bool>(false);
        const auto foreign = buttons.add("foreign", {0, 0, 1, 1});
        {
            SoftwareLauncher launcher(*renderer, shared->data, *shared->content, "en", shared->assets->fonts,
                                      shared->assets->theme, buttons, messages, session, 0);
            launcher.takeSoundCommands();
            buttons.remove("hud_swmenu 1");
            const auto replacement = buttons.add("hud_swmenu 1", {0, 0, 1, 1});
            launcher.update(500);
            require(launcher.takeError() && messages.visible() && !launcher.animating() &&
                        launcher.takeSoundCommands().empty(),
                    "Launcher ownership loss did not stop motion/cues");
            messages.close();
            launcher.update(10000);
            require(!launcher.takeError() && !messages.visible(), "Failed launcher retried");
            launcher.cancel();
            require(buttons.contains(replacement), "Launcher cancelled a foreign replacement");
            buttons.remove(replacement);
        }
        {
            SoftwareLauncher launcher(*renderer, shared->data, *shared->content, "en", shared->assets->fonts,
                                      shared->assets->theme, buttons, messages, session, 0, false, token);
            const SDL_Rect clip{1, 2, 10, 20};
            check(SDL_SetRenderClipRect(renderer.get(), &clip));
            launcher.draw();
            SDL_Rect restored{};
            check(SDL_GetRenderClipRect(renderer.get(), &restored));
            require(SDL_RenderClipEnabled(renderer.get()) && SDL_RectsEqual(&clip, &restored),
                    "Launcher drawing changed caller clip");
            check(SDL_SetRenderClipRect(renderer.get(), nullptr));
            buttons.remove("hud_swmenu 1");
            const auto replacement = buttons.add("hud_swmenu 1", {0, 0, 1, 1});
            token->store(true);
            launcher.update(500);
            launcher.cancel();
            require(buttons.contains(replacement) && buttons.contains(foreign),
                    "Cancelled launcher removed replacement or foreign controls");
            buttons.remove(replacement);
        }
        require(buttons.drawing().size() == 1 && buttons.contains(foreign), "Launcher teardown retained controls");
    }
    for (const auto name : {"feature", "target"}) {
        try {
            auto shared = sharedData(std::string("retired-") + name);
            throw std::logic_error("Retired software API accepted");
        } catch (const std::runtime_error &why) {
            const auto expected = std::string_view(name) == "feature" ? "desktop-software-v1" : "desktop.software";
            require(std::string_view(why.what()).find(expected) != std::string_view::npos,
                    "Unexpected retired software API rejection");
        }
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "\nRenderer: " << SDL_GetRendererName(renderer.get())
              << "\nSoftware launcher contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("software-launcher-contract ROOT ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string s = argv[i];
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Software: " << why.what() << '\n';
        return 1;
    }
}
