// SPDX-License-Identifier: GPL-3.0-or-later
#include "session_account_fixture.h"
#include "app/desktop.h"
#include "game/computer_activity.h"
#include "game/initialized_computers.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <map>
#include <optional>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, std::string_view why) {
    if (!value) throw std::runtime_error(std::string(why));
}
void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
std::string utf8(const fs::path &path) {
    const auto bytes = path.u8string();
    return {bytes.begin(), bytes.end()};
}
auto files(const fs::path &root) {
    std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>> result;
    for (const auto &entry : fs::recursive_directory_iterator(root))
        if (entry.is_regular_file())
            result[entry.path().lexically_relative(root)] = {Detail::readFile(entry.path(), maxSessionRecordBytes),
                                                             entry.last_write_time()};
    return result;
}
struct Tour {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    GameSession &session;
    Desktop &desktop;
    std::uint32_t now = 0;
    TaskHandle tutorial{};
    unsigned worldUpdates = 0;

    std::shared_ptr<Button> button(std::string_view id) {
        auto value = desktop.buttons().get(id);
        if (!value) throw std::runtime_error("Missing control " + std::string(id) + " at " + lesson());
        return value;
    }
    std::string lesson() const {
        const auto *state = session.tutorial(tutorial);
        return state && state->lesson ? state->lesson->id : "menu";
    }
    void pointer(float x, float y, Uint32 type, Uint8 mouseButton = SDL_BUTTON_LEFT) {
        SDL_Event event{};
        event.type = type;
        const auto window = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
        float wx, wy;
        check(SDL_RenderCoordinatesToWindow(&renderer, x, y, &wx, &wy));
        if (type == SDL_EVENT_MOUSE_MOTION) {
            event.motion.windowID = window;
            event.motion.x = wx;
            event.motion.y = wy;
        } else {
            event.button.windowID = window;
            event.button.button = mouseButton;
            event.button.x = wx;
            event.button.y = wy;
        }
        desktop.event(event, ++now);
    }
    void click(std::string_view id) {
        const auto bounds = button(id)->bounds;
        const float x = bounds.x + 2.f, y = bounds.y + 2.f;
        pointer(x, y, SDL_EVENT_MOUSE_MOTION);
        pointer(x, y, SDL_EVENT_MOUSE_BUTTON_DOWN);
        pointer(x, y, SDL_EVENT_MOUSE_BUTTON_UP);
    }
    void drop() { pointer(200, 600, SDL_EVENT_MOUSE_BUTTON_UP, SDL_BUTTON_RIGHT); }
    void frame(std::uint32_t elapsed = 101) {
        session.updateClock(now += elapsed);
        const auto deadline = session.state()->worldNextUpdate;
        desktop.update(now);
        if (session.state()->worldNextUpdate != deadline) ++worldUpdates;
        desktop.draw();
        check(SDL_RenderPresent(&renderer));
        (void)desktop.takeSoundCommands();
        if (const auto error = desktop.takeError()) throw std::runtime_error(*error);
    }
    template <class F> void until(F done, std::string_view why, unsigned limit = 1600) {
        for (unsigned i = 0; i < limit && !done(); ++i)
            frame();
        require(done(), std::string(why) + " at " + lesson());
    }
    void expect(std::string_view suffix) {
        until([&] { return lesson() == "hacker-elite:tutorial." + std::string(suffix); },
              "Did not reach " + std::string(suffix));
        std::cout << "  " << suffix << std::endl;
    }
    void next(std::string_view destination) {
        require(session.tutorial(tutorial)->lesson->canContinue, "Next is disabled");
        click("tutorial_next " + std::to_string(tutorial.instance));
        expect(destination);
    }
    void wait(unsigned frames) {
        for (unsigned i = 0; i < frames; ++i)
            frame();
    }
    void disconnect() {
        click("worldmap_connect");
        until([&] { return !session.state()->connected; }, "Manual disconnect did not commit");
        click("disconnectedscreen_click 0 127.0.0.1");
    }
    void connect(std::string_view address) {
        const auto &links = session.state()->links;
        const auto found = std::ranges::find(links, address);
        require(found != links.end(), "Missing saved host link");
        click("linksscreen_link " + std::to_string(found - links.begin()));
        until([&] { return session.state()->connected && !desktop.buttons().get("dialler.number"); },
              "Quick connection did not commit");
    }
    void userId() {
        click("messagescreen_click 1 128.185.0.4");
        until([&] { return bool(desktop.buttons().get("useridscreen_image")); }, "Missing UserID");
    }
    void shop() {
        click("useridscreen_code 0");
        wait(50);
        click("useridscreen_proceed");
        until([&] { return bool(desktop.buttons().get("menuscreentext 2 6 128.185.0.8")); },
              "Internal Services login failed");
        wait(10);
        click("menuscreentext 2 6 128.185.0.8");
        until([&] { return bool(desktop.buttons().get("swsales_accept")); }, "Shop did not open");
    }
    TaskHandle launch(std::string_view title, unsigned category) {
        if (!desktop.buttons().get("hud_swmenu 1")) {
            click("hud_software");
        }
        wait(5);
        click("hud_swmenu " + std::to_string(category));
        wait(3);
        const auto caption = button("hud_software 0")->caption;
        click("hud_software 0");
        const auto handle = session.tasks()->first(title);
        if (!handle)
            throw std::runtime_error("Installed " + std::string(title) + " did not launch from " + caption + ": " +
                                     desktop.takeError().value_or("no controller error") + "; " +
                                     std::string(desktop.messages().text()));
        return handle;
    }
    void target(TaskHandle breaker) {
        if (session.tasks()->selected() != breaker) click("passwordbreaker " + std::to_string(breaker.instance));
        click("useridscreen_image");
        require(session.passwordBreaker(breaker) && session.passwordBreaker(breaker)->targeted && session.security() &&
                    session.security()->progress.tracing,
                "Password target did not start cracking and shared tracing");
    }
};

void desktopTour(Tour &t, bool inspectSoftware) {
    t.expect("desktop.welcome");
    t.next("desktop.move");
    t.next("desktop.hardware.open");
    t.click("hud_hardware");
    t.expect("desktop.hardware.gateway");
    t.next("desktop.hardware.location");
    t.next("desktop.hardware.upgrades");
    t.next("desktop.memory.open");
    t.click("hud_memory");
    t.expect("desktop.memory.contents");
    t.next("desktop.status.open");
    t.click("hud_status");
    t.expect("desktop.status.ratings");
    t.next("desktop.status.work");
    t.next("desktop.finance.open");
    t.click("hud_finance");
    t.expect("desktop.finance.balance");
    t.next("desktop.mail.compose");
    t.next("desktop.software.run");
    if (inspectSoftware) t.click("hud_software");
    t.next("desktop.location");
    t.next("desktop.clock.speed");
    t.next("desktop.cpu.tasks");
    t.wait(30);
    require(bool(t.desktop.buttons().get("hud_swmenu 1")) == inspectSoftware,
            "CPU lesson lost the selected open/closed Software state");
    const auto row = t.button("svb_priority 0");
    require(row->caption == "Tutorial" && row->bounds.w == 100 && t.session.tasks()->snapshot().size() == 1 &&
                t.session.tutorial(t.tutorial)->lesson->hints == std::vector{TutorialHint::FirstTaskPriority},
            "CPU lesson lost the running Tutorial row or its owned hint");
    t.desktop.draw();
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&t.renderer, nullptr),
                                                                       SDL_DestroySurface);
    check(bool(pixels));
    unsigned name = 0, bar = 0;
    for (int y = 23; y < 33; ++y)
        for (int x = 335; x < 435; ++x) {
            Uint8 r, g, b, a;
            check(SDL_ReadSurfacePixel(pixels.get(), x, y, &r, &g, &b, &a));
            if (r > 230 && g > 230 && b > 230) ++name;
            if (x < 340 && b > 80 && b > r + 40) ++bar;
        }
    require(name >= 8 && bar >= 8, "The CPU lesson's final frame hides its Tutorial name or allocation bar");
    if (const auto directory = std::getenv("HE_TUTORIAL_SEQUENCE_CAPTURE")) {
        const auto path = fs::path(directory) / ("cpu-" + t.shared.locale +
                                                 (inspectSoftware ? "-software-open.bmp" : "-software-closed.bmp"));
        check(SDL_SaveBMP(pixels.get(), utf8(path).c_str()));
    }
    check(SDL_RenderPresent(&t.renderer));
    t.next("desktop.map.open");
    t.click("worldmap_smallmap");
    t.expect("desktop.map.connections");
    t.next("desktop.map.close");
    t.click("worldmap_close");
    t.expect("desktop.mail.open");
    t.click("hud_message 0");
    t.expect("desktop.mail.welcome");
    t.next("desktop.missions.queue");
    t.next("desktop.mission.open");
    t.click("hud_mission 0");
    t.expect("desktop.mission.details");
    t.next("desktop.mission.close");
    t.click("mission_close");
    t.expect("desktop.complete");
    t.wait(30);
    require(t.button("tutorial_text " + std::to_string(t.tutorial.instance))->caption ==
                t.session.tutorial(t.tutorial)->lesson->narrative.message.text,
            "Chapter-one final narrative did not finish its reveal");
    t.click("tutorial_next " + std::to_string(t.tutorial.instance));
    t.until([&] { return !t.session.tutorial(t.tutorial)->lesson; }, "Chapter one did not return to the menu");
    require(t.session.tasks()->first("Tutorial") == t.tutorial && t.session.tasks()->snapshot().size() == 1 &&
                !t.desktop.buttons().get("mission_close") && !t.desktop.buttons().get("worldmap_close"),
            "Chapter-one completion replaced the task or retained an objective view");
}

void futureTour(Tour &t, bool checkHelpCategory) {
    auto expected = *t.session.state();
    const auto start = t.worldUpdates;
    t.click("tutorial_part3button 3 " + std::to_string(t.tutorial.instance));
    t.wait(1);
    t.expect("future.welcome");
    t.next("future.internal.connect");
    t.connect("128.185.0.8");
    t.expect("future.internal.login");
    t.frame(999);
    require(t.button("tutorial_text " + std::to_string(t.tutorial.instance))->caption !=
                t.session.tutorial(t.tutorial)->lesson->narrative.message.text,
            "Future login caption finished before 1000 ms");
    t.frame(1);
    require(t.button("tutorial_text " + std::to_string(t.tutorial.instance))->caption ==
                t.session.tutorial(t.tutorial)->lesson->narrative.message.text,
            "Future login caption missed its 1000-ms boundary");
    t.click("useridscreen_code 0");
    t.wait(50);
    t.click("useridscreen_proceed");
    t.expect("future.missions.open");
    t.wait(10);
    t.click("menuscreentext 1 4 128.185.0.8");
    t.expect("future.missions.available");
    require(t.session.state()->missionBoard && t.session.state()->missionBoard->offers.empty() &&
                t.button("BBmessage 0")->caption.empty(),
            "Tour fabricated missions for the board explanation");
    t.next("future.clock.accelerate");
    require(t.session.tutorial(t.tutorial)->lesson->hints == std::vector{TutorialHint::Pause, TutorialHint::NormalSpeed,
                                                                         TutorialHint::FastSpeed,
                                                                         TutorialHint::FastestSpeed},
            "Future tour did not request all native speed hints");
    t.next("future.missions.payment");
    require(t.session.tutorial(t.tutorial)->lesson->hints.empty(), "Future tour retained speed hints");
    for (const auto id : {"future.missions.rating", "future.missions.neuromancer", "future.missions.eligibility",
                          "future.missions.close"})
        t.next(id);
    t.click("bbs_exit");
    t.expect("future.help.intro");
    t.wait(10);
    if (checkHelpCategory) {
        t.click("menuscreentext 6 20 128.185.0.8");
        t.wait(10);
        t.click("menuscreentext 3 35 128.185.0.8");
        t.wait(10);
    }
    t.next("future.help.open");
    if (checkHelpCategory) {
        t.wait(10);
        require(t.lesson().ends_with("future.help.open"), "A Help category satisfied the exact root gate");
        t.click("menuscreentext 6 20 128.185.0.8");
    } else
        t.click("menuscreentext 6 20 128.185.0.8");
    t.expect("future.help.security");
    t.next("future.help.reference");
    t.next("future.help.tools");
    t.next("future.help.close");
    t.wait(10);
    t.click("menuscreentext 4 1 128.185.0.8");
    t.expect("future.gateway.intro");
    t.next("future.gateway.capacity");
    t.next("future.gateway.open");
    t.wait(10);
    t.click("menuscreentext 4 8 128.185.0.8");
    t.expect("future.gateway.options");
    require(bool(t.desktop.buttons().get("changegateway_picture")), "Catalogue narration bypassed the actual view");
    for (const auto id :
         {"future.gateway.exchange", "future.gateway.privacy", "future.gateway.seizure", "future.gateway.restart",
          "future.gateway.security", "future.gateway.destroy", "future.complete"})
        t.next(id);
    t.wait(30);
    require(t.button("tutorial_text " + std::to_string(t.tutorial.instance))->caption ==
                t.session.tutorial(t.tutorial)->lesson->narrative.message.text,
            "Final future narrative did not complete its C++ reveal");
    if (const auto directory = std::getenv("HE_TUTORIAL_FUTURE_CAPTURE")) {
        t.desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
            SDL_RenderReadPixels(&t.renderer, nullptr), SDL_DestroySurface);
        check(bool(pixels));
        const auto path = fs::path(directory) / ("future-" + t.shared.locale + ".bmp");
        check(SDL_SaveBMP(pixels.get(), utf8(path).c_str()));
    }
    t.click("tutorial_next " + std::to_string(t.tutorial.instance));
    t.until([&] { return !t.session.tutorial(t.tutorial)->lesson; }, "Future tour did not return to the chapter menu");
    require(bool(t.desktop.buttons().get("changegateway_close")), "Tutorial menu navigated away from the catalogue");
    t.click("changegateway_close");
    t.wait(10);
    t.disconnect();
    const auto &observed = *t.session.state();
    for (auto tick = start; tick < t.worldUpdates; ++tick)
        applyComputerActivity(*t.shared.content, expected);
    expected.date = observed.date;
    expected.worldNextUpdate = observed.worldNextUpdate;

    const auto checkRoute = [&](std::string_view address, std::initializer_list<int> types) {
        auto &bank = std::ranges::find(expected.companyWorld->computers, address, &SessionComputer::address)->logs.value();
        const auto &entries = observed.findComputer(address)->logs.value().entries();
        for (const auto type : types) {
            const auto &entry = entries.at(bank.entries().size());
            require(entry.visible && entry.visible == entry.original && entry.visible->type == type,
                    "Unexpected chapter-three access log");
            bank.append(*entry.visible);
        }
    };
    checkRoute("127.0.0.1", {4});
    checkRoute("128.185.0.8", {2, 1, 3});
    require(encodeSessionRecord(observed, *t.shared.content) == encodeSessionRecord(expected, *t.shared.content),
            "Chapter-three narration changed game consequences beyond world activity and access logs");
}

void rewardViews(Tour &t, std::string_view checkpoint) {
    require(t.session.state()->account.logs.size() == 3 &&
                Test::catalogAccountLog(t.session.state()->account.logs, t.session.state()->account.logs.size() - 1).description.key == "org.example.mail:payment" &&
                t.session.state()->mail->pending.empty(),
            "Custom payment log or consumed submission did not survive");
    const auto capture = [&](std::string_view view) {
        if (const auto directory = std::getenv("HE_TUTORIAL_REWARD_CAPTURE")) {
            t.desktop.draw();
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
                SDL_RenderReadPixels(&t.renderer, nullptr), SDL_DestroySurface);
            check(bool(pixels));
            const auto path = fs::path(directory) / (std::string(checkpoint) + "-" + std::string(view) + ".bmp");
            check(SDL_SaveBMP(pixels.get(), utf8(path).c_str()));
        }
    };
    t.click("hud_finance");
    t.wait(1);
    require(t.button("finance_balance")->caption == "Balance : 925 credits" &&
                t.button("finance_account 0")->caption.ends_with("925c"),
            "Finance did not present the custom mission payment");
    capture("finance");
    t.click("hud_status");
    t.wait(50);
    require(t.button("status_uplinkrating")->caption == "GRADE 14 UPLINK AGENT\nRating: Novice",
            "Status did not present the custom mission rank");
    capture("status");
    t.click("hud_message 1");
    t.wait(50);
    require(t.button("email_subject")->caption == "Subject : Training submission accepted" &&
                t.button("email_body box")->caption.find("Thank you, Agent. Your training payment is ready.") !=
                    std::string::npos,
            "MailReader did not present the selected response catalog");
    capture("mail");
    t.click("email_close");
}

void run(SDL_Renderer &renderer, const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         const fs::path &examples, std::string_view variant, const fs::path &retail, std::string_view scenario) {
    const bool custom = scenario == "custom";
    const bool reward = scenario == "custom-reward";
    const auto home = root / (std::string(scenario) + "-profiles");
    fs::create_directory(home);
    std::vector<std::string> args{
        "test",       "--login",  std::string(variant), utf8(retail.empty() ? root : retail),
        utf8(data),   utf8(base), "--profiles",         utf8(home),
        "--fallback", utf8(font), "--locale",           scenario == "fallback" ? "fr" : "en"};
    if (custom) args.insert(args.end(), {"--pack", utf8(examples / "org.example.software-market")});
    if (reward) args.insert(args.end(), {"--pack", utf8(examples / "org.example.mail")});
    std::vector<char *> argv;
    for (auto &arg : args)
        argv.push_back(arg.data());
    auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
    std::optional<ContentSet> baseline;
    if (reward) baseline.emplace(ContentSet::load({base}, &shared->data));
    const auto &creation = baseline ? *baseline : *shared->content;
    OnboardingProfile profile{{"Agent", "hack-private-key"},
                              {3, true},
                              OnboardingProfile::Stage::GatewaySelected,
                              captureOnboardingIdentity(creation)};
    require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
            "Cannot create tutorial profile");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    auto initial = createSession(creation, profile,
                                 retail.empty() ? Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}
                                                : loadSessionMask(creation, *shared->resources, true),
                                 SessionRandom(12345));
    initial.companyWorld.emplace();
    initial = prepareInitializedComputers(creation, initial, [](std::string_view key) {
        require(key == "data/wordlist.txt", "Unexpected tutorial initialization resource");
        return std::vector<std::uint8_t>{'a', 'l', 'p', 'h', 'a', '\n'};
    }, true);
    initial.bootComplete = true;
    initial.speed = 1;
    shared->sessions->save(initial, creation);
    GameSession session;
    auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
    session.publish(opening, *shared->content);
    if (reward)
        require(session.state()->findHost("128.185.0.4")->targetable == false &&
                    session.state()->mail->uplinkScore == 1,
                "Selecting a new mail provider replaced saved native world facts");
    const auto original = files(home);
    std::cout << "Checking " << scenario << std::endl;
    {
        Desktop desktop(renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        Tour t{renderer, *shared, session, desktop};
        t.click("okbutton 0 0 127.0.0.1");
        t.wait(10);
        desktop.runTutorial(t.now);
        t.tutorial = session.tasks()->first("Tutorial");
        t.drop();
        desktopTour(t, scenario != "default");
        require(files(home) == original, "Chapter one wrote profile/session storage");
        t.click("tutorial_part2button 2 1");
        t.wait(1);
        t.expect("hack.welcome");
        t.next("hack.mission.open");
        t.click("hud_mission 0");
        t.expect("hack.mission.aim");
        t.next("hack.connection.test");
        if (scenario == "default") {
            t.connect("128.185.0.8");
            t.expect("hack.connection.wrong-site");
            t.next("hack.connection.disconnect");
            t.disconnect();
            t.expect("hack.connection.test");
        }
        t.connect("128.185.0.4");
        t.expect("hack.connection.verify");
        t.next("hack.connection.opening");
        t.userId();
        t.expect("hack.authentication.user-id");
        t.next("hack.authentication.hack");
        t.next("hack.software.disconnect");
        t.disconnect();
        t.expect("hack.software.internal");
        t.connect("128.185.0.8");
        t.expect("hack.internal.credentials");
        t.next("hack.internal.login");
        t.shop();
        t.expect("hack.internal.accepted");
        t.next("hack.internal.services");
        t.next("hack.internal.work");
        t.next("hack.software.upgrades");
        t.expect("hack.software.sales");
        t.next("hack.software.password");
        t.next("hack.software.buy-password");
        t.click("SWsale 22");
        t.click("swsales_accept");
        t.expect("hack.software.password-installed");
        require(session.state()->account.balance == (custom ? 2300 : 1500) && session.state()->account.logs.size() == 1,
                "Real Password Breaker purchase did not use selected prices");
        t.next("hack.connection.return");
        t.disconnect();
        t.connect("128.185.0.4");
        t.userId();
        t.expect("hack.software.run-menu");
        t.next("hack.software.open-menu");
        const bool retainedSoftware = bool(desktop.buttons().get("hud_swmenu 1"));
        if (!retainedSoftware) t.click("hud_software");
        t.expect("hack.software.launch-password");
        if (retainedSoftware) {
            t.click("hud_swmenu 4");
            require(!desktop.buttons().get("hud_software 0"),
                    "Previously empty Crackers category refreshed without reopening");
            t.click("hud_software");
            require(!desktop.buttons().get("hud_swmenu 1"), "Software menu did not close before refresh");
            t.click("hud_software");
        }
        auto breaker = t.launch("Password_Breaker", 4);
        t.expect("hack.software.password-running");
        t.drop();
        t.next("hack.password.target");
        t.target(breaker);
        t.expect("hack.trace.disconnected");
        require(!session.state()->connected &&
                    session.state()->findHost("128.185.0.4")->recentHacks == RecentHacks{1, 1, 0} &&
                    desktop.buttons().get("disconnectedscreen_click 0 127.0.0.1"),
                "Direct attempt did not produce the actual caught disconnect");
        t.click("disconnectedscreen_click 0 127.0.0.1");
        t.next("hack.trace.detected");
        t.next("hack.trace.test-exception");
        t.next("hack.hack.prepare");
        t.next("hack.trace.warning");
        t.next("hack.trace.shop");
        t.connect("128.185.0.8");
        t.shop();
        t.expect("hack.trace.select");
        t.next("hack.trace.versions");
        t.next("hack.trace.buy");
        t.click("SWsale 25");
        t.click("swsales_nextver");
        t.click("swsales_accept");
        t.expect("hack.trace.launch");
        require(session.state()->account.balance == (custom ? 2100 : 900) && session.state()->account.logs.size() == 2,
                "Real Trace Tracker v2 purchase did not use selected prices");
        const auto tracker = t.launch("Trace_Tracker", 3);
        t.expect("hack.trace.running");
        require(session.traceTracker(tracker), "Tracker does not own a real observer");
        t.drop();
        t.next("hack.route.prepare");
        t.next("hack.route.bounce");
        t.next("hack.route.disconnect");
        t.disconnect();
        t.expect("hack.route.map");
        t.click("worldmap_smallmap");
        t.expect("hack.route.explain");
        t.next("hack.route.internic");
        t.click("worldmap 458.615.48.651");
        t.expect("hack.route.public");
        if (scenario == "default") {
            t.click("worldmap_cancel");
            t.expect("hack.route.explain");
            t.next("hack.route.internic");
            t.click("worldmap 458.615.48.651");
            t.expect("hack.route.public");
        }
        t.click("worldmap 234.773.0.666");
        t.expect("hack.route.internal");
        t.click("worldmap 128.185.0.8");
        t.expect("hack.route.target");
        t.click("worldmap 128.185.0.4");
        t.expect("hack.route.ready");
        t.next("hack.route.connect");
        t.click("worldmap_connect");
        t.expect("hack.connection.bypass");
        require(session.state()->route == std::vector<std::string>{"127.0.0.1", "458.615.48.651", "234.773.0.666",
                                                                   "128.185.0.8", "128.185.0.4"},
                "Actual connection lost the prescribed three relays");
        require(!desktop.buttons().get("worldmap_close"), "Committed map connection did not return to compact map");
        t.userId();
        t.expect("hack.password.start");
        breaker = t.launch("Password_Breaker", 4);
        t.expect("hack.password.target-again");
        t.target(breaker);
        t.until([&] { return !session.passwordBreaker(breaker); }, "Bounced crack did not finish");
        require(session.state()->connected && !session.remotePrincipal(),
                "Bounced crack disconnected or granted access before Proceed");
        t.until(
            [&] {
                const auto code = desktop.buttons().get("useridscreen_code");
                return code && code->caption == "rosebud";
            },
            "Completed password did not finish its native field reveal", 10);
        require(session.state()->connected && !session.remotePrincipal() &&
                    t.button("useridscreen_code")->caption == "rosebud",
                "Bounced crack failed, disconnected or granted access before Proceed");
        t.click("useridscreen_proceed");
        t.expect("hack.authentication.success");
        t.next("hack.files.open");
        t.wait(10);
        t.click("menuscreentext 0 4 128.185.0.4");
        t.expect("hack.files.objective");
        t.next("hack.files.copier-start");
        const auto copier = t.launch("File_Copier", 1);
        t.expect("hack.files.target");
        t.click("fileserverscreen_file 0");
        t.expect("hack.files.copying");
        t.expect("hack.files.memory");
        require(
            session.fileCopier(copier)->phase == FileCopierPhase::Destination &&
                std::ranges::none_of(session.state()->gateway.files.entries(),
                                     [](const auto &file) { return file && file->data.title == "Uplink test data"; }),
            "Ready copier did not retain its unpublished Data");
        t.click("hud_memory");
        t.expect("hack.files.pickup");
        t.expect("hack.files.store");
        t.wait(5);
        require(t.lesson().ends_with("hack.files.store"), "Download alone satisfied committed-file observation");
        const auto &remoteFiles = session.state()->findHost("128.185.0.4")->files->entries();
        const auto dataFile = std::ranges::find_if(
            remoteFiles, [](const auto &file) { return file && file->data.title == "Uplink test data"; });
        require(dataFile != remoteFiles.end(), "Real test file is missing");
        const auto dataValue = (*dataFile)->data;
        const auto slot = session.state()->gateway.files.findPlacement(dataValue);
        require(slot && *slot < 48, "No visible placement for actual test Data");
        t.click("memory_block " + std::to_string(*slot));
        t.expect("hack.connection.leave");
        require(session.state()->gateway.files.atMemory(*slot)->data == dataValue,
                "Tutorial advanced without the actual committed gateway file");
        t.drop();
        t.disconnect();
        t.expect("hack.logs.cleanup");
        t.next("hack.logs.records");
        t.next("hack.logs.traces");
        t.next("hack.mission.reopen");
        t.click("hud_mission 0");
        t.expect("hack.mission.reply");
        t.click("mission_reply");
        t.expect("hack.mission.attach");
        t.wait(30);
        t.click("sendmail_file");
        t.wait(10);
        std::string row;
        for (unsigned i = 0; i < session.state()->gateway.files.entries().size(); ++i)
            if (const auto b = desktop.buttons().get("sendmail_file " + std::to_string(i));
                b && b->caption == dataValue.title)
                row = b->id();
        require(!row.empty(), "Actual copied Data is missing from attachment picker");
        t.click(row);
        t.expect("hack.mission.send");
        t.click("sendmail_send");
        require(session.state()->missions.size() == 1 && session.state()->mail->pending.size() == 1 &&
                    session.state()->mail->pending.front().draft.attachment == dataValue &&
                    session.state()->account.logs.size() == 2,
                "Send did not defer the actual owned attachment and mission result");
        t.expect("hack.mission.complete");
        t.until([&] { return session.state()->missions.empty(); }, "Deferred actual mission did not complete");
        require(session.state()->mail->pending.empty() &&
                    session.state()->account.balance == (custom   ? 2100
                                                         : reward ? 925
                                                                  : 900) &&
                    session.state()->account.logs.size() == 3 && session.state()->uplinkRating == (reward ? 3 : 2) &&
                    session.state()->messages.size() == (reward ? 2 : 3) &&
                    session.state()->mail->uplinkScore == (reward ? 6 : 2),
                "Selected mission payment, log, rank or narrative differs");
        if (reward) rewardViews(t, "live");
        t.next("hack.mission.payment");
        t.next("hack.mission.rating");
        t.next("hack.mission.future");
        t.next("hack.complete");
        t.click("tutorial_next 1");
        t.until([&] { return !session.tutorial(t.tutorial)->lesson; }, "Chapter did not return to menu");
        futureTour(t, scenario == "default");
        require(session.tasks()->first("Tutorial") == t.tutorial, "Chapter sequence replaced the Tutorial task");
        require(files(home) == original, "Tutorial performed an implicit storage write");
        desktop.storeState();
        session.save(*shared->sessions, *shared->content);
    }
    const auto saved = files(home);
    const auto expected = encodeSessionRecord(*session.state(), *shared->content);
    auto restored = prepareSession(*shared->sessions, *shared->content, profile, {});
    session.publish(restored, *shared->content);
    require(session.tasks()->snapshot().empty() && !session.security() && !session.remotePrincipal() &&
                encodeSessionRecord(*session.state(), *shared->content) == expected && files(home) == saved,
            "Restore lost committed consequences, resumed tasks or rewrote storage");
    Desktop replay(renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
    replay.start(0);
    replay.runTutorial(0);
    const auto tutorial = session.tasks()->first("Tutorial");
    require(session.tutorial(tutorial)->lesson->id.ends_with("desktop.welcome") && files(home) == saved,
            "Replay did not start fresh chapter one with saved consequences");
    if (reward) {
        Tour t{renderer, *shared, session, replay, 0, tutorial};
        t.click("okbutton 0 0 127.0.0.1");
        t.drop();
        t.wait(10);
        rewardViews(t, "restored");
        require(files(home) == saved, "Restored consequence views rewrote stored state");
    }
}
} // namespace

int main(int argc, char **argv) {
    try {
        std::string_view selected;
        if (argc >= 3 && std::string_view(argv[argc - 2]) == "--scenario") {
            selected = argv[argc - 1];
            argc -= 2;
        }
        constexpr std::array<std::string_view, 4> scenarios{"default", "custom", "fallback", "custom-reward"};
        require(selected.empty() || std::ranges::find(scenarios, selected) != scenarios.end(), "Unknown scenario");
        require(argc == 6 || argc == 8, "Expected root, ICU, base, font, examples "
                                        "and optional variant/resources and --scenario name");
        check(SDL_Init(SDL_INIT_VIDEO));
        struct Quit {
            ~Quit() { SDL_Quit(); }
        } quit;
        std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
            SDL_CreateWindow("Tutorial hack", 1024, 768, 0), SDL_DestroyWindow);
        check(bool(window));
        std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
            SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
        check(bool(renderer));
        check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
        for (const auto scenario : scenarios) {
            if (!selected.empty() && selected != scenario) continue;
            run(*renderer, argv[1], argv[2], argv[3], argv[4], argv[5], argc == 8 ? argv[6] : "macos",
                argc == 8 ? fs::path(argv[7]) : fs::path{}, scenario);
        }
        std::cout << "Three-chapter UI sequence, direct failure, bounced crack, "
                     "copy, Send, menu return and fresh restore passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
