// SPDX-License-Identifier: GPL-3.0-or-later
#include "file_bank_fixture.h"
#include "inspection_scenario.h"
#include "company_world_fixture.h"
#include "game/game_date.h"
#include "game/initialized_computers.h"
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
        Window(TaskHandle handle, std::string_view phase, std::vector<TaskHandle> &drawn,
               std::vector<TaskHandle> &raised)
            : handle(handle), phase(phase), drawn(drawn), raised(raised) {}
        TaskHandle task() const override { return handle; }
        bool active() const override { return live; }
        TaskWindowService updateService() const override { return {phase}; }
        void draw() override { drawn.push_back(handle); }
        void raise() override { raised.push_back(handle); }
        LayoutControls layoutControls() const override { return {primary, additional}; }

        std::array<std::shared_ptr<Button>, 1> primary, additional;
        TaskHandle handle;
        std::string_view phase;
        std::vector<TaskHandle> &drawn, &raised;
        bool live = true;
    };
    constexpr TaskHandle first{1, 1}, middle{1, 2}, last{1, 3};
    std::vector<TaskHandle> drawn, raised, serviced;
    TaskWindows windows;
    auto firstWindow = std::make_unique<Window>(first, "tools", drawn, raised);
    auto *firstTool = firstWindow.get();
    ButtonManager buttons, otherButtons;
    const auto title = buttons.add("title", {0, 0, 20, 12});
    const auto editor = buttons.add("editor", {0, 12, 50, 12});
    const auto unrelated = otherButtons.add("title", {0, 0, 20, 12});
    firstTool->primary = {title};
    firstTool->additional = {editor};
    windows.add(std::move(firstWindow));
    windows.add(std::make_unique<Window>(middle, "tracker", drawn, raised));
    windows.add(std::make_unique<Window>(last, "tools", drawn, raised));
    for (auto *tool : windows.updating("tools")) {
        serviced.push_back(tool->task());
        if (tool->task() == first)
            windows.place(first, TaskWindows::StackPlacement::Front);
    }
    windows.draw();
    windows.raise();
    require(serviced == std::vector{first, last} && drawn == std::vector{middle, last, first} && raised == drawn,
            "Task window stacking changed specialist service order or diverged between draw and raise");

    require(windows.find(first) == firstTool, "Raised Tool disappeared from lookup");
    require(windows.layoutOwner(title) == firstTool && windows.layoutOwner(editor) == firstTool &&
                !windows.layoutOwner(unrelated) && !windows.layoutOwner(nullptr),
            "Task reload did not use control identity across both layout groups");
    windows.place(first, TaskWindows::StackPlacement::Back);
    drawn.clear();
    raised.clear();
    windows.draw();
    windows.raise();
    require(drawn == std::vector{first, middle, last} && raised == drawn && windows.frontTask() == last,
            "Lowering a task window diverged between draw, hit order and front identity");

    firstTool->live = false;
    require(!windows.layoutOwner(title) && !windows.layoutOwner(editor),
            "Inactive task window accepted a layout reload");
    windows.removeInactive("tracker");
    require(windows.find(first), "Tracker retirement removed a Tool before its service pass");
    windows.removeInactive("tools");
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
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session, bool initializeGateway = false) {
        OnboardingProfile profile{{"Software" + std::to_string(++serial), "software-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create software checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            auto state = createSession(*shared.content, profile,
                                       Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                       SessionRandom(12345), token);
            if (initializeGateway) {
                Test::addCompanyWorld(state);
                state = prepareInitializedComputers(*shared.content, state,
                    [](auto) { return std::vector<std::uint8_t>{'a', '\n'}; }, true, token);
                auto &computers = state.companyWorld->computers;
                const auto gateway = std::ranges::find(computers, "127.0.0.1", &SessionComputer::address);
                require(gateway != computers.end(), "Initialized task fixture lacks a gateway");
                gateway->security.systems = {{1, 1}};
            }
            return state;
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
        auto sweep = initializeGateway ? session.prepareWorldUpdate() : session.prepareSecurity(SecurityEvent::Update);
        session.commitSecurity(sweep);
    };
    const auto taskVersionBinding = [](GameSession &session) -> ScriptHostFunction {
        using enum ScriptKind;
        return {"version", {String}, Number, [&session](Test::Scenario::Args a) {
            const auto &tasks = *session.tasks();
            const auto task = tasks.first(Test::Scenario::text(a[0]));
            return task ? double(tasks.record(task)->version) : -1.0;
        }};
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
    const Test::InspectionScenario scenario(*renderer, *window, root, "launcher.lua");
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
    for (const std::string_view variant : {"program", "version", "rounded", "removed", "missing-art",
                                           "replacement", "declined", "feedback", "feedback-silent",
                                           "reordered", "router-error"}) {
        const bool customTitle = variant == "replacement" || variant == "reordered";
        std::string_view pack;
        if (variant == "replacement" || variant == "declined") pack = "task-launch";
        if (variant == "reordered" || variant == "router-error") pack = "launch-order";
        if (variant.starts_with("feedback")) pack = variant;
        auto shared = sharedData(pack);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        std::string title = customTitle ? "Pack_Tutorial" : "Tutorial";
        if (variant == "router-error") title = "Router_Loop";
        if (variant.starts_with("feedback")) title = "Unknown_App";
        float version = customTitle ? 2.5f : 1.0f;
        if (variant == "rounded") version = 2.04f;
        model.gateway.files = Test::placedFiles(model.gateway.memory, {{{title,2,4,0,0,version,10},17}});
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
        if (variant == "program" || variant == "version" || customTitle) {
            const auto task = session.tasks()->first(title);
            const auto registered = session.tasks()->record(task);
            const auto error = desktop.takeError();
            require(registered && registered->version == version && session.tasks()->snapshot().size() == 1 &&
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
            else if (variant == "declined" || variant == "feedback")
                require(desktop.messages().visible() && !desktop.takeError() &&
                            caption(desktop, "msgbox_title") ==
                                (variant == "feedback" ? "Launch declined by pack" : "Software unavailable"),
                        "Software refusal did not display the selected unavailable notice");
            else if (variant == "feedback-silent")
                require(!desktop.messages().visible() && !desktop.takeError() && !desktop.buttons().get("hud_swmenu 10"),
                        "Replacement could not suppress the unavailable notice");
            else if (variant == "router-error") {
                const auto error = desktop.takeError();
                require(desktop.messages().visible() && error &&
                            error->find("Software launch router cannot select itself") != std::string::npos,
                        "Router self-delegation did not report its contract failure");
            } else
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
        using enum ScriptKind;
        using Test::Scenario::Args;
        unsigned presses = 0;
        desktop.buttons().setPressFeedback([&] { ++presses; });
        scenario("grouping", desktop, *shared, 1001, {
            {"presses", {}, Integer, [&](Args) { return std::int64_t(presses); }},
            taskVersionBinding(session),
            {"unchanged", {}, Boolean, [&](Args) {
                return encodeSessionRecord(model, *shared->content) == record && snapshot(root / "active") == files;
            }},
        });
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
        using enum ScriptKind;
        using Test::Scenario::Args;
        scenario("deadline", desktop, *shared, 1001, {
            {"passive", {}, Nil, [&](Args) -> ScriptValue {
                const auto passive = desktop.buttons().add("software-passive", {600, 730, 10, 10});
                passive->on(PointerAction::Move, {});
                passive->on(PointerAction::Up, {});
                return {};
            }},
            {"speed", {Integer}, Nil, [&](Args a) -> ScriptValue {
                model.speed = Test::Scenario::number(a[0]);
                return {};
            }},
        });
    }
    for (const bool replacement : {false, true}) {
        auto shared = sharedData(replacement ? "reload-routing" : "");
        const auto pack = root / "software-reload";
        shared->developmentPacks = {pack};
        if (replacement) shared->developmentPacks.push_back(root / "software-reload-routing");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.files = Test::placedFiles(model.gateway.memory, {
            {{"File_Copier", 2, 1, 0, 0, 1, 1}, 40},
            {{"File_Copier", 2, 1, 0, 0, 2, 1}, 50},
        });
        model.validate(*shared->content);
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        using enum ScriptKind;
        using Test::Scenario::Args;
        Test::Scenario::Snapshots<std::vector<std::uint8_t>> records;
        scenario(replacement ? "reload_routing" : "reload", desktop, *shared, 1001, {
            {"record", {}, Integer, [&](Args) { return records.capture(encodeSessionRecord(model, *shared->content)); }},
            {"edit", {String}, Nil, [&](Args a) -> ScriptValue {
                const auto source = root / (Test::Scenario::leaf(Test::Scenario::text(a[0])) + ".lua");
                fs::copy_file(source, pack / "src/ui/widgets/software_launcher.lua",
                              fs::copy_options::overwrite_existing);
                return {};
            }},
            {"edit_label", {String}, Nil, [&](Args a) -> ScriptValue {
                const auto source = root / (Test::Scenario::leaf(Test::Scenario::text(a[0])) + ".lua");
                fs::copy_file(source, pack / "src/ui/widgets/software_label_source.lua",
                              fs::copy_options::overwrite_existing);
                return {};
            }},
            {"launched_version", {}, Number, [&](Args) {
                const auto &tasks = *session.tasks();
                const auto tool = tasks.first("File_Copier");
                return tool ? double(tasks.record(tool)->version) : -1.0;
            }},
        });
    }
    for (const std::string_view mode : {"exact", "rounded", "duplicate", "quick", "quick-rounded",
                                       "quick-rounded-stale", "invalid-candidate"}) {
        const bool invalid = mode == "invalid-candidate";
        const bool duplicate = mode == "duplicate";
        const bool quickRounded = mode.starts_with("quick-rounded");
        std::string_view pack;
        std::string_view test = "stale_identity";
        if (mode == "quick" || quickRounded) {
            pack = "quick";
            test = mode == "quick-rounded" ? "legacy_rounded_launch" : "replacement_stale_identity";
        } else if (invalid) {
            pack = "invalid-candidate";
            test = "invalid_candidate";
        } else if (duplicate) {
            test = "duplicate_identity";
        }
        auto shared = sharedData(pack);
        GameSession session;
        prepare(*shared, session);
        auto &state = *session.state();
        auto &bank = state.gateway.files;
        const FileData program{"File_Copier", 2, 1, 0, 0, 2.f, 1};
        auto rounded = program;
        rounded.version = 2.04f;
        bank = Test::placedFiles(state.gateway.memory, {{quickRounded ? rounded : program, 40}});
        if (mode == "rounded" || invalid)
            require(bank.insert(rounded, 50).has_value(), "Cannot install rounded launcher fixture");
        if (duplicate || quickRounded)
            require(bank.insert(program, 50).has_value(), "Cannot install exact launcher fixture");
        const auto start = duplicate || quickRounded ? 50 : 40;
        const auto selected = bank.atMemory(start)->id;
        Desktop desktop(*renderer, *shared, session, state, 0, Desktop::Entry::Restored);
        open(desktop);
        using enum ScriptKind;
        using Test::Scenario::Args;
        scenario(std::string(test), desktop, *shared, 1001, {
            taskVersionBinding(session),
            {"replace_program", {}, Nil, [&](Args) -> ScriptValue {
                require(bank.erase(selected), "Selected software file was missing");
                const auto replacement = bank.insert(program, start);
                require(replacement && *replacement != selected, "Replacement software reused the selected file ID");
                return {};
            }},
        });
    }
    for (std::string_view name : {"stale", "rescan", "siblings", "full", "replacement", "rollback", "missing"}) {
        const bool custom = name == "replacement" || name == "rollback" || name == "missing";
        auto shared = sharedData(custom ? "quick" : "");
        GameSession session;
        prepare(*shared, session);
        auto &bank = session.state()->gateway.files;
        if (name == "stale") Test::editFile(bank, 0, [](FileData &file) { file.version = 2.04f; });
        if (name == "full") {
            bank.format();
            for (unsigned i = 0; i < FileBank::maxFiles; ++i)
                require(bank.insert({"Tool_" + std::to_string(i), 2, 0, 0, 0, 1, 1}).has_value(),
                        "Cannot populate launcher fixture");
        }
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        using enum ScriptKind;
        using Test::Scenario::Args;
        scenario(std::string(name), desktop, *shared, 1001, {
            {"format", {}, Nil, [&](Args) -> ScriptValue {
                bank.format();
                return {};
            }},
            {"remove_utilities", {}, Nil, [&](Args) -> ScriptValue {
                for (const auto &file : bank.entries())
                    if (file && file->data.title != "Tutorial") bank.erase(file->id);
                return {};
            }},
            {"install", {String}, Nil, [&](Args a) -> ScriptValue {
                require(bank.insert({Test::Scenario::text(a[0]), 2, 1, 0, 0, 1, 1}, 40).has_value(),
                        "Cannot install test utility");
                return {};
            }},
        });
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
    for (const std::string_view variant : {"lookup-view", "lookup-invalid", "lookup-background"}) {
        auto shared = sharedData(variant);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.files = Test::placedFiles(model.gateway.memory, {{{"IP_Lookup", 2, 2, 0, 0, 1.f, 10}, 17}});
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 10", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        require(caption(desktop, "hud_software 0") == "IP_Lookup v1.0", "Lookup missing from the software menu");
        click(desktop, "hud_software 0", 2003);
        const auto task = session.tasks()->first("IP_Lookup");
        if (variant == "lookup-invalid") {
            const auto error = desktop.takeError();
            require(error && error->find("Editor requires a stationary region on this view") != std::string::npos,
                    "Invalid Lookup region did not report the editor error");
            require(!task && !desktop.buttons().get("svb_priority 0") &&
                        std::ranges::none_of(desktop.buttons().drawing(), [](const auto &row) {
                            return row.button->id().starts_with("iplookup_");
                        }),
                    "Failed Lookup view left a task, CPU row or controls");
            continue;
        }
        require(task && session.ipLookup(task) && !desktop.takeError(), "Lookup replacement did not launch");
        if (variant == "lookup-background") {
            require(!session.tasks()->selected() && desktop.buttons().get("svb_priority 0"),
                    "Desktop startup overrode the selected background launch rule");
            click(desktop, "iplookup_close " + std::to_string(task.instance), 2004);
            require(!session.tasks()->contains(task) && !desktop.takeError(),
                    "Background task lost its window or close action");
            continue;
        }
        const Test::InspectionScenario lookup(*renderer, *window, root, "ip_lookup_window.lua");
        lookup("play", desktop, *shared, 2003, {
            {"instance", {}, ScriptKind::String, [&](auto) { return std::to_string(task.instance); }},
            {"same_task", {}, ScriptKind::Boolean, [&](auto) { return session.tasks()->first("IP_Lookup") == task; }},
        });
        require(!session.tasks()->contains(task) && !desktop.buttons().get("svb_priority 0"),
                "Closing the Lookup replacement left its task or CPU row");
    }
    for (const bool probe : {false, true}) {
        auto shared = sharedData();
        const auto pack = root / "software-lookup-reload";
        fs::copy_file(pack / "moved.json", pack / "manifest.json", fs::copy_options::overwrite_existing);
        shared->developmentPacks = {base, pack};
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        const std::string title = probe ? "IP_Probe" : "IP_Lookup";
        model.gateway.files = Test::placedFiles(model.gateway.memory, {{{title, 2, 2, 0, 0, 1.f, 10}, 17}});
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 10", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        click(desktop, "hud_software 0", 2003);
        const auto task = session.tasks()->first(title);
        require(task && session.ipLookup(task) && session.ipProbe(task) == probe && !desktop.takeError(),
                "Reload fixture IP tool did not launch");

        const auto files = snapshot(root / "active");
        const Test::InspectionScenario lookup(*renderer, *window, root, "ip_lookup_window.lua");
        using enum ScriptKind;
        lookup("reload", desktop, *shared, 2003, {
            {"instance", {}, String, [&](auto) { return std::to_string(task.instance); }},
            {"same_task", {}, Boolean, [&](auto) {
                return session.tasks()->first(title) == task && session.tasks()->selected() == task;
            }},
            {"probe", {}, Boolean, [&](auto) { return probe; }},
        });
        require(!session.tasks()->contains(task) && snapshot(root / "active") == files,
                "Reloaded IP tool survived Close or wrote profile data");
    }
    for (const float version : {1.f, 2.f, 3.f}) {
        auto shared = sharedData("task-launch");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        constexpr auto title = "Pack_Address_Tool";
        model.gateway.files = Test::placedFiles(model.gateway.memory, {{{title, 2, 2, 0, 0, version, 10}, 17}});
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 10", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        click(desktop, "hud_software 0", 2003);

        const auto task = session.tasks()->first(title);
        const auto error = desktop.takeError();
        if (version == 2) {
            const auto record = session.tasks()->record(task);
            require(record && record->version == version && session.ipProbe(task) && !error &&
                        desktop.buttons().get("ipprobe_display " + std::to_string(task.instance)) &&
                        desktop.buttons().get("svb_priority 0"),
                    "The installed pack program did not open the selected Probe task");
            const auto commands = desktop.takeSoundCommands();
            require(commands.size() == 1 && std::get<PlaySound>(commands.front()).resource == "sounds/runsoftware.wav",
                    "Pack launch did not publish the run cue");
            click(desktop, "ipprobe_close " + std::to_string(task.instance), 2004);
            require(session.tasks()->snapshot().empty(), "Pack-launched Probe survived Close");
        } else {
            require(session.tasks()->snapshot().empty() && !desktop.buttons().get("svb_priority 0") &&
                        desktop.messages().visible(),
                    "Rejected pack capability left a task or skipped its notice");
            require(version == 1 ? !error : error && error->find("Unknown installed software task capability") != std::string::npos,
                    "Launcher did not distinguish a declined selection from an invalid capability");
            cue(desktop, 0);
        }
    }
    fs::copy_file(root / "file-utility-del.tif", root / "graphics/software/del.tif");
    for (const auto &[version, prefix] : {std::pair{1.f, "filecopier"},
                                          std::pair{2.f, "filedeleter"}, std::pair{3.f, "defrag"}}) {
        auto shared = sharedData("task-launch");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        constexpr auto title = "Pack_File_Utility";
        model.gateway.files = Test::placedFiles(model.gateway.memory, {{{title, 2, 2, 0, 0, version, 1}, 17}});
        model.gateway.snapshot.reset();

        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 1", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        click(desktop, "hud_software 0", 2003);

        const auto task = session.tasks()->first(title);
        const auto record = session.tasks()->record(task);
        const auto suffix = " " + std::to_string(task.instance);
        const auto control = std::string(prefix);
        const auto error = desktop.takeError();
        require(record && record->version == version && !error &&
                    desktop.buttons().get(control + "_progress" + suffix) && desktop.buttons().get("svb_priority 0"),
                ("Pack file utility failed for " + control + ": " + error.value_or("missing task or window")).c_str());
        if (version == 1) {
            const auto *source = model.gateway.files.atMemory(17);
            require(source, "Pack Copier source fixture is missing");
            auto target = session.prepareGatewayFileTarget({source->id, 17});
            require(target.outcome() == FileTargetOutcome::Copier, "Pack Copier did not accept a gateway target");
            session.commitFileTarget(target);
            const auto *copier = session.fileCopier(task);
            require(copier && copier->required > 0, "Pack Copier did not retain the loaded gateway definitions");
        }
        click(desktop, control + "_close" + suffix, 2004);
        desktop.update(2005);
        require(session.tasks()->snapshot().empty(), "Pack file utility survived Close");
    }
    for (const std::string_view variant : {"", "task-launch", "legacy-lan-launch", "alternate-lan-launch"}) {
        const bool custom = variant == "task-launch";
        const bool alternateLan = variant == "alternate-lan-launch";
        const bool otherTools = variant.empty() || custom;
        auto shared = sharedData(variant);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.files = Test::placedFiles(model.gateway.memory, {
            {{custom ? "Pack_Log_Delete" : "Log_Deleter", 2, 2, 0, 0, 1.5f, 1}, 14},
            {{custom ? "Pack_Log_Recover" : "Log_UnDeleter", 2, 2, 0, 0, 2.f, 1}, 17},
            {{custom ? "Pack_Log_Edit" : "Log_Modifier", 2, 2, 0, 0, 3.f, 1}, 20},
            {{custom ? "Pack_Decrypter" : "Decrypter", 2, 2, 0, 0, 1.5f, 4}, 23},
            {{custom ? "Pack_Decypher" : "Decypher", 2, 2, 0, 0, 2.5f, 4}, 26},
            {{custom ? "Pack_Lan_Scan" : "LAN_Scan", 2, 2, 0, 0, 2.5f, 6}, 35},
            {{custom ? "Pack_Firewall_Disabler" : "Firewall_Disable", 2, 2, 0, 0, 1.5f, 3}, 38},
            {{custom ? "Pack_Proxy_Disabler" : "Proxy_Disable", 2, 2, 0, 0, 2.5f, 3}, 41},
            {{custom ? "Pack_Password_Tool" : "Password_Breaker", 2, 2, 0, 0, 2.5f, 4}, 44},
            {{custom ? "Pack_Dictionary_Tool" : "Dictionary_Hacker", 2, 2, 0, 0, 1.f, 4}, 47},
            {{custom ? "Pack_Monitor_Tool" : "Monitor_Bypass", 2, 2, 0, 0, 2.5f, 5}, 50},
        });
        if (custom) {
            require(model.gateway.files.insert({"Log_Modifier", 2, 2, 0, 0, 1.f, 1}, 29).has_value(),
                    "Could not install the declined log tool");
            require(model.gateway.files.insert({"Decypher", 2, 2, 0, 0, 1.f, 4}, 32).has_value(),
                    "Could not install the declined challenge tool");
        }

        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        const Test::InspectionScenario launch(*renderer, *window, root, "file_tool_launch.lua");
        using enum ScriptKind;
        const std::vector<ScriptHostFunction> inspection{
            {"custom", {}, Boolean, [&](auto) { return custom; }},
            {"selected_instance", {}, Integer, [&](auto) { return std::int64_t(session.tasks()->selected().instance); }},
            {"selected_bypass_kind", {}, Integer, [&](auto) {
                const auto *task = session.securityBypass(session.tasks()->selected());
                return task ? std::int64_t(task->kind) : 0;
            }},
            {"selected_title", {}, String, [&](auto) {
                const auto task = session.tasks()->record(session.tasks()->selected());
                return task ? task->title : std::string{};
            }},
            {"selected_version", {}, Number, [&](auto) {
                const auto task = session.tasks()->record(session.tasks()->selected());
                return task ? double(task->version) : 0.0;
            }},
            {"task_count", {}, Integer, [&](auto) { return std::int64_t(session.tasks()->snapshot().size()); }},
        };
        std::uint32_t now = 1000;
        if (otherTools) {
            now = launch("play", desktop, *shared, now, inspection);
            now = launch("password_tools", desktop, *shared, now, inspection);
        }
        now = launch("lan_declined", desktop, *shared, now, inspection);
        if (alternateLan) {
            model.gateway.upgrades.emplace_back("HUD_LANView");
            now = launch("lan_declined", desktop, *shared, now, inspection);
            model.gateway.upgrades.pop_back();
        }
        model.gateway.upgrades.emplace_back(alternateLan ? "HUD_ConnectionAnalysis" : "HUD_LANView");
        now = launch("lan_admitted", desktop, *shared, now, inspection);
        if (otherTools) {
            now = launch("bypass_without_analyser", desktop, *shared, now, inspection);
            model.gateway.upgrades.emplace_back("HUD_ConnectionAnalysis");
            launch("bypass_with_analyser", desktop, *shared, now, inspection);
        }
    }
    for (const float version : {2.f, 5.f}) {
        auto shared = sharedData("task-launch");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        constexpr auto title = "Pack_Trace";
        model.gateway.files = Test::placedFiles(model.gateway.memory, {{{title, 2, 2, 0, 0, version, 10}, 17}});
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 10", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        click(desktop, "hud_software 0", 2003);

        const auto task = session.tasks()->first(title);
        const auto error = desktop.takeError();
        if (version == 5) {
            require(error && error->find("Unsupported Trace Tracker version") != std::string::npos &&
                        session.tasks()->snapshot().empty() && !desktop.buttons().get("svb_priority 0") &&
                        std::ranges::none_of(desktop.buttons().drawing(), [](const auto &row) {
                            return row.button->id().starts_with("tracetracker_");
                        }),
                    "Unsupported pack Tracker version published a task or control");
            cue(desktop, 0);
            continue;
        }

        const auto record = session.tasks()->record(task);
        require(record && record->version == version && session.traceTracker(task) && !error,
                "Pack title did not launch its selected Trace Tracker");
        const auto suffix = " " + std::to_string(task.instance);
        desktop.update(2600);
        const auto body = desktop.buttons().get("tracetracker_display" + suffix);
        require(body && body->bounds.x == 869 && body->bounds.y == 740,
                "Pack Trace Tracker did not settle at the replacement view destination");
        click(desktop, "tracetracker_audio" + suffix, 2601);
        desktop.update(2602);
        click(desktop, "svb_priority 0", 2603);
        require(session.tasks()->first(title) == task && !session.traceTracker(task)->audio &&
                    desktop.buttons().get(body->id()) == body && !desktop.takeError(),
                "CPU reopen replaced the pack Trace Tracker or reset its mute state");
        click(desktop, "tracetracker_close" + suffix, 2604);
        desktop.update(2605);
        require(!session.traceTracker(task) && !desktop.buttons().get(body->id()) &&
                    !desktop.buttons().get("svb_priority 0"),
                "Closing the pack Trace Tracker retained its task or controls");
    }
    for (const bool keepOpen : {false, true}) {
        auto shared = sharedData(keepOpen ? "task-keep-open" : "");
        GameSession session;
        prepare(*shared, session, true);
        auto &model = *session.state();
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        const auto launch = [&](const char *title, float version, std::size_t slot, int softwareType = 1) {
            require(model.gateway.files.insert({title, 2, 2, 0, 0, version, softwareType}, slot).has_value(),
                    "Cannot install the task-window fixture");
            const auto handle = session.runInstalledSoftware(title, version, *shared->content, shared->locale,
                                                              nullptr, {}, shared->resources->reader());
            require(handle.has_value(), ("Cannot start the task-window fixture for " + std::string(title)).c_str());
            return *handle;
        };
        const auto survivor = launch("Revelation_Tracker", 1, 7);
        model.gateway.upgrades.emplace_back("HUD_LANView");
        std::uint32_t now = 1502;
        const auto show = [&](std::string_view row) {
            desktop.update(now++);
            desktop.buttons().activate(row);
            desktop.update(now++);
            now += 500;
            desktop.update(now++);
        };
        show("svb_priority 0");
        const auto survivorControl = "revelation_tracker_title " + std::to_string(survivor.instance);
        const Test::InspectionScenario windows(*renderer, *window, root, "task_window_routing.lua");
        struct Tool {
            const char *title;
            const char *close;
            float version;
            std::string_view focus{};
            std::string_view start{};
            int softwareType = 1;
        };
        for (const auto &tool : std::array{
                 Tool{"IP_Lookup", "iplookup_close", 1},
                 Tool{"Uplink_Agent_List", "agent_directory_close", 1},
                 Tool{"Voice_Analyser", "analyser_close", 2},
                 Tool{"Trace_Tracker", "tracetracker_close", 2},
                 Tool{"File_Copier", "filecopier_close", 1, "filecopier_border"},
                 Tool{"File_Deleter", "filedeleter_close", 1, "filedeleter_border"},
                 Tool{"Decrypter", "decrypter_close", 1, "decrypter_border"},
                 Tool{"Log_Deleter", "logdeleter_close", 1, "logdeleter_border"},
                 Tool{"Log_UnDeleter", "logundeleter_close", 1, "logundeleter_border"},
                 Tool{"Log_Modifier", "logmodifier_close", 1, "logmodifier_border"},
                 Tool{"Decypher", "decypher_close", 1, "decypher_border"},
                 Tool{"LAN_Probe", "lanprobe_close", 3, "lanprobe_border"},
                 Tool{"Proxy_Disable", "proxydisable_close", 1, {}, "proxydisable_title"},
                 Tool{"Password_Breaker", "passwordbreaker_close", 1, "passwordbreaker"},
                 Tool{"Dictionary_Hacker", "dictionaryhacker_close", 1, "dictionaryhacker"},
                 Tool{"Motion_Sensor", "motionsensor_main", 1, {}, {}, 2},
             }) {
            const auto task = launch(tool.title, tool.version, 10, tool.softwareType);
            if (!tool.focus.empty()) session.tasks()->select(survivor);
            show("svb_priority 1");
            const auto close = std::string(tool.close) + " " + std::to_string(task.instance);
            const auto error = desktop.takeError();
            require(!error && desktop.buttons().get(close),
                    ("Cannot open " + std::string(tool.title) + ": " + error.value_or("missing controls")).c_str());
            if (!tool.focus.empty()) {
                now = windows("focus", desktop, *shared, now, {
                    {"focus_id", {}, ScriptKind::String, [&](auto) {
                        return std::string(tool.focus) + " " + std::to_string(task.instance);
                    }},
                    {"focus_expected", {}, ScriptKind::Boolean, [&](auto) {
                        return session.tasks()->selected() == (keepOpen ? survivor : task);
                    }},
                });
                session.tasks()->select(survivor);
            }
            if (!tool.start.empty()) {
                desktop.buttons().activate(std::string(tool.start) + " " + std::to_string(task.instance));
                desktop.update(++now);
                const auto *pending = session.securityDisable(task);
                const auto startupError = desktop.takeError();
                require(pending && pending->phase == SecurityDisablePhase::Analyze && !startupError,
                        ("The progress tool did not start before Close: " + startupError.value_or("missing work")).c_str());
            }
            const auto beforeDismissal = session.gatewayDevice(task) ? std::optional(model.gateway) : std::nullopt;
            now = windows("close", desktop, *shared, now, {
                {"close_id", {}, ScriptKind::String, [&](auto) { return close; }},
                {"survivor_id", {}, ScriptKind::String, [&](auto) { return survivorControl; }},
                {"task_present", {}, ScriptKind::Boolean, [&](auto) { return session.tasks()->contains(task); }},
                {"survivor_present", {}, ScriptKind::Boolean, [&](auto) { return session.tasks()->contains(survivor); }},
                {"keep_open", {}, ScriptKind::Boolean, [&](auto) { return keepOpen; }},
            });
            if (beforeDismissal)
                require(model.gateway == *beforeDismissal, "Sensor dismissal changed the gateway");
            if (keepOpen) {
                if (!tool.start.empty()) {
                    const auto *pending = session.securityDisable(task);
                    require(pending && pending->phase == SecurityDisablePhase::Analyze,
                            "Ignored Close discarded the progress tool's pending work");
                }
                session.tasks()->remove(task, TaskRetirement::Closed);
            }
            model.gateway.files.erase(model.gateway.files.atMemory(10)->id);
        }
    }
    {
        auto shared = sharedData();
        shared->developmentPacks = {base, root / "software-progress-reload"};
        GameSession session;
        prepare(*shared, session, true);
        auto &model = *session.state();
        model.gateway.files = Test::placedFiles(model.gateway.memory, {{{"Proxy_Disable", 2, 2, 0, 0, 1.f, 3}, 17}});
        model.validate(*shared->content);

        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 3", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        click(desktop, "hud_software 0", 2003);
        const auto task = session.tasks()->first("Proxy_Disable");
        require(task && !desktop.takeError(), "Progress reload fixture did not launch");
        const auto suffix = " " + std::to_string(task.instance);
        click(desktop, "proxydisable_title" + suffix, 2004);
        std::uint32_t now = 2004;
        const auto bar = desktop.buttons().get("proxydisable_progress" + suffix);
        require(bool(bar), "Progress reload fixture did not open the progress panel");
        for (int step = 0; step < 100 && bar->bounds.w <= 0; ++step) {
            now += 20;
            desktop.update(now);
        }
        require(bar->bounds.w > 0, "Progress reload fixture did not start visible work");
        model.speed = 0;

        const Test::InspectionScenario reload(*renderer, *window, root, "progress_tool_reload.lua",
                                              {.hostCalls = 320});
        using enum ScriptKind;
        reload("play", desktop, *shared, now, {
            {"instance", {}, String, [&](auto) { return std::to_string(task.instance); }},
            {"selected", {}, Boolean, [&](auto) { return session.tasks()->selected() == task; }},
            {"deselect", {}, Nil, [&](auto) -> ScriptValue {
                session.tasks()->deselect();
                return {};
            }},
            {"progress", {}, String, [&](auto) {
                const auto *work = session.securityDisable(task);
                if (!work) return std::string{};
                return std::to_string(int(work->phase)) + "/" + std::to_string(work->required) + "/" +
                    std::to_string(work->completed);
            }},
            {"resume", {}, Nil, [&](auto) -> ScriptValue {
                model.speed = 1;
                return {};
            }},
        });
    }
    {
        auto shared = sharedData("tutorial-wrapping");
        shared->localized = true;
        shared->developmentPacks = {base, root / "software-tutorial-wrapping", root / "software-tutorial-reload"};
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.files = Test::placedFiles(model.gateway.memory, {{{"Tutorial", 2, 2, 0, 0, 1.f, 10}, 17}});
        model.validate(*shared->content);

        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 10", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        click(desktop, "hud_software 0", 2003);
        const auto task = session.tasks()->first("Tutorial");
        require(task && !desktop.takeError(), "Tutorial reload fixture did not launch");
        const auto files = snapshot(root / "active");
        const Test::InspectionScenario reload(*renderer, *window, root, "tutorial_reload.lua");
        using enum ScriptKind;
        reload("play", desktop, *shared, 2003, {
            {"instance", {}, String, [&](auto) { return std::to_string(task.instance); }},
            {"lesson", {}, String, [&](auto) {
                const auto *tutorial = session.tutorial(task);
                return tutorial && tutorial->lesson ? tutorial->lesson->id : std::string{};
            }},
            {"revision", {}, Integer, [&](auto) {
                const auto *tutorial = session.tutorial(task);
                return tutorial ? std::int64_t(tutorial->revision) : -1;
            }},
        });
        require(session.tasks()->snapshot().empty(), "Reloaded Tutorial survived Close");
        require(snapshot(root / "active") == files, "Tutorial reload wrote profile data");
    }
    for (const std::string_view variant : {"", "tracker-view", "tracker-error", "tracker-route",
                                           "tracker-invalid-route", "tracker-reload", "task-launch"}) {
        const std::string program = variant == "task-launch" ? "Pack_Campaign_Tracker" : "Revelation_Tracker";
        const bool reloading = variant == "tracker-reload";
        auto shared = sharedData(reloading ? "" : variant);
        if (reloading) shared->developmentPacks = {base, root / "software-tracker-reload"};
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
            {{{program, 2, 3, 0, 0, 1.0f, 10}, 17}});

        session.save(*shared->sessions, *shared->content);
        auto opening = prepareSession(*shared->sessions, *shared->content, initial.profile, {}, {}, nullptr,
                                      shared->resources->reader());
        session.publish(opening, *shared->content);
        auto &model = *session.state();
        std::optional<TaskHandle> previous;
        if (variant == "tracker-invalid-route") {
            require(model.gateway.files.insert({"Defrag", 2, 1, 0, 0, 1.f, 1}, 7).has_value(),
                    "Cannot install the prior task");
            previous = session.runInstalledSoftware("Defrag", 1.f, *shared->content, shared->locale);
            require(previous.has_value(), "Cannot start the prior task");
        }
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        settle(desktop);
        click(desktop, "hud_swmenu 10", 1502, SDL_EVENT_MOUSE_MOTION);
        cue(desktop);
        desktop.update(2002);
        require(caption(desktop, "hud_software 0") == program + " v1.0",
                "The saved Revelation Tracker was not available through Software");
        click(desktop, "hud_software 0", 2003);
        const auto task = session.tasks()->first(program);
        if (variant == "tracker-error" || variant == "tracker-invalid-route") {
            require(!task && desktop.takeError() &&
                        std::ranges::none_of(desktop.buttons().drawing(), [](const auto &row) {
                            return row.button->id().find("revelation_tracker_") != std::string::npos;
                        }),
                    "Rejected Tracker launch left task or scroll controls installed");
            if (previous) {
                require(session.tasks()->selected() == *previous && session.tasks()->contains(*previous) &&
                            desktop.buttons().get("svb_priority 0") && !desktop.buttons().get("svb_priority 1"),
                        "Rejected route disturbed the prior task or its CPU row");
            } else {
                require(!desktop.buttons().get("svb_priority 0"), "Rejected view left a CPU row");
            }
            continue;
        }
        const bool routed = variant == "tracker-route";
        bool custom = variant == "tracker-view" || routed;
        const auto ready = custom ? 7000u : 6000u;
        std::uint32_t clock = 2003;
        Test::Scenario::DesktopInput input{renderer.get(), window.get(), &desktop, clock, {}};
        const auto bytes = Detail::readFile(root / "revelation_tracker.lua", maxScriptSourceBytes);
        ScriptProgram scenario(std::string(bytes.begin(), bytes.end()), "revelation_tracker.lua",
                               input.bindings(shared->assets->theme, root, ""));
        const auto verifyView = [&](std::string_view phase) {
            const std::array<ScriptValue, 3> args{std::to_string(task.instance), std::string(phase), custom};
            std::get<std::monostate>(scenario.invoke("verify", args));
        };
        require(task && session.revelationTracker(task) && session.tasks()->record(task)->version == 1.0f &&
                    desktop.buttons().get("svb_priority 0") && !desktop.takeError(),
                "The saved executable did not publish its Tracker task");
        const auto suffix = " " + std::to_string(task.instance);
        const auto body = "revelation_tracker_list" + suffix + " box";
        if (routed) {
            require(!desktop.buttons().get(body), "A deferred route opened a Tracker during launch");
            desktop.update(2600);
            click(desktop, "svb_priority 0", 2601);
            const auto opened = desktop.buttons().get(body);
            require(opened && session.tasks()->first(program) == task && !desktop.takeError(),
                    "CPU reopen did not install the selected window for the same task");
            click(desktop, "svb_priority 0", 2602);
            require(desktop.buttons().get(body) == opened && !desktop.takeError(),
                    "CPU reopen replaced the existing Tracker controls");
        }
        if (variant == "task-launch") {
            const auto opened = desktop.buttons().get(body);
            click(desktop, "svb_priority 0", 2100);
            require(opened && desktop.buttons().get(body) == opened &&
                        session.tasks()->first(program) == task && !desktop.takeError(),
                    "CPU reopen replaced the pack Tracker or its task");
        }
        const auto runReload = [&](std::string_view phase) {
            const std::array<ScriptValue, 2> args{std::to_string(task.instance), std::string(phase)};
            std::get<std::monostate>(scenario.invoke("reload_view", args));
        };
        verifyView("listening");
        TaskHandle observer;
        std::shared_ptr<Button> observerDisplay;
        if (reloading) {
            require(model.gateway.files.insert({"Trace_Tracker", 2, 1, 0, 0, 2.f, 1}, 7).has_value(),
                    "Cannot install the second task");
            const auto launched = session.runInstalledSoftware("Trace_Tracker", 2.f, *shared->content, shared->locale);
            require(launched.has_value(), "Cannot launch the second task");
            observer = *launched;
            desktop.update(2500);
            desktop.update(3000);
            click(desktop, "svb_priority 1", 3001);
            desktop.update(3501);
            observerDisplay = desktop.buttons().get("tracetracker_display " + std::to_string(observer.instance));
            const auto observerError = desktop.takeError();
            require(observerDisplay && !observerError,
                    ("CPU reopen did not present the second task: " + observerError.value_or("missing controls")).c_str());
            clock = 3502;
            runReload("listening");
            custom = true;
            session.tasks()->select(observer);
            click(desktop, "revelation_tracker_title" + suffix, ++clock);
            click(desktop, "revelation_tracker_close" + suffix, ++clock);
            require(session.tasks()->selected() == observer && session.tasks()->contains(task) && !desktop.takeError(),
                    "Reloaded shell did not ignore Tracker focus and close");
            require(desktop.buttons().get(observerDisplay->id()) == observerDisplay,
                    "Reload replaced the second task's controls");
        }
        model.speed = 0;
        const auto before = encodeSessionRecord(model, *shared->content);
        desktop.update(ready - 1);
        verifyView("listening");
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
        desktop.update(ready);
        verifyView("populated");
        require(encodeSessionRecord(model, *shared->content) == before, "Tracker altered the saved world");
        auto populated = captureTracker();
        require(std::memcmp(listening->pixels, populated->pixels, listening->pitch * listening->h) != 0,
                "The tracker changed its caption without drawing the results");

        auto &sites = model.companyWorld->computers;
        sites[1].revelationVersion = 0.0f;
        model.plotInfections->erase(model.plotInfections->begin());
        desktop.update(ready + 1);
        verifyView("after-cleanup");
        sites[0].revelationVersion = 0.0f;
        sites[0].revelationDate.reset();
        desktop.update(ready + 2);
        verifyView("retained-clean");
        model.plotInfections->clear();
        desktop.update(ready + 3);
        verifyView("empty");
        model.plotInfections.reset();
        desktop.update(ready + 4);
        verifyView("unknown");
        if (!custom || reloading) {
            sites[0].revelationVersion = 1.5f;
            model.plotInfections.emplace(128, Test::companyPublic);
            desktop.update(ready + 5);
            verifyView("long");
        }
        clock = ready + 6;
        if (reloading) {
            auto top = captureTracker();
            click(desktop, "scrolldown revelation_tracker_list" + suffix, ++clock);
            auto scrolled = captureTracker();
            const auto bytes = scrolled->pitch * scrolled->h;
            require(std::memcmp(top->pixels, scrolled->pixels, bytes) != 0, "Tracker document did not scroll");
            runReload("report");
            auto restoredScroll = captureTracker();
            require(std::memcmp(scrolled->pixels, restoredScroll->pixels, bytes) == 0,
                    "Reload changed the Tracker's visible scroll position");
            runReload("rejected");
            auto retained = captureTracker();
            require(std::memcmp(scrolled->pixels, retained->pixels, bytes) == 0,
                    "Rejected report reload changed the active Tracker document");
        }
        session.tasks()->deselect();
        click(desktop, "revelation_tracker_title" + suffix, ++clock);
        desktop.update(++clock);
        require(session.tasks()->selected() == task, "Tracker title did not select its task");
        click(desktop, "revelation_tracker_close" + suffix, ++clock);
        desktop.update(++clock);
        verifyView("closed");
        require(!session.revelationTracker(task) && !desktop.buttons().get("svb_priority 1"),
                "Closing Tracker retained the task or its CPU row");
        if (observer) {
            require(session.traceTracker(observer) && desktop.buttons().get(observerDisplay->id()) == observerDisplay &&
                        desktop.buttons().get("svb_priority 0"),
                    "Closing Revelation Tracker disturbed the other running task");
            click(desktop, "tracetracker_audio " + std::to_string(observer.instance), ++clock);
            desktop.update(++clock);
            require(!session.traceTracker(observer)->audio && !desktop.takeError(),
                    "The remaining Trace Tracker no longer responds after closing Revelation Tracker");
        } else {
            require(!desktop.buttons().get("svb_priority 0"), "Closing Tracker retained a CPU row");
        }
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto token = std::make_shared<std::atomic_bool>(false);
        const auto foreign = buttons.add("foreign", {0, 0, 1, 1});
        {
            SoftwareLauncher launcher(*renderer, ViewSource(*shared, *shared->content), buttons, messages, session, 0,
                                      "hacker-elite:software-launcher");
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
            SoftwareLauncher launcher(*renderer, ViewSource(*shared, *shared->content), buttons, messages, session, 0,
                                      "hacker-elite:software-launcher", token);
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
