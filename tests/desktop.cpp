// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "gateway_boot_fixture.h"
#include "initial_loading_fixture.h"
#include "gateway_connection_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <atomic>
#include <cmath>
#include <iostream>
#include <map>
#ifndef _WIN32
#include <csignal>
#include <sys/resource.h>
#endif
namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected rejection");
}
struct DigitTap {
    std::uint32_t device;
    std::atomic<unsigned> matches{0};
    explicit DigitTap(std::uint32_t id) : device(id) { check(SDL_SetAudioPostmixCallback(device, observe, this)); }
    ~DigitTap() { SDL_SetAudioPostmixCallback(device, nullptr, nullptr); }
    static void SDLCALL observe(void *user, const SDL_AudioSpec *, float *samples, int bytes) {
        auto &tap = *static_cast<DigitTap *>(user);
        for (int i = 0; i < bytes / static_cast<int>(sizeof(float)); ++i)
            if (std::abs(samples[i] - .09375f) < .0001f)
                ++tap.matches;
    }
    void wait(AudioOutput &output) {
        const auto start = SDL_GetTicks();
        do {
            output.update();
            if (matches >= 128)
                return;
            SDL_Delay(2);
        } while (SDL_GetTicks() - start < 3000);
        throw std::runtime_error("Frontend did not execute the accepted quarter-gain digit cue");
    }
};
std::string utf8(const fs::path &p) {
    auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files result;
    for (const auto &e : fs::directory_iterator(root))
        if (e.is_regular_file())
            result[e.path().filename()] = {Detail::readFile(e.path(), 4 * 1024 * 1024), e.last_write_time()};
    return result;
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
#ifndef _WIN32
class WriteLimit {
public:
    WriteLimit() {
        require(getrlimit(RLIMIT_FSIZE, &old) == 0, "Cannot read write limit");
        signal = std::signal(SIGXFSZ, SIG_IGN);
        auto next = old;
        next.rlim_cur = 0;
        require(setrlimit(RLIMIT_FSIZE, &next) == 0, "Cannot set write limit");
    }
    ~WriteLimit() {
        setrlimit(RLIMIT_FSIZE, &old);
        std::signal(SIGXFSZ, signal);
    }

private:
    rlimit old{};
    using Signal = void (*)(int);
    Signal signal;
};
#endif
enum class DesktopCase { All, Core, Recovery, Gateway, Clock, Frontend, Direct, Autosave };
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,DesktopCase selected) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite desktop", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    unsigned serial = 0;
    const auto sharedData = [&](std::string_view variant = {}) {
        const auto profiles = root / ("desktop-active-" + std::to_string(++serial));
        fs::create_directory(profiles);
        std::vector<std::string> args{"test",     "--login",    "macos",        utf8(root),   utf8(data),
                                      utf8(base), "--profiles", utf8(profiles), "--fallback", utf8(font)};
        std::vector<char *> argv;
        for (auto &s : args)
            argv.push_back(s.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        std::vector<fs::path> packs{base};
        if (!variant.empty())
            packs.push_back(root / ("desktop-" + std::string(variant)));
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        return std::pair{std::move(shared), profiles};
    };
    const auto click = [&](Frontend &frontend, SDL_Rect area, std::uint32_t now) {
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.windowID = SDL_GetWindowID(window.get());
        e.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), area.x + 1.f, area.y + 1.f, &e.button.x, &e.button.y));
        frontend.event(e, now);
    };
    const auto desktopClick = [&](Frontend &frontend, std::string_view id, std::uint32_t now) {
        require(frontend.desktop() != nullptr, "Desktop absent before click");
        auto b = frontend.desktop()->buttons().get(id);
        require(bool(b), "Missing desktop control");
        click(frontend, b->bounds, now);
    };
    const auto reachBoot = [&](Frontend &frontend) {
        click(frontend, frontend.login()->controls.buttons.get("newgame")->bounds,Test::initialTime(Test::onboardingTime(Test::bootTime(100))));
        Test::finishInitialLoading(frontend,Test::initialTime(Test::onboardingTime(Test::bootTime(100))));
        click(frontend, frontend.about()->buttons.get("publicserver_ok")->bounds, Test::onboardingTime(Test::bootTime(102)));
        frontend.update(Test::onboardingTime(Test::bootTime(1102)));
        click(frontend, frontend.publicMenu()->buttons.get("publicserver_option1")->bounds, Test::onboardingTime(Test::bootTime(1103)));
        click(frontend, frontend.membership()->buttons.get("publicserver_continue")->bounds, Test::onboardingTime(Test::bootTime(1104)));
        auto input = frontend.registration()->input();
        require(input->replace("registration_name", "Agent") &&
                    input->replace("registration_password", "desktop-private-key") &&
                    input->replace("registration_password2", "desktop-private-key"),
                "Cannot register desktop fixture");
        click(frontend, frontend.registration()->buttons.get("registration_done")->bounds, Test::onboardingTime(Test::bootTime(1105)));
        click(frontend, frontend.gateway()->buttons.get("nearestgateway_location 0")->bounds, Test::onboardingTime(Test::bootTime(1106)));
        click(frontend, frontend.explanation()->buttons.get("gateway_done")->bounds, Test::onboardingTime(Test::bootTime(1107)));
        Test::finishGatewayConnection(frontend,Test::onboardingTime(Test::bootTime(1107)));
        require(frontend.boot() && frontend.session() && !frontend.session()->bootComplete &&
                    frontend.session()->generation == 1,
                "Boot did not retain its first saved session");
        require(frontend.animating(), "Immediate completion would stall the application event loop");
        frontend.boot()->rebaseClock(Test::bootTime(1107));
    };
    const auto enter = [&](Frontend &frontend) {
        reachBoot(frontend);
        Test::finishGatewayBoot(frontend,Test::bootTime(1107));
        require(frontend.desktop() && !frontend.boot() && frontend.session()->bootComplete &&
                    frontend.session()->generation == 2,
                "Boot did not hand off after checked completion save");
    };
    const auto links = [&](Frontend &frontend, bool tutorial = false) {
        require(frontend.desktop()->buttons().get("okbutton 7 0 127.0.0.1") &&
                    !frontend.desktop()->buttons().get("linksscreen_link 0"),
                "Native started acknowledgement was skipped");
        desktopClick(frontend, "okbutton 7 0 127.0.0.1", 1120);
        require(frontend.desktop()->buttons().get("dontruntutorial 0 0 127.0.0.1") &&
                    !frontend.desktop()->buttons().get("okbutton 7 0 127.0.0.1"),
                "Native setup prompt was skipped or old controls survived");
        desktopClick(frontend, tutorial ? "runtutorial 43 0 127.0.0.1" : "dontruntutorial 0 0 127.0.0.1", 1121);
        require(frontend.desktop()->buttons().get("linksscreen_link 0") &&
                    !frontend.desktop()->buttons().get("dialogscreen_maintitle"),
                "Gateway prompt did not install initial Links");
        if (!tutorial)
            require(!frontend.desktop()->buttons().get("svb_priority 0") &&
                        !frontend.desktop()->buttons().get("tutorial_title 1"),
                    "Gateway No launched a tutorial");
    };
    const auto draw = [&](Frontend &frontend) {
        frontend.draw(0);
        check(SDL_RenderPresent(renderer.get()));
    };
    const auto saveDraft = [&] {
        auto [shared, profiles] = sharedData();
        const auto started = SDL_GetTicks();
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
        enter(frontend);
        links(frontend);
        frontend.desktop()->buttons().activate("hud_sendmail");
        frontend.update(1133);
        frontend.desktop()->buttons().highlight(frontend.desktop()->buttons().get("sendmail_body box"));
        SDL_Event typed{};
        typed.type = SDL_EVENT_TEXT_INPUT;
        typed.text.windowID = SDL_GetWindowID(window.get());
        typed.text.text = "Autosave draft";
        frontend.event(typed, 1134);
        const auto profile = frontend.session()->profile;
        // Session publication includes measured startup time in the fixture's clock.
        const auto due = 65000 + static_cast<std::uint32_t>(SDL_GetTicks() - started);
        frontend.update(due);
        require(frontend.autosavePending(), "Desktop did not dispatch autosave");
        typed.text.text = " and exit";
        frontend.event(typed, due + 1);
        SDL_Event quit{};
        quit.type = SDL_EVENT_QUIT;
        frontend.event(quit, due + 2);
        const auto autosave = decodeSessionRecord(Detail::readFile(profiles / "Agent.state0", maxSessionRecordBytes),
                                                  profile, *shared->content);
        require(autosave.generation == 3 && autosave.draft.body == "Autosave draft",
                "Autosave omitted visible composer fields or captured them after dispatch");
        const auto saved = shared->sessions->load(profile, *shared->content);
        require(frontend.closeRequested() && saved && saved->state.generation == 4 &&
                    saved->state.draft.body == "Autosave draft and exit",
                "Exit save omitted visible composer fields");
    };
    const auto navigation = [&] {
        auto [shared, profiles] = sharedData();
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
        enter(frontend);
        const auto profile = frontend.session()->profile;
        auto saved = shared->sessions->load(profile, *shared->content);
        require(saved && saved->state.bootComplete && saved->state.generation == 2 &&
                    saved->state.messages.size() == 1 && saved->state.missions.size() == 1,
                "Completion save did not precede visible desktop or duplicated delivery");
        require(
            frontend.desktop()->buttons().get("svb_titlebar") && frontend.desktop()->buttons().get("hud_mainmenu") &&
                frontend.desktop()->buttons().get("worldmap_smallmap") &&
                frontend.desktop()->buttons().get("hud_hardware") && frontend.desktop()->buttons().get("hud_message 0"),
            "Desktop omitted an adopted HUD component");
        links(frontend);
        draw(frontend);
        const auto files = snapshot(profiles);
        // The toolbar is still entering; hardware.cpp checks its settled mouse hit regions.
        frontend.desktop()->buttons().activate("hud_hardware");
        frontend.update(1130);
        require(frontend.desktop()->buttons().get("hw_title") && !frontend.desktop()->messages().visible(),
                "Frontend did not enter the selected hardware pane");
        desktopClick(frontend, "hw_showgateway", 1130);
        require(frontend.desktop()->buttons().get("gateway_background") &&
                    !frontend.desktop()->buttons().get("hw_title") && !frontend.desktop()->messages().visible(),
                "Frontend did not enter the selected gateway layout");
        require(frontend.audioOutput().hasEffect("sounds/close.wav") && frontend.desktop()->takeSoundCommands().empty(),
                "Frontend did not consume the accepted layout-entry cue");
        desktopClick(frontend, "gateway_close", 1130);
        require(!frontend.desktop()->buttons().get("gateway_background") &&
                    frontend.desktop()->buttons().get("worldmap_smallmap"),
                "Frontend did not close the gateway layout");
        frontend.desktop()->buttons().activate("hud_memory");
        frontend.update(1130);
        require(frontend.desktop()->buttons().get("memory_title") && !frontend.desktop()->messages().visible(),
                "Frontend did not enter memory inspection");
        desktopClick(frontend, "memory_title", 1130);
        require(!frontend.desktop()->buttons().get("memory_title") && frontend.desktop()->takeSoundCommands().empty(),
                "Frontend did not retire memory or consume its close cue");
        frontend.desktop()->buttons().activate("hud_status");
        frontend.update(1130);
        require(frontend.desktop()->buttons().get("status_title") && !frontend.desktop()->messages().visible(),
                "Frontend did not enter agent status");
        desktopClick(frontend, "status_title", 1130);
        require(!frontend.desktop()->buttons().get("status_title") && frontend.desktop()->takeSoundCommands().empty(),
                "Frontend did not retire status or consume its close cue");
        frontend.desktop()->buttons().activate("hud_message 0");
        frontend.update(1130);
        require(frontend.desktop()->buttons().get("email_title") && !frontend.desktop()->messages().visible(),
                "Frontend did not open the selected mail reader");
        desktopClick(frontend, "email_close", 1130);
        require(!frontend.desktop()->buttons().get("email_title") && frontend.desktop()->takeSoundCommands().empty(),
                "Frontend did not retire mail or consume its close cue");
        desktopClick(frontend, "hud_software", 1130);
        require(frontend.desktop()->buttons().get("hud_swmenu 1") && !frontend.desktop()->messages().visible() &&
                    frontend.desktop()->takeSoundCommands().empty(),
                "Frontend did not open software or consume its menu cue");
        desktopClick(frontend, "hud_software", 1130);
        require(!frontend.desktop()->buttons().get("hud_swmenu 1"), "Frontend did not toggle software independently");
        desktopClick(frontend, "worldmap_smallmap", 1131);
        require(frontend.desktop()->buttons().get("worldmap_largemap") && !frontend.desktop()->messages().visible(),
                "Map expansion did not publish the prepared overlay");
        require(frontend.audioOutput().hasEffect("sounds/close.wav") && frontend.desktop()->takeSoundCommands().empty(),
                "Frontend did not consume the published map cue");
        const auto address = frontend.session()->links.back();
        desktopClick(frontend, "worldmap " + address, 1131);
        require(frontend.session()->route == std::vector<std::string>{"127.0.0.1", address},
                "Frontend did not edit the clicked route");
        require(frontend.audioOutput().hasEffect("sounds/addlink.wav"), "Frontend did not load the addlink cue");
        require(frontend.desktop()->takeSoundCommands().empty(), "Frontend did not consume the addlink cue");
        desktopClick(frontend, "worldmap " + address, 1131);
        require(frontend.session()->route == std::vector<std::string>{"127.0.0.1"},
                "Frontend did not remove the selected hop");
        desktopClick(frontend, "worldmap_close", 1131);
        require(snapshot(profiles) == files, "UI navigation implicitly saved");
        const auto date = frontend.session()->date;
        desktopClick(frontend, "hud_speed 0", 1140);
        require(frontend.session()->speed == 0 && frontend.desktop()->messages().visible(),
                "Pause did not use shared modal");
        desktopClick(frontend, "hud_mainmenu", 1141);
        require(frontend.desktop() && frontend.session(), "Shared pause modal leaked logoff input");
        frontend.update(20000);
        require(frontend.session()->date == date && !frontend.animating(),
                "Paused desktop advanced time or failed to finish UI animations");
        desktopClick(frontend, "msgbox_close", 20001);
        require(frontend.session()->speed == 1 && frontend.animating(), "Pause did not resume scheduler");
        frontend.update(20002);
        require(frontend.session()->date == date + 1, "Resume caught up or updated the clock twice");
        desktopClick(frontend, "worldmap_smallmap", 20003);
        desktopClick(frontend, "worldmap " + address, 20003);
        desktopClick(frontend, "worldmap_connect", 20004);
        require(frontend.desktop()->buttons().get("dialler.number") &&
                    frontend.audioOutput().hasEffect("sounds/2.wav") && frontend.desktop()->takeSoundCommands().empty(),
                "Frontend did not create the keypad and execute accepted preload commands");
        frontend.audioOutput().stopEffects();
        frontend.update(20005);
        frontend.audioOutput().setMusicGain(0);
        {
            DigitTap tap(frontend.audioOutput().deviceId());
            tap.wait(frontend.audioOutput());
        }
        for (unsigned i = 1; i <= 9; ++i)
            frontend.update(20005 + i * 110);
        require(frontend.session()->connected && frontend.desktop()->buttons().get("publicserver_message") &&
                    !frontend.desktop()->buttons().get("dialler.number") &&
                    frontend.desktop()->takeSoundCommands().empty(),
                "Frontend did not complete the live route and public-server handoff");
        desktopClick(frontend, "worldmap_connect", 21000);
        desktopClick(frontend, "disconnectedscreen_click 0 127.0.0.1", 21001);
        require(!frontend.session()->connected && snapshot(profiles) == files,
                "Frontend connection/disconnection implicitly saved");
        const auto lastLink = frontend.session()->links.size() - 1;
        desktopClick(frontend, "linksscreen_link " + std::to_string(lastLink), 21002);
        require(frontend.desktop()->buttons().get("dialler.number") && frontend.session()->route.size() == 1 &&
                    frontend.desktop()->takeSoundCommands().empty(),
                "Frontend did not consume a released quick link");
        for (unsigned i = 0; i <= 9; ++i)
            frontend.update(21003 + i * 110);
        require(frontend.session()->connected &&
                    frontend.session()->route == std::vector<std::string>{"127.0.0.1", address} &&
                    frontend.desktop()->buttons().get("publicserver_message") &&
                    frontend.desktop()->takeSoundCommands().empty(),
                "Frontend did not route and drain the quick-link completion");
        desktopClick(frontend, "worldmap_connect", 22000);
        desktopClick(frontend, "disconnectedscreen_click 0 127.0.0.1", 22001);
        const auto internic = std::ranges::find(frontend.session()->links, "458.615.48.651");
        require(internic != frontend.session()->links.end(), "Missing InterNIC link");
        desktopClick(frontend, "linksscreen_link " + std::to_string(internic - frontend.session()->links.begin()), 22002);
        for (unsigned i=0;i<16;++i)frontend.update(22003+i*110);
        require(frontend.session()->connected && frontend.session()->route.back()=="458.615.48.651" &&
                    frontend.desktop()->buttons().get("messagescreen_click 1 458.615.48.651") &&
                    !frontend.desktop()->messages().visible(),"Frontend did not publish InterNIC public entry");
        desktopClick(frontend, "worldmap_connect", 24000);
        desktopClick(frontend, "disconnectedscreen_click 0 127.0.0.1", 24001);
        desktopClick(frontend, "linksscreen_deletelink 0", 24210);
        require(frontend.session()->links.size() == 4 && snapshot(profiles) == files,
                "Links mutation saved early or failed");
        const auto expectedDate = frontend.session()->date;
        std::weak_ptr<Button> old = frontend.desktop()->buttons().get("hud_mainmenu");
        desktopClick(frontend, "hud_mainmenu", 24211);
        require(frontend.login() && !frontend.desktop() && !frontend.session() && old.expired(),
                "Checked logoff did not transfer owners to login");
        saved = shared->sessions->load(profile, *shared->content);
        require(saved && saved->state.links.size() == 4 && saved->state.date == expectedDate &&
                    saved->state.speed == 1 && !saved->state.connected &&
                    saved->state.route == std::vector<std::string>{"127.0.0.1"},
                "Logoff lost supported state");
        draw(frontend);
        std::cout << "Frontend navigation, InterNIC entry and checked logoff passed\n" << std::flush;
    };
    const auto recovery = [&] {
        {
            auto [shared, profiles] = sharedData();
            Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
            enter(frontend);
            const auto before = snapshot(profiles);
            links(frontend, true);
            frontend.update(2121);
            const auto &buttons = frontend.desktop()->buttons();
            const auto row = buttons.get("svb_priority 0");
            const auto lesson = buttons.get("tutorial_text 1");
            require(row && row->caption == "Tutorial" && lesson && lesson->caption.find("Welcome") != std::string::npos &&
                        !buttons.get("svb_priority 1") && !frontend.desktop()->messages().visible() &&
                        snapshot(profiles) == before,
                    "Gateway Yes did not launch a single visible Tutorial beside Links");
            draw(frontend);
            desktopClick(frontend, "tutorial_close 1", 2122);
            require(!buttons.get("svb_priority 0") && !buttons.get("tutorial_title 1") &&
                        buttons.get("linksscreen_link 0"),
                    "Closing the Gateway tutorial did not retire the task and leave Links active");
            desktopClick(frontend, "hud_software", 2123);
            const auto other = buttons.get("hud_swmenu 10");
            require(bool(other), "Software category menu was not published");
            SDL_Event motion{};
            motion.type = SDL_EVENT_MOUSE_MOTION;
            motion.motion.windowID = SDL_GetWindowID(window.get());
            check(SDL_RenderCoordinatesToWindow(renderer.get(), other->bounds.x + 1.f, other->bounds.y + 1.f,
                                                &motion.motion.x, &motion.motion.y));
            frontend.event(motion, 2124);
            desktopClick(frontend, "hud_software 0", 2125);
            require(buttons.get("tutorial_title 2") && buttons.get("svb_priority 0") &&
                        !buttons.get("hud_swmenu 10") && !frontend.failed() &&
                        frontend.audioOutput().hasEffect("sounds/runsoftware.wav") &&
                        frontend.desktop()->takeSoundCommands().empty() && snapshot(profiles) == before,
                    "Frontend did not execute and consume the Software launch cue");
        }
        {
            auto [shared, profiles] = sharedData();
            Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
            reachBoot(frontend);
            const auto before = snapshot(profiles);
            const auto state = encodeSessionRecord(*frontend.session(), *shared->content);
            const auto blocked = profiles / "Agent.state1";
            fs::create_directory(blocked);
            Test::finishGatewayBoot(frontend,Test::bootTime(1107));
            require(frontend.boot() && !frontend.desktop() && !frontend.session()->bootComplete &&
                        frontend.boot()->messages.visible() && snapshot(profiles) == before,
                    "Failed completion published state or damaged records");
            frontend.update(30000);
            require(snapshot(profiles) == before && frontend.boot(), "Completion save retried automatically");
            const auto image = root / "graphics/worldmapsmall_defcon.tif", parked = root / "parked-desktop-map.tif";
            fs::rename(image, parked);
            fs::remove(blocked);
            auto yes = frontend.boot()->buttons.get("msgbox_yes");
            require(bool(yes), "Completion failure did not offer explicit retry");
            click(frontend, yes->bounds, 30001);
            require(frontend.desktop() && !frontend.boot() && frontend.session()->generation == 2,
                    "Retained desktop/completion did not survive retry without its source image");
            auto expected = decodeSessionRecord(state, frontend.session()->profile, *shared->content);
            expected.bootComplete = true;
            expected.generation = 2;
            require(encodeSessionRecord(*frontend.session(), *shared->content) ==
                        encodeSessionRecord(expected, *shared->content),
                    "Completion retry regenerated or changed the world");
            fs::rename(parked, image);
            draw(frontend);
        }
#ifndef _WIN32
        {
            auto [shared, profiles] = sharedData();
            Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
            reachBoot(frontend);
            const auto before = snapshot(profiles);
            {
                const WriteLimit limit;
                Test::finishGatewayBoot(frontend,Test::bootTime(1107));
            }
            require(frontend.boot() && !frontend.desktop() && snapshot(profiles) == before &&
                        !frontend.session()->bootComplete,
                    "Partial completion write leaked publication");
            click(frontend, frontend.boot()->buttons.get("msgbox_yes")->bounds, 1111);
            require(frontend.desktop() && frontend.session()->generation == 2, "Partial completion write could not retry");
        }
#endif
        {
            auto [shared, profiles] = sharedData();
            Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
            enter(frontend);
            links(frontend);
            desktopClick(frontend, "worldmap_smallmap", 1130);
            desktopClick(frontend, "worldmap " + frontend.session()->links.back(), 1131);
            desktopClick(frontend, "worldmap_connect", 1132);
            const auto pending = frontend.desktop()->buttons().get("dialler.number");
            require(bool(pending), "Logoff fixture did not retain a pending keypad");
            const auto profile = frontend.session()->profile;
            const auto before = snapshot(profiles);
            frontend.desktop()->buttons().activate("hud_sendmail"); frontend.update(1133);
            frontend.desktop()->buttons().highlight(frontend.desktop()->buttons().get("sendmail_body box"));
            SDL_Event typed{}; typed.type=SDL_EVENT_TEXT_INPUT; typed.text.windowID=SDL_GetWindowID(window.get()); typed.text.text="Logoff draft";
            frontend.event(typed,1134);
            auto expected=*frontend.session(); expected.draft.body="Logoff draft";
            const auto state = encodeSessionRecord(expected, *shared->content);
            const auto parked = profiles / "parked-state";
            fs::rename(profiles / "Agent.state0", parked);
            fs::create_directory(profiles / "Agent.state0");
            desktopClick(frontend, "hud_mainmenu", 1140);
            require(frontend.desktop() && !frontend.login() &&
                        frontend.desktop()->buttons().get("dialler.number") == pending &&
                        encodeSessionRecord(*frontend.session(), *shared->content) == state &&
                        frontend.desktop()->messages().visible(),
                    "Failed logoff changed active session or removed desktop");
            fs::remove(profiles / "Agent.state0");
            fs::rename(parked, profiles / "Agent.state0");
            require(snapshot(profiles) == before, "Failed logoff damaged session bytes/timestamps");
            frontend.desktop()->messages().close();
            frontend.desktop()->buttons().highlight(frontend.desktop()->buttons().get("sendmail_body box"));
            typed.text.text=" retry"; frontend.event(typed,1141);
            desktopClick(frontend, "hud_mainmenu", 1142);
            require(frontend.login() && !frontend.session() &&
                        shared->sessions->load(profile, *shared->content)->state.generation == 3 &&
                        shared->sessions->load(profile, *shared->content)->state.draft.body == "Logoff draft retry",
                    "Explicit logoff retry failed");
        }
        saveDraft();
        std::cout << "Desktop tutorial, completion recovery, logoff recovery and draft saves passed\n" << std::flush;
    };
    const auto gateway = [&] {
        for (const std::string_view variant : {"custom", "bad-setup", "bad-tip", "bad-tutorial", "control-conflict"}) {
            auto [shared, profiles] = sharedData(variant == "control-conflict" || variant == "bad-tutorial" ? "" : variant);
            Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
            enter(frontend);
            const auto files = snapshot(profiles);
            if (std::string_view(variant) == "custom") {
                require(ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                        "Gateway translation changed gameplay identity");
                require(frontend.desktop()->buttons().get("text2 0 0")->caption == "Écran du Gateway e\u0301",
                        "Gateway translation was not selected");
                desktopClick(frontend, "okbutton 7 0 127.0.0.1", 1120);
                require(bool(frontend.desktop()->buttons().get("dontruntutorial 0 0 127.0.0.1")),
                        "Translation changed gateway progression");
                desktopClick(frontend, "dontruntutorial 0 0 127.0.0.1", 1121);
                require(bool(frontend.desktop()->buttons().get("linksscreen_link 0")), "Setup did not open Links");
            } else if (std::string_view(variant) == "bad-tutorial") {
                desktopClick(frontend, "okbutton 7 0 127.0.0.1", 1120);
                const auto &buttons = frontend.desktop()->buttons();
                const auto page = buttons.get("runtutorial 43 0 127.0.0.1");
                const auto image = root / "graphics/close_h.tif", parked = root / "parked-gateway-tutorial-close.tif";
                fs::rename(image, parked);
                desktopClick(frontend, "runtutorial 43 0 127.0.0.1", 1121);
                fs::rename(parked, image);
                require(frontend.failed() && frontend.desktop()->messages().visible() &&
                            buttons.get("runtutorial 43 0 127.0.0.1") == page && !buttons.get("linksscreen_link 0") &&
                            !buttons.get("svb_priority 0") && !buttons.get("tutorial_title 1"),
                        "Failed Tutorial launch retired Setup or left a task running");
            } else {
                const auto page = frontend.desktop()->buttons().get("okbutton 7 0 127.0.0.1");
                const auto foreign = std::string_view(variant) == "control-conflict"
                    ? frontend.desktop()->buttons().add("caption 0 0", {1, 700, 2, 2}) : nullptr;
                desktopClick(frontend, "okbutton 7 0 127.0.0.1", 1120);
                require(frontend.failed() && frontend.desktop()->messages().visible() &&
                            frontend.desktop()->buttons().get("okbutton 7 0 127.0.0.1") == page &&
                            !frontend.desktop()->buttons().get("dontruntutorial 0 0 127.0.0.1"),
                        "Failed setup preparation replaced Started");
                frontend.desktop()->messages().close();
                desktopClick(frontend, "okbutton 7 0 127.0.0.1", 1121);
                require(!frontend.desktop()->messages().visible(), "Failed navigation retried");
                if (foreign) require(frontend.desktop()->buttons().contains(foreign), "Gateway rollback removed a foreign control");
            }
            require(snapshot(profiles) == files, "Gateway navigation changed storage");
            draw(frontend);
        }
        {
            auto [shared, profiles] = sharedData("bad-start");
            Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
            reachBoot(frontend);
            const auto before = snapshot(profiles);
            Test::finishGatewayBoot(frontend,Test::bootTime(1107));
            require(frontend.boot() && !frontend.desktop() && !frontend.session()->bootComplete &&
                        snapshot(profiles) == before,
                    "Failed gateway preparation fabricated startup success");
            frontend.boot()->messages.close();
            click(frontend, frontend.boot()->buttons.get("onboarding_return")->bounds, 1111);
            require(frontend.login() && !frontend.session() && snapshot(profiles) == before,
                    "Canceling desktop preparation changed saved state");
        }
        std::cout << "Desktop gateway translations and preparation rollback passed\n" << std::flush;
    };
    const auto clock = [&] {
        {
            auto [shared, profiles] = sharedData();
            Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
            enter(frontend);
            desktopClick(frontend, "hud_speed 2", 1120);
            require(frontend.session()->speed==2,"Desktop did not route speed selection to its C++ header");
            desktopClick(frontend,"hud_speed 0",1121);
            require(frontend.session()->speed==0 && frontend.desktop()->messages().visible(),"Desktop did not route pause to its shared dialog");
            desktopClick(frontend,"msgbox_close",1122);
            require(frontend.session()->speed==1 && !frontend.desktop()->messages().visible(),"Desktop pause did not resume through its shared input owner");
        }
        {
            auto [shared, profiles] = sharedData("clock-count");
            Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
            enter(frontend);
            const auto date = frontend.session()->date;
            frontend.update(2000);
            require(frontend.session()->date == date + 1,
                    "Desktop update invoked the selected session clock more than once");
        }
        {
            auto [shared, profiles] = sharedData("clock-failure");
            Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
            enter(frontend);
            require(!frontend.failed() && !frontend.desktop()->messages().visible(),
                    "Clock failure fixture reached Desktop with a startup error");
            const auto date = frontend.session()->date;
            desktopClick(frontend, "hud_speed 2", 1120);
            require(frontend.session()->speed == 2 && !frontend.failed() && !frontend.desktop()->messages().visible(),
                    "Desktop did not arm the clock failure fixture at speed 2");
            frontend.update(3000);
            require(frontend.failed() && frontend.desktop()->messages().visible() && frontend.session()->date == date,
                    "Clock failure lost desktop feedback or changed time");
            frontend.desktop()->messages().close();
            frontend.update(100000);
            require(frontend.session()->date == date && !frontend.desktop()->messages().visible(),
                    "Failed clock retried or used a default fallback");
            draw(frontend);
        }
        std::cout << "Desktop pause, single clock update and clock failure feedback passed\n" << std::flush;
    };
    const auto direct = [&] {
        auto [shared, profiles] = sharedData();
        OnboardingProfile profile{{"Direct", "desktop-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot create transition fixture");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, [&](ScriptCancellation token) {
            return createSession(*shared->content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared->content);
        const auto before = snapshot(profiles);
        const auto revision = session.revision();
        auto completion = session.prepareCompletion(*shared->content);
        rejects([&] {
            session.complete(completion, *shared->sessions, *shared->content, std::make_shared<std::atomic_bool>(true));
        });
        require(session.revision() == revision && !session.state()->bootComplete && completion.state() &&
                    snapshot(profiles) == before,
                "Canceled completion changed ownership/storage");
        session.state()->speed = 2;
        rejects([&] { session.complete(completion, *shared->sessions, *shared->content); });
        require(completion.state() && !session.state()->bootComplete, "Stale completion was consumed");
        session.state()->speed = 1;
        session.complete(completion, *shared->sessions, *shared->content);
        require(!completion.state() && session.state()->bootComplete && session.revision() == revision + 1,
                "Completion ownership transfer differs");
        auto &model = *session.state();
        const auto seed = *model.findHost("128.185.0.4");
        while (model.links.size() < 42) {
            auto host = seed;
            host.address = "desktop-filter-" + std::to_string(model.links.size());
            model.links.push_back(host.address);
            model.hosts.push_back(std::move(host));
        }
        model.validate(*shared->content);
        {
            Desktop desktop(*renderer, *shared, session, model, 12000, Desktop::Entry::Restored);
            desktop.start(12000);
            const auto release = [&](std::string_view id, std::uint32_t now) {
                const auto b = desktop.buttons().get(id);
                if (!b)
                    throw std::runtime_error("Missing long-Links control: " + std::string(id));
                SDL_Event event{};
                event.type = SDL_EVENT_MOUSE_BUTTON_UP;
                event.button.windowID = SDL_GetWindowID(window.get());
                event.button.button = SDL_BUTTON_LEFT;
                check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f,
                                                    &event.button.x, &event.button.y));
                desktop.event(event, now);
            };
            const auto key = [&](SDL_Keycode value) {
                SDL_Event event{};
                event.type = SDL_EVENT_KEY_DOWN;
                event.key.windowID = SDL_GetWindowID(window.get());
                event.key.key = value;
                desktop.event(event, 12020);
            };
            const auto text = [&](const char *value) {
                SDL_Event event{};
                event.type = SDL_EVENT_TEXT_INPUT;
                event.text.windowID = SDL_GetWindowID(window.get());
                event.text.text = value;
                desktop.event(event, 12020);
            };
            release("okbutton 0 0 127.0.0.1", 12001);
            auto field = desktop.buttons().get("linksscreen_filtertext");
            require(field && desktop.buttons().editable(field->id()), "Desktop rejected a long gateway list");
            key(SDLK_TAB);
            text("InterNIC");
            desktop.draw();
            require(SDL_TextInputActive(window.get()) && desktop.buttons().highlighted() == field,
                    "Desktop did not delegate text focus to the live Links editor");
            model.speed = 0;
            key(SDLK_RETURN);
            require(desktop.buttons().get("linksscreen_link 0")->caption == model.links[0],
                    "Paused Desktop delivered Return to the filter");
            model.speed = 1;
            key(SDLK_RETURN);
            require(desktop.buttons().get("linksscreen_link 0")->caption == "458.615.48.651",
                    "Desktop did not apply the field through its shared event route");
            release("worldmap_smallmap", 12030);
            text("ignored");
            desktop.draw();
            require(desktop.buttons().get("worldmap_largemap") && field->caption == "InterNIC" &&
                        !SDL_TextInputActive(window.get()),
                    "Expanded map retained active Links text input");
            release("worldmap_close", 12031);
            require(desktop.buttons().get(field->id()) == field && field->caption == "InterNIC",
                    "Map handoff replaced the remote editor");
            key(SDLK_TAB);
            key(SDLK_ESCAPE);
            text("Public");
            key(SDLK_RETURN);
            const auto files = snapshot(profiles);
            release("linksscreen_link 0", 12040);
            for (unsigned i = 0; i < 30 && desktop.buttons().get("dialler.number"); ++i)
                desktop.update(12200 + i * 110);
            desktop.draw();
            require(!desktop.buttons().get("linksscreen_filtertext") &&
                        !desktop.buttons().editable("linksscreen_filtertext") && !SDL_TextInputActive(window.get()) &&
                        desktop.buttons().get("publicserver_ok") && !desktop.takeError() && snapshot(profiles) == files,
                    "Remote replacement retained the filter editor, failed connection or saved implicitly");
        }
        auto connection=session.prepareConnection({"127.0.0.1",model.links[0]},true,*shared->content);
        session.commitConnection(connection);
        model.savedRoute = model.route;
        const auto route = model.savedRoute;
        const auto date = model.date;
        const auto files = snapshot(profiles);
        rejects([&] { session.logoff(*shared->sessions, *shared->content, std::make_shared<std::atomic_bool>(true)); });
        require(session.state()->connected && snapshot(profiles) == files, "Canceled logoff changed state/files");
        session.logoff(*shared->sessions, *shared->content);
        auto saved = shared->sessions->load(profile, *shared->content);
        require(!session.state() && saved && !saved->state.connected &&
                    saved->state.route == std::vector<std::string>{"127.0.0.1"} && saved->state.savedRoute == route &&
                    saved->state.date == date && saved->state.speed == 1,
                "Logoff did not preserve saved route/date/speed");
        std::cout << "Direct completion, filter ownership and checked logoff passed\n" << std::flush;
    };
    const auto finance = [&] {
        auto [shared, profiles] = sharedData();
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(Test::onboardingTime(Test::bootTime(0))));
        const auto started = SDL_GetTicks();
        enter(frontend);
        links(frontend);
        // Publication rebases HUD animation by its measured preparation time.
        const auto now = 2000 + static_cast<std::uint32_t>(SDL_GetTicks() - started);
        frontend.update(now);
        const auto files = snapshot(profiles);
        const auto remote = frontend.desktop()->buttons().get("linksscreen_link 0");
        desktopClick(frontend, "hud_finance", now + 1);
        frontend.update(now + 2);
        const auto balance = frontend.desktop()->buttons().get("finance_balance");
        require(balance && frontend.desktop()->buttons().contains(remote) &&
                    balance->caption == "Balance : 3000 credits",
                "Frontend did not deliver finance selection/polling beside its remote page");
        draw(frontend);
        desktopClick(frontend, "finance_title", now + 3);
        require(!frontend.desktop()->buttons().get("finance_title") &&
                    frontend.audioOutput().hasEffect("sounds/close.wav") &&
                    frontend.desktop()->takeSoundCommands().empty() && snapshot(profiles) == files,
                "Frontend did not consume finance close audio or finance changed storage");
        desktopClick(frontend, "hud_finance", now + 4);
        desktopClick(frontend, "finance_account 0", now + 5);
        const auto bank = frontend.session()->account.bank;
        for (unsigned i = 0; i < 24 && frontend.desktop()->buttons().get("dialler.number"); ++i)
            frontend.update(now + 200 + i * 110);
        frontend.update(now + 4000);
        require(frontend.session()->connected && frontend.session()->route.back() == bank &&
                    frontend.desktop()->buttons().get("bank_maintitle") &&
                    frontend.desktop()->buttons().get("finance_title") &&
                    frontend.desktop()->takeSoundCommands().empty() && snapshot(profiles) == files,
                "Frontend did not complete account dial and bank handoff with independent local/audio ownership");
        desktopClick(frontend, "bank_option0", now + 4001);
        require(frontend.desktop()->buttons().get("accountscreen_balance") &&
                    frontend.desktop()->buttons().get("accountscreen_balance")->caption == "3000" &&
                    frontend.desktop()->buttons().get("accountscreen_loanrate")->caption == "(20% apr)",
                "Frontend did not publish the polled account overview");
        draw(frontend);
        desktopClick(frontend, "accountscreen_close", now + 4002);
        require(frontend.desktop()->buttons().get("bank_maintitle") &&
                    !frontend.desktop()->buttons().get("accountscreen_close") &&
                    frontend.desktop()->buttons().get("finance_title") && snapshot(profiles) == files,
                "Frontend account return lost the local pane or wrote storage");
        draw(frontend);
        std::cout << "Desktop Finance dial and account return passed\n" << std::flush;
    };

    switch (selected) {
    case DesktopCase::All:
        navigation();
        recovery();
        gateway();
        clock();
        direct();
        finance();
        break;
    case DesktopCase::Core:
        navigation();
        direct();
        finance();
        break;
    case DesktopCase::Recovery:
        recovery();
        break;
    case DesktopCase::Gateway:
        gateway();
        break;
    case DesktopCase::Clock:
        clock();
        break;
    case DesktopCase::Frontend:
        navigation();
        break;
    case DesktopCase::Direct:
        direct();
        break;
    case DesktopCase::Autosave:
        saveDraft();
        std::cout << "Desktop autosave and exit captured their own drafts\n";
        break;
    }
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5 && argc != 6) return 2;
        auto selected = DesktopCase::All;
        if (argc == 6) {
            const std::string_view option(argv[5]);
            if (option == "--frontend") selected = DesktopCase::Frontend;
            else if (option == "--direct") selected = DesktopCase::Direct;
            else if (option == "--autosave") selected = DesktopCase::Autosave;
            else if (option == "--core") selected = DesktopCase::Core;
            else if (option == "--recovery") selected = DesktopCase::Recovery;
            else if (option == "--gateway") selected = DesktopCase::Gateway;
            else if (option == "--clock") selected = DesktopCase::Clock;
            else return 2;
        }
        const auto path = [](const char *x) {
            std::string_view s(x);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), selected);
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
