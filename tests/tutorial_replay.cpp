// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <cstdlib>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *reason) {
    if (!value)
        throw std::runtime_error(reason);
}
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected replay option rejection");
}
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files files(const fs::path &root) {
    Files result;
    for (const auto &e : fs::directory_iterator(root))
        if (e.is_regular_file())
            result[e.path().filename()] = {Detail::readFile(e.path(), maxSessionRecordBytes), e.last_write_time()};
    return result;
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         const fs::path &examples, std::string_view variant, const fs::path &retail) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Tutorial replay", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    unsigned number = 0;
    const auto sharedData = [&](bool replay, std::string locale = "en", bool custom = false) {
        const auto home = root / ("replay-profiles-" + std::to_string(++number));
        fs::create_directory(home);
        const auto &resources = retail.empty() ? root : retail;
        std::vector<std::string> args{"test", "--login", std::string(variant), utf8(resources), utf8(data),
                                      utf8(base), "--profiles", utf8(home), "--startup", "login",
                                      "--fallback", utf8(font), "--locale", std::move(locale)};
        if (replay)
            args.push_back("--run-tutorial");
        if (custom)
            for (const auto &name : {"org.example.tutorial", "org.example.cpu-policy"})
                args.insert(args.end(), {"--pack", utf8(examples / name)});
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        return std::pair{loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true), home};
    };
    const auto put = [&](const CatalogLoginData &shared, bool booted = true) {
        OnboardingProfile profile{{"Replay", "replay-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Replay checkpoint failed");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const auto mask = retail.empty()
            ? Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}
            : loadSessionMask(*shared.resources, true);
        auto state = createSession(*shared.content, profile, mask, SessionRandom(12345));
        state.bootComplete = booted;
        state.speed = 1;
        // Restored-tour snapshots start after the initial world sweep.
        if (booted) state.worldNextUpdate = WorldSecurity(*shared.content).idle(state.date, 0);
        if (retail.empty()) state.gateway.cpus = {20};
        shared.sessions->save(state, *shared.content);
        return profile;
    };
    const auto pointer = [&](Desktop &desktop, std::string_view id, std::uint32_t now,
                             Uint32 type = SDL_EVENT_MOUSE_BUTTON_UP) {
        const auto control = desktop.buttons().get(id);
        require(bool(control), "Tutorial control is missing");
        SDL_Event event{};
        event.type = type;
        event.button.windowID = SDL_GetWindowID(window.get());
        event.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), control->bounds.x + 1.f, control->bounds.y + 1.f,
                                            &event.button.x, &event.button.y));
        if (type == SDL_EVENT_MOUSE_MOTION) {
            const auto x = event.button.x, y = event.button.y;
            event.motion.windowID = SDL_GetWindowID(window.get());
            event.motion.x = x;
            event.motion.y = y;
        }
        desktop.event(event, now);
    };
    const auto observe = [&](Desktop &desktop, std::string_view control, std::uint32_t now) {
        desktop.buttons().activate(control);
        SDL_Event event{};
        event.type = SDL_EVENT_USER;
        desktop.event(event, now);
    };
    const auto samePixel = [](Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; };
    const auto samplePixel = [&](Desktop &desktop, SDL_Point point) {
        desktop.draw();
        const SDL_Rect pixel{point.x, point.y, 1, 1};
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(), &pixel),
                                                                          SDL_DestroySurface);
        check(bool(image));
        Uint8 r, g, b, a;
        check(SDL_ReadSurfacePixel(image.get(), 0, 0, &r, &g, &b, &a));
        check(SDL_RenderPresent(renderer.get()));
        return Rgb{r, g, b};
    };
    const auto sampleHalo = [&](Desktop &desktop, const SDL_Rect &button) {
        return samplePixel(desktop, {button.x + button.w / 2, button.y - 1});
    };
    const auto visibleTaskRow = [&](Desktop &desktop, std::string_view checkpoint) {
        desktop.draw();
        const SDL_Rect bounds{335, 23, 100, 10};
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> frame(SDL_RenderReadPixels(renderer.get(), nullptr),
                                                                          SDL_DestroySurface);
        check(bool(frame));
        require(frame->w >= bounds.x + bounds.w && frame->h >= bounds.y + bounds.h,
                "Task-row readback is smaller than the logical desktop");
        unsigned text = 0, allocation = 0;
        for (int y = 0; y < bounds.h; ++y)
            for (int x = 0; x < bounds.w; ++x) {
                Uint8 r, g, b, a;
                check(SDL_ReadSurfacePixel(frame.get(), bounds.x + x, bounds.y + y, &r, &g, &b, &a));
                if (r > 230 && g > 230 && b > 230) ++text;
                if (x < 5 && b > 80 && b > r + 40) ++allocation;
            }
        if (const auto directory = std::getenv("HE_TUTORIAL_CAPTURE")) {
            const auto path = std::string(directory) + "/" + std::string(checkpoint) + ".bmp";
            check(SDL_SaveBMP(frame.get(), path.c_str()));
        }
        if (text < 8 || allocation < 8) {
            const auto bar = desktop.buttons().get("svb_priority 0");
            throw std::runtime_error("Tutorial task row absent at " + std::string(checkpoint) +
                                     ": text=" + std::to_string(text) + ", allocation=" + std::to_string(allocation) +
                                     ", bar width=" + (bar ? std::to_string(bar->bounds.w) : "missing"));
        }
        check(SDL_RenderPresent(renderer.get()));
    };
    const auto dragWindow = [&](Desktop &desktop, GameSession &session, std::uint32_t now) {
        const auto title = desktop.buttons().get("tutorial_title 1")->bounds;
        std::map<std::string, SDL_Rect> before;
        for (const auto *id :
             {"tutorial_title 1", "tutorial_skip 1", "tutorial_close 1", "tutorial_text 1", "tutorial_next 1",
              "tutorial_part1button 1 1", "tutorial_part1 1 1", "tutorial_part2button 2 1", "tutorial_part2 2 1",
              "tutorial_part3button 3 1", "tutorial_part3 3 1"})
            if (const auto button = desktop.buttons().get(id))
                before.emplace(id, button->bounds);
        const auto shifted = [&](int dx, int dy) {
            for (const auto &[id, original] : before) {
                const auto button = desktop.buttons().get(id);
                require(bool(button), "Dropping the window activated or removed a control");
                const auto current = button->bounds;
                require(current.x == original.x + dx && current.y == original.y + dy && current.w == original.w &&
                            current.h == original.h,
                        "Task window controls did not move together");
            }
        };
        const auto mouse = [&](SDL_EventType type, int x, int y, SDL_WindowID windowId, bool held = true) {
            SDL_Event event{};
            event.type = type;
            if (type == SDL_EVENT_MOUSE_MOTION) {
                event.motion.windowID = windowId;
                event.motion.state = held ? SDL_BUTTON_LMASK : 0;
                check(SDL_RenderCoordinatesToWindow(renderer.get(), float(x), float(y), &event.motion.x,
                                                    &event.motion.y));
            } else {
                event.button.windowID = windowId;
                event.button.button = SDL_BUTTON_LEFT;
                check(SDL_RenderCoordinatesToWindow(renderer.get(), float(x), float(y), &event.button.x,
                                                    &event.button.y));
            }
            desktop.event(event, ++now);
        };
        const auto windowId = SDL_GetWindowID(window.get());
        const int x = title.x + 40, y = title.y + 5;
        mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, x, y, windowId);
        shifted(0, 0);
        mouse(SDL_EVENT_MOUSE_MOTION, x + 80, y + 40, windowId);
        shifted(80, 40);
        require(session.tasks()->selected() == session.tasks()->first("Tutorial"), "Held drag did not select its task");
        mouse(SDL_EVENT_MOUSE_BUTTON_UP, x + 80, y + 40, windowId + 1);
        require(bool(session.tasks()->selected()), "Foreign-window release dropped the task");
        // Release outside the old title without an intervening motion event.
        mouse(SDL_EVENT_MOUSE_BUTTON_UP, x + 100, y + 60, windowId);
        shifted(100, 60);
        require(!session.tasks()->selected(), "Held drag release left the task selected");
        mouse(SDL_EVENT_MOUSE_MOTION, 20, 20, windowId, false);
        shifted(100, 60);
        desktop.draw();
        check(SDL_RenderPresent(renderer.get()));

        mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, x + 100, y + 60, windowId);
        mouse(SDL_EVENT_MOUSE_MOTION, x + 110, y + 65, windowId);
        shifted(110, 65);
        SDL_Event focus{};
        focus.type = SDL_EVENT_WINDOW_FOCUS_LOST;
        focus.window.windowID = windowId;
        desktop.event(focus, ++now);
        require(!session.tasks()->selected(), "Focus loss retained held drag");
        mouse(SDL_EVENT_MOUSE_MOTION, x + 120, y + 70, windowId);
        shifted(110, 65);
        mouse(SDL_EVENT_MOUSE_BUTTON_UP, 20, 20, windowId);

        mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, x + 110, y + 65, windowId);
        mouse(SDL_EVENT_MOUSE_MOTION, x + 120, y + 70, windowId);
        shifted(120, 70);
        session.state()->speed = 0;
        mouse(SDL_EVENT_MOUSE_MOTION, x + 130, y + 75, windowId);
        shifted(120, 70);
        require(!session.tasks()->selected(), "Pause retained held drag");
        session.state()->speed = 1;
        mouse(SDL_EVENT_MOUSE_BUTTON_UP, 20, 20, windowId);

        // A complete click without motion retains native pickup/right-drop.
        const auto current = desktop.buttons().get("tutorial_title 1")->bounds;
        mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, current.x + 40, current.y + 5, windowId);
        mouse(SDL_EVENT_MOUSE_BUTTON_UP, current.x + 40, current.y + 5, windowId);
        mouse(SDL_EVENT_MOUSE_MOTION, 100, 100, windowId, false);
        require(desktop.buttons().get("tutorial_title 1")->bounds.x == 104 &&
                    desktop.buttons().get("tutorial_title 1")->bounds.y == 101 && session.tasks()->selected(),
                "Held-drag support changed native click pickup");
        SDL_Event right{};
        right.type = SDL_EVENT_MOUSE_BUTTON_UP;
        right.button.windowID = windowId;
        right.button.button = SDL_BUTTON_RIGHT;
        desktop.event(right, ++now);
        require(!session.tasks()->selected(), "Native right-drop failed after held drag");
    };
    const auto login = [&](Frontend &front, bool booted = true) {
        require(front.login() && front.login()->input.replace("userid_name", "Replay") &&
                    front.login()->input.replace("userid_code", "unused"),
                "Replay login fields failed");
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = SDL_GetWindowID(window.get());
        event.key.key = SDLK_RETURN;
        front.event(event, 100);
        require(!front.login() && (booted ? bool(front.desktop()) : bool(front.boot())),
                "Replay login did not restore its destination");
    };
    {
        auto [shared, home] = sharedData(true);
        const auto profile = put(*shared);
        const auto saved = files(home);
        for (unsigned restart = 0; restart < 2; ++restart) {
            Frontend front(*window, *renderer, *shared, 0);
            const auto started = SDL_GetTicks();
            login(front);
            auto &desktop = *front.desktop();
            require(desktop.buttons().get("tutorial_title 1") && desktop.buttons().get("tutorial_next 1"),
                    "Replay flag did not create a visible fresh daemon");
            // Frontend rebases entry by preparation time; settle the 500ms bar resize
            // relative to that entry, including on a loaded test machine.
            const auto settled = 600 + static_cast<std::uint32_t>(SDL_GetTicks() - started);
            front.update(settled);
            visibleTaskRow(desktop, "frontend-replay");
            pointer(desktop, "tutorial_close 1", settled + 1);
            front.update(settled + 2);
            require(!desktop.buttons().get("tutorial_title 1"), "One-shot flag relaunched after Close");
            require(files(home) == saved, "Replay flag rewrote stored session/profile files");
        }
        require(shared->sessions->load(profile, *shared->content)->state.bootComplete,
                "Replay discarded the saved agent");
    }
    if (retail.empty()) {
        {
            auto [shared, home] = sharedData(false);
            put(*shared);
            Frontend front(*window, *renderer, *shared, 0);
            login(front);
            require(!front.desktop()->buttons().get("tutorial_title 1"), "Ordinary launch started the tutorial");
        }
        {
            auto [shared, home] = sharedData(true);
            put(*shared, false);
            Frontend front(*window, *renderer, *shared, 0);
            login(front, false);
            require(!front.desktop(), "Replay bypassed unfinished boot");
            for (std::uint32_t now = 201; now < 30000 && !front.desktop(); now += 101)
                front.update(now);
            require(front.desktop() && !front.boot() && front.desktop()->buttons().get("tutorial_title 1"),
                    "Pending replay did not start after boot publication");
            pointer(*front.desktop(), "tutorial_close 1", 30001);
            front.update(30002);
            require(!front.desktop()->buttons().get("tutorial_title 1"), "Boot replay repeated after Close");
        }
        for (const std::string_view scenario : {"no-mail", "other-sender", "other-subject", "deleted-mail",
                                                "no-mission", "other-mission", "removed-mission"}) {
            auto [shared, home] = sharedData(false);
            const auto profile = put(*shared);
            GameSession session;
            auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
            session.publish(opening, *shared->content);
            auto &state = *session.state();
            if (scenario == "no-mail") state.messages.clear();
            if (scenario == "other-sender")
                state.messages.front().from.key = "org.hackerelite.base:session.mail.welcome.subject";
            if (scenario == "other-subject")
                state.messages.front().subject.key = "org.hackerelite.base:session.mission.test.description";
            if (scenario == "no-mission") state.missions.clear();
            if (scenario == "other-mission")
                state.missions.front().employer.key = "org.hackerelite.base:session.owner.government";
            state.validate(*shared->content);
            auto expected = state;
            const auto saved = files(home);
            Desktop desktop(*renderer, *shared, session, state, 0, Desktop::Entry::Restored);
            desktop.start(0);
            desktop.runTutorial(0);
            const auto task = session.tasks()->first("Tutorial");
            require(bool(task), "Branch tour did not start");
            std::uint32_t now = 0;
            const auto advance = [&](std::string_view control) {
                pointer(desktop, control, now + 1);
                now += 101;
                desktop.update(now);
                require(!desktop.takeError() && !desktop.messages().visible(), "Branch tour encountered a UI failure");
            };
            const auto at = [&](std::string_view suffix) {
                const auto snapshot = session.tutorial(task);
                return snapshot && snapshot->lesson && snapshot->lesson->id.ends_with(suffix);
            };
            for (const std::string_view control : {
                     "tutorial_next 1", "tutorial_next 1", "hud_hardware",
                     "tutorial_next 1", "tutorial_next 1", "tutorial_next 1", "hud_memory",
                     "tutorial_next 1", "hud_status", "tutorial_next 1", "tutorial_next 1", "hud_finance",
                     "tutorial_next 1", "tutorial_next 1", "tutorial_next 1", "tutorial_next 1",
                     "tutorial_next 1", "tutorial_next 1", "worldmap_smallmap", "tutorial_next 1", "worldmap_close"})
                advance(control);
            require(at("desktop.mail.open"), "Branch tour did not reach mail through real Desktop controls");
            if (scenario == "no-mail" || scenario == "other-sender") {
                require(session.tutorial(task)->lesson->canContinue &&
                            session.tutorial(task)->lesson->narrativeId.ends_with("desktop.mail.none.prompt"),
                        "Missing or other first mail did not select the generic branch");
                advance("tutorial_next 1");
                if (scenario == "other-sender") {
                    require(at("desktop.mail.welcome"), "Other first mail changed the native welcome entry branch");
                    advance("tutorial_next 1");
                }
            } else {
                require(!session.tutorial(task)->lesson->canContinue &&
                            session.tutorial(task)->lesson->hints == std::vector{TutorialHint::FirstMail},
                        "The welcome sender lost its Mail objective or notification hint");
                advance("hud_message 0");
                require(at("desktop.mail.welcome"), "Mail pane did not satisfy the branch tour");
                if (scenario == "deleted-mail") {
                    advance("email_delete");
                    expected.messages.clear();
                    require(state.messages.empty() && !desktop.buttons().get("email_title"),
                            "Delete did not remove the actual welcome mail");
                }
                advance("tutorial_next 1");
            }
            require(at("desktop.missions.queue"), "Mail branch did not reach mission narration");
            if (scenario == "removed-mission") {
                state.missions.clear();
                expected.missions.clear();
            }
            advance("tutorial_next 1");
            if (scenario != "no-mission" && scenario != "other-mission" && scenario != "removed-mission") {
                require(at("desktop.mission.open"), "A remaining Uplink mission was skipped");
                advance("hud_mission 0");
                advance("tutorial_next 1");
                advance("mission_close");
            }
            require(at("desktop.complete"), "Mission branch did not reach the native chapter ending");
            advance("tutorial_next 1");
            require(!session.tutorial(task)->lesson && desktop.buttons().get("tutorial_part1button 1 1") &&
                        encodeSessionRecord(state, *shared->content) == encodeSessionRecord(expected, *shared->content) &&
                        files(home) == saved,
                    "Branch tour failed to finish or changed unrelated state/storage");
        }
    }
    for (unsigned route = 0; route < 3; ++route) {
        const bool gateway = route == 1, custom = route == 2;
        auto [shared, home] = sharedData(false, "en", custom);
        const auto profile = put(*shared);
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        const auto saved = files(home);
        const auto world = encodeSessionRecord(*session.state(), *shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0,
                        gateway ? Desktop::Entry::Booted : Desktop::Entry::Restored);
        desktop.start(0);
        require(!desktop.buttons().get("svb_priority_mask 0"), "An empty session published a CPU row");
        if (custom) {
            observe(desktop, "hud_software", 0);
            pointer(desktop, "hud_swmenu 10", 0, SDL_EVENT_MOUSE_MOTION);
            pointer(desktop, "hud_software 0", 0);
        } else if (gateway) {
            pointer(desktop, "okbutton 7 0 127.0.0.1", 0);
            pointer(desktop, "runtutorial 43 0 127.0.0.1", 0);
            require(bool(desktop.buttons().get("linksscreen_link 0")), "Gateway launch did not publish Links");
        } else {
            desktop.runTutorial(0);
        }
        const auto handle = session.tasks()->first("Tutorial");
        require(bool(handle) && !desktop.takeError(), "Tutorial view preparation failed");
        desktop.update(3000);
        const auto taskBar = desktop.buttons().get("svb_priority 0");
        const SDL_Rect firstTaskBounds{335, 23, 100, 10};
        require(taskBar && taskBar->caption == "Tutorial" && SDL_RectsEqual(&taskBar->bounds, &firstTaskBounds),
                "Running Tutorial did not occupy the native CPU row");
        visibleTaskRow(desktop, gateway ? "gateway" : custom ? "custom" : "replay");
        require(desktop.buttons().get("tutorial_text 1")->caption.find(custom ? "Finance" : "Welcome") !=
                    std::string::npos,
                "Selected tutorial narrative was not revealed");
        check(SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 255));
        check(SDL_RenderClear(renderer.get()));
        desktop.draw();
        check(SDL_RenderPresent(renderer.get()));
        const auto background = shared->assets->theme.color("Background").rgb();
        std::uint32_t afterTour = 16000;
        if (custom) {
            const auto finance = desktop.buttons().get("hud_finance")->bounds;
            const auto idle = sampleHalo(desktop, finance);
            session.state()->speed = 0;
            desktop.update(4000);
            const auto peak = sampleHalo(desktop, finance);
            require(peak.r > idle.r + 30 && peak.g > idle.g + 30 && peak.b < peak.r,
                    "Custom Finance hint did not pulse during pause");
            session.state()->speed = 1;
            desktop.runTutorial(4000);
            require(samePixel(sampleHalo(desktop, finance), peak), "Two owners drew the same hint twice");
            pointer(desktop, "tutorial_close 2", 4000);
            require(samePixel(sampleHalo(desktop, finance), peak),
                    "Closing a sibling retired the remaining owner's hint");
            observe(desktop, "hud_hardware", 4001);
            desktop.update(4100);
            require(session.tutorial(handle)->lesson &&
                        session.tutorial(handle)->lesson->id == "org.example.tutorial:inspect-finance",
                    "Custom objective fell back to native Hardware");
            observe(desktop, "hud_finance", 4101);
            desktop.update(4200);
            require(samePixel(sampleHalo(desktop, finance), background), "Custom completion retained the Finance hint");
            require(!session.tutorial(handle)->lesson && desktop.buttons().get("tutorial_part1button 1 1"),
                    "Selected CPU/tutorial did not reach the real menu");
        } else {
            pointer(desktop, "tutorial_next 1", 3001);
            require(session.tutorial(handle)->lesson->id.ends_with("desktop.welcome"),
                    "Next advanced before a CPU Tick");
            desktop.update(3100);
            require(session.tutorial(handle)->lesson->id.ends_with("desktop.move"),
                    "Shared dispatch did not advance one lesson");
            pointer(desktop, "tutorial_next 1", 3101);
            desktop.update(3200);
            require(session.tutorial(handle)->lesson->id.ends_with("desktop.hardware.open"),
                    "Second native lesson transition changed");
            unsigned presses = 0;
            desktop.buttons().setPressFeedback([&] { ++presses; });
            const auto next = desktop.buttons().get("tutorial_next 1");
            desktop.buttons().pointer(PointerAction::Down, next->bounds.x + 1, next->bounds.y + 1);
            pointer(desktop, "tutorial_next 1", 3201);
            desktop.update(3300);
            require(!presses && session.tutorial(handle)->lesson->id.ends_with("desktop.hardware.open"),
                    "Disabled Next had feedback or bypassed the objective");
            desktop.buttons().setPressFeedback({});
            const auto hardware = desktop.buttons().get("hud_hardware");
            const auto original = hardware->bounds;
            desktop.update(4000);
            const auto peak = sampleHalo(desktop, original);
            desktop.update(4500);
            const auto fading = sampleHalo(desktop, original);
            desktop.update(5000);
            const auto idle = sampleHalo(desktop, original);
            require(peak.r > fading.r + 15 && fading.r > idle.r + 15 && peak.b < peak.r,
                    "Hardware hint lost its native fade and two-second cadence");
            desktop.update(6000);
            require(samePixel(sampleHalo(desktop, original), peak), "Hardware hint did not repeat its peak");
            hardware->bounds.x += 300;
            const auto moved = sampleHalo(desktop, hardware->bounds);
            const auto vacated = sampleHalo(desktop, original);
            if (!samePixel(moved, peak) || !samePixel(vacated, background)) {
                std::cerr << "Halo red channel peak=" << +peak.r << " moved=" << +moved.r
                          << " background=" << +background.r << " vacated=" << +vacated.r << '\n';
                throw std::runtime_error("Hardware hint did not follow its live control bounds");
            }
            hardware->bounds = original;
            {
                const std::array previous{hardware};
                ButtonManager::Replacement replace(desktop.buttons(), previous);
                desktop.buttons().add("hud_hardware", original);
                require(samePixel(sampleHalo(desktop, original), background),
                        "Hint followed a replacement control with the same name");
            }
            pointer(desktop, "hud_hardware", 6001);
            desktop.update(6100);
            require(samePixel(sampleHalo(desktop, original), background), "Hardware objective completion retained its hint");
            require(session.tutorial(handle)->lesson->id.ends_with("desktop.hardware.gateway"),
                    "Actual Hardware pane did not satisfy the Lua objective");
            const auto titleBeforeShow = desktop.buttons().get("tutorial_title 1");
            const auto revisionBeforeShow = session.tutorial(handle)->revision;
            pointer(desktop, "svb_priority 0", 6100);
            require(desktop.buttons().get("tutorial_title 1") == titleBeforeShow &&
                        session.tutorial(handle)->revision == revisionBeforeShow,
                    "Clicking a visible task row recreated its daemon");
            std::uint32_t now = 6100;
            const auto advance = [&](std::string_view control) {
                pointer(desktop, control, now + 1);
                now += 101;
                desktop.update(now);
                require(!desktop.takeError() && !desktop.messages().visible(), "Desktop tour encountered a UI failure");
            };
            for (unsigned i = 0; i < 3; ++i)
                advance("tutorial_next 1");
            advance("hud_memory");
            advance("tutorial_next 1");
            advance("hud_status");
            advance("tutorial_next 1");
            advance("tutorial_next 1");
            advance("hud_finance");
            advance("tutorial_next 1");
            advance("tutorial_next 1");
            pointer(desktop, "hud_software", now + 1);
            for (unsigned i = 0; i < 3; ++i)
                advance("tutorial_next 1");
            require(session.tutorial(handle)->lesson->id.ends_with("desktop.cpu.tasks"), "CPU lesson was skipped");
            const auto taskMask = desktop.buttons().get("svb_priority_mask 0")->bounds;
            desktop.update(now += 2000);
            const auto cpuIdle = sampleHalo(desktop, taskMask);
            visibleTaskRow(desktop, "cpu-lesson");
            desktop.update(now += 1000);
            require(sampleHalo(desktop, taskMask).r > cpuIdle.r + 30, "CPU lesson did not pulse the live task row");
            advance("tutorial_next 1");
            require(samePixel(sampleHalo(desktop, taskMask), background), "Leaving the CPU lesson retained the row hint");
            advance("worldmap_smallmap");
            advance("tutorial_next 1");
            require(session.tutorial(handle)->lesson->id.ends_with("desktop.map.close"),
                    "Expanded map did not reach the Close lesson");
            const auto close = desktop.buttons().get("worldmap_close")->bounds;
            const auto cancel = desktop.buttons().get("worldmap_cancel")->bounds;
            SDL_Point exposed{close.x + close.w / 2, close.y - 1};
            if (gateway) {
                // Reserved Links rows clear most of this halo. Their one-pixel gaps expose its sides.
                const int row = (close.y - 145) / 15;
                const auto slot = desktop.buttons().get("linksscreen_link " + std::to_string(row))->bounds;
                require(slot.x <= close.x && slot.x + slot.w > close.x + close.w &&
                            slot.y + slot.h >= close.y && slot.y + slot.h < close.y + close.h,
                        "Map Close no longer overlaps the native reserved Links row");
                exposed = {close.x - 1, slot.y + slot.h};
            }
            desktop.update(now += 2000);
            const auto closeIdle = sampleHalo(desktop, close);
            const auto exposedIdle = samplePixel(desktop, exposed);
            const auto cancelIdle = sampleHalo(desktop, cancel);
            desktop.update(now += 1000);
            require(samplePixel(desktop, exposed).r > exposedIdle.r + 30 &&
                        samePixel(sampleHalo(desktop, cancel), cancelIdle),
                    "Map lesson must pulse around the exposed Close halo, not Cancel");
            if (gateway)
                require(samePixel(sampleHalo(desktop, close), closeIdle),
                        "Reserved Links rows no longer occlude the map Close halo");
            advance("worldmap_close");
            require(session.tutorial(handle)->lesson->id.ends_with("desktop.mail.open") &&
                        !desktop.buttons().get("worldmap_close") && samePixel(sampleHalo(desktop, close), background),
                    "Map Close did not advance the lesson and clear its pulse");
            advance("hud_message 0");
            advance("tutorial_next 1");
            advance("tutorial_next 1");
            require(session.tutorial(handle)->lesson->id.ends_with("desktop.mission.open"),
                    "Mission notification lesson was skipped");
            advance("hud_mission 0");
            require(desktop.buttons().get("mission_title") &&
                        session.tutorial(handle)->lesson->id.ends_with("desktop.mission.details"),
                    "The actual mission pane did not satisfy the tutorial objective");
            advance("tutorial_next 1");
            const auto missionClose = desktop.buttons().get("mission_close")->bounds;
            require(session.tutorial(handle)->lesson->id.ends_with("desktop.mission.close") &&
                        session.tutorial(handle)->lesson->hints == std::vector{TutorialHint::CloseMission},
                    "Mission Close lesson did not select its native hint");
            desktop.update(now += 2000);
            const auto missionIdle = sampleHalo(desktop, missionClose);
            desktop.update(now += 1000);
            require(samePixel(sampleHalo(desktop, missionClose), missionIdle),
                    "Mission panel no longer occludes the native background hint");
            advance("mission_close");
            require(!desktop.buttons().get("mission_title") &&
                        session.tutorial(handle)->lesson->id.ends_with("desktop.complete") &&
                        samePixel(sampleHalo(desktop, missionClose), background),
                    "Mission Close did not advance the lesson and release its hint");
            advance("tutorial_next 1");
            require(!session.tutorial(handle)->lesson && desktop.buttons().get("tutorial_part1button 1 1"),
                    "Chapter one did not finish at the real menu");
            afterTour = std::max(afterTour, now + 10);
            for (const auto control : {"tutorial_part3button 3 1", "tutorial_part3 3 1"}) {
                pointer(desktop, control, now += 3);
                require(!desktop.messages().visible() && session.tutorial(handle)->lesson &&
                            session.tutorial(handle)->lesson->id.ends_with("future.welcome"),
                        "Chapter-three label did not start the selected rule");
                desktop.update(now += 3000);
                require(desktop.buttons().get("tutorial_text 1")->caption ==
                            session.tutorial(handle)->lesson->narrative.message.text,
                        "Chapter-three welcome reveal did not finish");
                pointer(desktop, "tutorial_skip 1", now += 3);
                require(!session.tutorial(handle)->lesson && desktop.buttons().get("tutorial_part3button 3 1"),
                        "Chapter-three Skip did not return to menu");
            }
            for (const auto control : {"tutorial_part2button 2 1", "tutorial_part2 2 1"}) {
                pointer(desktop, control, now += 3);
                require(!desktop.messages().visible() && session.tutorial(handle)->lesson &&
                            session.tutorial(handle)->lesson->id.ends_with("hack.welcome") &&
                            !desktop.buttons().get("tutorial_part2button 2 1"),
                        "Chapter-two menu choice did not start the selected rule");
                desktop.update(now += 3000);
                require(desktop.buttons().get("tutorial_text 1")->caption ==
                            session.tutorial(handle)->lesson->narrative.message.text,
                        "Chapter-two welcome did not finish its C++ caption reveal");
                pointer(desktop, "tutorial_skip 1", now += 3);
                require(!session.tutorial(handle)->lesson && desktop.buttons().get("tutorial_part2button 2 1"),
                        "Chapter-two Skip did not return to the shared menu");
            }
            afterTour = std::max(afterTour, now + 10);
        }
        pointer(desktop, "tutorial_part1button 1 1", afterTour);
        require(session.tutorial(handle)->lesson.has_value(), "Chapter One did not restart");
        pointer(desktop, "tutorial_title 1", afterTour + 1);
        SDL_Event move{};
        move.type = SDL_EVENT_MOUSE_MOTION;
        move.motion.windowID = SDL_GetWindowID(window.get());
        check(SDL_RenderCoordinatesToWindow(renderer.get(), 300, 300, &move.motion.x, &move.motion.y));
        desktop.event(move, afterTour + 2);
        const auto title = desktop.buttons().get("tutorial_title 1")->bounds;
        if (title.x != 304 || title.y != 301 || desktop.buttons().get("tutorial_text 1")->bounds.y != 313) {
            const auto position = desktop.buttons().pointerPosition();
            throw std::runtime_error(
                "Tutorial movement: title=" + std::to_string(title.x) + "," + std::to_string(title.y) +
                " body=" + std::to_string(desktop.buttons().get("tutorial_text 1")->bounds.y) +
                " pointer=" + (position ? std::to_string(position->x) + "," + std::to_string(position->y) : "none") +
                " selected=" + std::to_string(session.tasks()->selected().instance));
        }
        SDL_Event right{};
        right.type = SDL_EVENT_MOUSE_BUTTON_UP;
        right.button.windowID = SDL_GetWindowID(window.get());
        right.button.button = SDL_BUTTON_RIGHT;
        desktop.event(right, afterTour + 3);
        require(!session.tasks()->selected(), "Right release retained selected task");
        check(SDL_RenderCoordinatesToWindow(renderer.get(), 400, 400, &move.motion.x, &move.motion.y));
        desktop.event(move, afterTour + 4);
        require(desktop.buttons().get("tutorial_title 1")->bounds.x == title.x,
                "Unselected tutorial kept following the pointer");
        pointer(desktop, "tutorial_skip 1", afterTour + 5);
        dragWindow(desktop, session, afterTour + 10);
        pointer(desktop, "tutorial_part1button 1 1", afterTour + 100);
        require(session.tutorial(handle)->lesson.has_value(), "Moved chapter controls lost their action");
        pointer(desktop, "tutorial_close 1", afterTour + 101);
        require(!session.tutorial(handle) && !desktop.buttons().get("tutorial_text 1"),
                "Close retained task or controls");
        require(!desktop.buttons().get("svb_priority_mask 0"), "Close retained a CPU row");
        if (!custom) {
            desktop.runTutorial(afterTour + 1000);
            desktop.runTutorial(afterTour + 1000);
            const auto rows = session.tasks()->snapshot();
            require(rows.size() == 2 && rows[0].cpu.priority == .5 && rows[1].cpu.priority == .5,
                    "Two running instances did not share the initial budget");
            const auto first = desktop.buttons().get("svb_priority 0");
            const auto second = desktop.buttons().get("svb_priority 1");
            require(first && second && first->bounds.w == 0 && second->bounds.w == 0,
                    "New priority bars did not start at zero");
            desktop.update(afterTour + 1250);
            require(first->bounds.w == 25 && second->bounds.w == 25, "Priority bars did not resize over 500 ms");
            desktop.update(afterTour + 1500);
            pointer(desktop, "svb_increase 0", afterTour + 1501);
            const auto changed = session.tasks()->snapshot();
            require(changed[0].cpu.priority > .69 && changed[1].cpu.priority < .31 &&
                        first->bounds.w == 50 && second->bounds.w == 50,
                    "Increase did not apply selected allocation and preserve the starting geometry");
            desktop.update(afterTour + 2001);
            require(first->bounds.w == 69 && second->bounds.w == 29, "Priority bars did not settle at the native widths");
            pointer(desktop, "svb_decrease 0", afterTour + 2002);
            const auto decreased = session.tasks()->snapshot();
            require(decreased[0].cpu.priority > .53 && decreased[0].cpu.priority < .55 &&
                        decreased[1].cpu.priority > .45 && decreased[1].cpu.priority < .46,
                    "Decrease did not redistribute and compensate through the selected allocator");
            require(session.tasks()->remove(rows[0].handle), "Could not retire the first task");
            desktop.update(afterTour + 2102);
            require(!desktop.buttons().contains(first) && !desktop.buttons().contains(second) &&
                        desktop.buttons().get("svb_priority 0") && !desktop.buttons().get("svb_priority 1"),
                    "Compacting task rows retained a retired identity");
            require(session.tasks()->remove(rows[1].handle), "Could not retire the second task");
            desktop.update(afterTour + 2202);
        }
        require(files(home) == saved && encodeSessionRecord(*session.state(), *shared->content) == world,
                "Tutorial UI modified saved world or storage");
    }
    if (!retail.empty()) {
        std::cout << "Installed default chapter-one tour and custom Tutorial passed with " << variant
                  << " resources, SDL " << SDL_GetCurrentVideoDriver() << '/' << SDL_GetRendererName(renderer.get())
                  << '\n';
        return;
    }
    {
        auto [shared, home] = sharedData(false);
        const auto profile = put(*shared);
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        const auto image = root / "graphics/close_h.tif", parked = root / "parked-tutorial-close.tif";
        fs::rename(image, parked);
        desktop.runTutorial(0);
        fs::rename(parked, image);
        require(desktop.takeError().has_value() && !session.tasks()->first("Tutorial") &&
                    !desktop.buttons().get("tutorial_title 1") && !desktop.buttons().get("svb_priority_mask 0"),
                "Failed daemon preparation retained task or controls");
        desktop.update(1);
        require(desktop.messages().visible(), "Failed daemon lacked visible feedback");
    }
    {
        auto [shared, home] = sharedData(false);
        const auto profile = put(*shared);
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        const auto saved = files(home);
        const auto startDesktop = [&](std::uint32_t now) {
            auto desktop = std::make_unique<Desktop>(*renderer, *shared, session, *session.state(), now,
                                                      Desktop::Entry::Restored);
            desktop->start(now);
            desktop->update(now);
            return desktop;
        };
        auto desktop = startDesktop(0);
        const auto hidden = session.startTutorial(*shared->content, "en");
        session.tutorialEvent(hidden, TutorialEvent::Continue);
        desktop->update(100);
        desktop->update(600);
        require(session.tutorial(hidden)->lesson->id.ends_with("desktop.move") &&
                    !desktop->buttons().get("tutorial_title 1"),
                "Hidden tutorial did not tick independently of its view");
        session.tutorialEvent(hidden, TutorialEvent::Skip);
        const auto menuRevision = session.tutorial(hidden)->revision;

        const auto image = root / "graphics/close_h.tif", parked = root / "parked-recreate-close.tif";
        fs::rename(image, parked);
        pointer(*desktop, "svb_priority 0", 601);
        fs::rename(parked, image);
        require(desktop->takeError() && !desktop->buttons().get("tutorial_title 1") &&
                    session.tutorial(hidden)->revision == menuRevision && !session.tutorial(hidden)->lesson,
                "Failed Show changed the hidden task or published its controls");
        desktop->update(602);
        require(desktop->messages().visible(), "Failed Show did not surface an error");
        desktop->messages().close();
        pointer(*desktop, "svb_priority 0", 603);
        const auto title = desktop->buttons().get("tutorial_title 1");
        require(title && session.tutorial(hidden)->lesson->id.ends_with("desktop.welcome") &&
                    session.tasks()->snapshot().size() == 1 && !desktop->buttons().get("tutorial_part1button 1 1"),
                "Show did not restore the same task to the first lesson and clear the old menu");

        const auto stale = session.startTutorial(*shared->content, "en");
        desktop->update(604);
        desktop->buttons().activate("svb_priority 1");
        require(session.tasks()->remove(stale), "Could not retire the queued Show target");
        desktop->update(605);
        require(!desktop->buttons().get("tutorial_title 2") && !desktop->buttons().get("svb_priority 1"),
                "A stale row request recreated a removed task");

        desktop.reset();
        session.tutorialEvent(hidden, TutorialEvent::Continue);
        session.updateTasks([] { return 800u; }, {});
        require(session.tutorial(hidden)->lesson->id.ends_with("desktop.move"),
                "Desktop teardown stopped the task");
        desktop = startDesktop(801);
        const auto restored = desktop->buttons().get("tutorial_title 1");
        require(restored && restored != title && session.tasks()->first("Tutorial") == hidden &&
                    session.tutorial(hidden)->lesson->id.ends_with("desktop.welcome") && files(home) == saved,
                "Replacing the Desktop did not recreate the view around the live task");
    }
    auto [fallback, fallbackHome] = sharedData(false, "fr");
    const auto profile = put(*fallback);
    GameSession session;
    auto opening = prepareSession(*fallback->sessions, *fallback->content, profile, {});
    session.publish(opening, *fallback->content);
    Desktop desktop(*renderer, *fallback, session, *session.state(), 0, Desktop::Entry::Restored);
    desktop.start(0);
    desktop.runTutorial(0);
    desktop.update(3000);
    desktop.draw();
    if (auto error = desktop.takeError())
        throw std::runtime_error("Fallback-locale daemon: " + *error);
    require(desktop.buttons().get("tutorial_title 1") &&
                desktop.buttons().get("tutorial_title 1")->caption == "Tutorial Daemon" &&
                desktop.buttons().get("tutorial_text 1")->bounds.h == 50,
            "English fallback daemon did not prepare its narrative panel");
    const auto canonical = session.tasks()->first("Tutorial");
    require(canonical && session.tasks()->record(canonical)->title == "Tutorial" &&
                desktop.buttons().get("svb_priority 0")->caption == "Tutorial",
            "Fallback-locale CPU caption changed or bypassed the canonical Tutorial task");

    check(SDL_SetWindowSize(window.get(), 1600, 900));
    SDL_PumpEvents();
    dragWindow(desktop, session, 3001);

    std::vector<std::string> invalid{"test",     "--login-preview", "macos",         utf8(root),
                                     utf8(data), utf8(base),        "--run-tutorial"};
    std::vector<char *> argv;
    for (auto &s : invalid)
        argv.push_back(s.data());
    rejects([&] { loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, false); });
    invalid[1] = "--login";
    argv.clear();
    for (auto &s : invalid)
        argv.push_back(s.data());
    rejects([&] { loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true); });
    invalid.push_back("--run-tutorial");
    argv.clear();
    for (auto &s : invalid)
        argv.push_back(s.data());
    rejects([&] { loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true); });
    std::cout << "Tutorial replay flag, fresh/restored ownership, actual Lua "
                 "objectives, menu/Next/Close/movement, custom rules and "
                 "localization passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 6 && argc != 8)
            return 2;
        const auto path = [](const char *s) {
            const std::string_view v(s);
            return fs::path(std::u8string(v.begin(), v.end()));
        };
        const std::string_view variant = argc == 8 ? argv[6] : "macos";
        if (variant != "macos" && variant != "windows-linux")
            throw std::invalid_argument("Unknown tutorial resource variant");
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), path(argv[5]), variant,
            argc == 8 ? path(argv[7]) : fs::path{});
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
