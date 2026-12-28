// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "npc_trace_fixture.h"
#include "desktop_arrival_sounds.h"
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
constexpr auto relay = "trace-relay", target = Test::npcTraceTarget;
void require(bool value, std::string_view why) {
    if (!value) throw std::runtime_error(std::string(why));
}
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
std::string utf8(const fs::path &path) { const auto bytes = path.u8string(); return {bytes.begin(), bytes.end()}; }
Json stateValue(const GameSession &session, const ContentSet &content) {
    const auto bytes = encodeSessionRecord(*session.state(), content);
    return Json::parse(bytes.begin() + 8, bytes.end() - 4).at("state");
}
void write(const fs::path &path, const Json &value) {
    std::ofstream output(path); output << value.dump(2); require(bool(output), "Cannot write trace expectations");
}
struct Tour {
    SDL_Renderer &renderer;
    CatalogLoginData &shared;
    GameSession &session;
    Desktop desktop;
    std::uint32_t now = 0;
    std::string action;
    Tour(SDL_Renderer &r, CatalogLoginData &s, GameSession &game)
        : renderer(r), shared(s), session(game), desktop(r, s, game, *game.state(), 0, Desktop::Entry::Restored) {
        desktop.start(0); consumeDesktopArrivalSounds(desktop);
        if (desktop.buttons().get("okbutton 0 0 127.0.0.1")) click("okbutton 0 0 127.0.0.1");
    }
    std::shared_ptr<Button> button(std::string_view id) {
        auto result = desktop.buttons().get(id);
        if (!result) throw std::runtime_error("Missing trace control " + std::string(id) + ": " + desktop.takeError().value_or("none"));
        return result;
    }
    void click(std::string_view id) {
        action = id;
        const auto b = button(id);
        float x, y;
        check(SDL_RenderCoordinatesToWindow(&renderer, b->bounds.x + 2.f, b->bounds.y + 2.f, &x, &y));
        for (const auto type : {SDL_EVENT_MOUSE_MOTION, SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_EVENT_MOUSE_BUTTON_UP}) {
            SDL_Event event{}; event.type = type;
            if (type == SDL_EVENT_MOUSE_MOTION) {
                event.motion.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer)); event.motion.x = x; event.motion.y = y;
            } else {
                event.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer)); event.button.button = SDL_BUTTON_LEFT;
                event.button.x = x; event.button.y = y;
            }
            desktop.event(event, ++now); desktop.takeSoundCommands(); errors();
        }
    }
    void errors() {
        if (const auto error = desktop.takeError()) throw std::runtime_error(*error);
        require(!desktop.messages().visible(), "Trace journey opened a modal after " + action);
    }
    void frame(std::uint32_t elapsed = 101) {
        now += elapsed; session.updateClock(now); desktop.update(now); desktop.takeSoundCommands(); errors();
    }
    template<class F> void until(F done, std::string_view why, unsigned limit = 400) {
        for (unsigned i = 0; i < limit && !done(); ++i) frame();
        require(done(), why);
    }
    void wait(unsigned count = 12) { while (count--) frame(); }
    void text(std::string_view id, const char *value) {
        click(id);
        SDL_Event event{}; event.type = SDL_EVENT_TEXT_INPUT;
        event.text.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer)); event.text.text = value;
        desktop.event(event, ++now); errors();
    }
    void connect(std::string_view address, bool full) {
        require(!session.state()->connected, "Trace connection did not start at home");
        click("worldmap_smallmap"); wait();
        // Host selection still dispatches the real expanded-map callbacks. The
        // fixture's other hosts share coordinates, so hit testing is separate.
        for (const auto &hop : full ? std::vector<std::string>{Test::companyPublic, relay, std::string(address)}
                                    : std::vector<std::string>{Test::companyPublic, std::string(address)}) {
            desktop.buttons().activate("worldmap " + hop); desktop.update(++now); errors();
        }
        click("worldmap_connect");
        until([&] { return session.state()->connected && !desktop.buttons().get("dialler.number"); }, "Bounced connection did not finish");
        wait();
        require(session.state()->route == (full ? std::vector<std::string>{"127.0.0.1", Test::companyPublic, relay, std::string(address)}
                                               : std::vector<std::string>{"127.0.0.1", Test::companyPublic, std::string(address)}),
                "Expanded map did not retain the selected route");
        text("useridscreen_name", "admin"); text("useridscreen_code", "ordinary-private-key");
        require(button("useridscreen_name")->caption == "admin" && button("useridscreen_code")->caption == "ordinary-private-key",
                "Login input fixture did not capture the known credential");
        click("useridscreen_proceed"); wait();
        require(session.remotePrincipal() && session.security()->progress.tracing, "Native admin login did not grant access and start tracing");
    }
    void disconnect() {
        require(session.security() && session.security()->progress.tracing &&
                    session.security()->progress.cursor < std::int32_t(session.state()->route.size() - 1),
                "Journey failed to disconnect before the active trace completed");
        click("worldmap_connect");
        require(!session.state()->connected && !session.security() && !session.remotePrincipal(), "Disconnect retained live authority");
        click("disconnectedscreen_click 0 127.0.0.1"); wait();
    }
    TaskHandle deleter() {
        click("hud_software"); wait(6); click("hud_swmenu 3"); wait(5);
        std::string control;
        for (const auto &row : desktop.buttons().drawing())
            if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with("Log_Deleter")) control = row.button->id();
        require(!control.empty(), "Installed Log Deleter is missing from its menu"); click(control);
        auto task = session.tasks()->selected(); require(bool(task), "Log Deleter did not launch"); return task;
    }
    std::uint64_t next(WorldEventKind kind) const {
        const auto &events = session.state()->worldSchedule->events;
        const auto event = std::ranges::find_if(events, Test::matchesScheduledEvent(kind));
        require(event != events.end(), "Trace journey lost its scheduled event"); return event->sequence;
    }
    void due(WorldEventKind kind) {
        const auto sequence = next(kind);
        click("hud_speed 3");
        until([&] { return std::ranges::none_of(session.state()->worldSchedule->events,
            [&](const auto &event) { return event.sequence == sequence; }); }, "Scheduled trace boundary did not execute");
        click("hud_speed 1");
    }
};

SessionState fixture(const ContentSet &content, const OnboardingProfile &profile, bool compact) {
    auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594 * 315 * 4,255)}, SessionRandom(12345));
    Test::addNpcTraceWorld(state, 11); Test::attributeNpcTraceToPlayer(state);
    state.missions.clear(); state.missionBoard->offers.clear();
    for (auto &person : state.npcWorld->people) { person.missions.clear(); person.status = person.person == 9 ? 0 : 17; }
    for (auto &computer : state.companyWorld->computers) computer.logs.emplace();
    auto hop = Test::companyFacts().computers[1]; hop.address = relay; hop.name = "Trace relay"; hop.security.speed = 3600; hop.logs.emplace();
    auto host = *state.findHost(Test::companyPublic); host.address = relay; state.hosts.push_back(std::move(host));
    state.companyWorld->computers.push_back(std::move(hop));
    std::ranges::find(state.companyWorld->computers, target, &SessionComputer::address)->security.speed = 3600;
    state.links.push_back(relay); state.links.push_back(target); state.links.push_back(Test::companyPublic);
    for (auto &location : state.hosts) location.display = 2;
    require(state.gateway.files.insert({"Log_Deleter",2,1,0,0,compact ? 4.0f : 1.0f,3}).has_value(), "Cannot provision trace tool");
    state.worldSchedule = WorldSchedule{}; state.worldSchedule->missionDueEnabled = false;
    state.worldSchedule->insertPack(state.date + 28800, Test::basePackEvent("security-reset"));
    state.worldSchedule->insertPack(state.date + 57660, Test::basePackEvent("npc-dispatch"));
    state.loanInterestNext = state.date + 1000000;
    for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::MissionGeneration, WorldEventKind::OfferExpiry})
        state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent(worldEventKindName(kind)));
    state.generation = 0; state.bootComplete = true; state.speed = 1; state.validate(content); return state;
}

void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         const std::string &scenario, std::string_view mode, bool logging) {
    require(mode == "play" || mode == "first" || mode == "second", "Unknown trace journey mode");
    const bool custom = scenario.starts_with("custom"), compact = scenario.ends_with("v4");
    const bool uptake = scenario.starts_with("uptake");
    const bool caught = !custom && !compact && !uptake;
    const PersonId investigator = uptake ? 7 : 9;
    if (logging) Debug::configure({3, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Tracing)});
    check(SDL_Init(SDL_INIT_VIDEO)); struct Quit { ~Quit() { SDL_Quit(); } } quit;
    const auto home = root / (scenario + (mode == "play" ? "-profiles" : "-" + std::string(mode)));
    fs::create_directories(home);
    std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(home),"--fallback",utf8(font)};
    if (custom) args.insert(args.end(), {"--pack", utf8(root / "custom")});
    if (uptake)
        args.insert(args.end(), {"--pack", utf8(root / (mode == "second" ? "uptake-retired" : "uptake"))});
    std::vector<char *> argv; for (auto &arg : args) argv.push_back(arg.data());
    auto shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
    OnboardingProfile profile; GameSession session;
    if (mode == "play") {
        profile = {{"Agent","trace-journey-private-key"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(), "Cannot create tracing profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto captured = fixture(*shared->content, profile, compact);
        shared->sessions->save(captured, *shared->content);
    } else require(shared->onboarding->load("Agent", profile).succeeded(), "Cannot restore tracing profile");
    auto opening = prepareSession(*shared->sessions, *shared->content, profile, {}, {}, nullptr, shared->resources->reader());
    session.publish(opening, *shared->content);
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Tracing journey",1024,768,0),SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer); check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    Tour t{*renderer,*shared,session}; auto &state = *session.state();
    Json expected = Json::object();
    const auto results = root / (scenario + "-expected.json");
    if (mode != "play") std::ifstream(results) >> expected;
    const auto checkpoint = [&](const char *key) {
        t.desktop.storeState(); const auto value = stateValue(session, *shared->content);
        if (mode == "play") expected[key] = value;
        else if (value != expected.at(key)) {
            write(root / (scenario + "-mismatch.json"), Json{{"expected",expected.at(key)},{"actual",value}});
            throw std::runtime_error("Saved tracing continuation differs at " + std::string(key));
        }
    };
    const auto save = [&](const char *suffix) {
        t.desktop.storeState();
        session.save(*shared->sessions, *shared->content);
        fs::copy(home, root / (scenario + "-" + suffix), fs::copy_options::recursive);
    };
    if (mode == "play") {
        t.connect(target, true); t.disconnect();
        const auto incident = state.findComputer(target)->logs->entries().front().visible->date;
        require(state.findComputer(target)->logs->entries().front().visible->suspicious == 1,
                "Unfinished trace did not mark its connection evidence");
        t.until([&] { return state.date > incident + 20; }, "Cleanup did not leave the original incident window");
        t.connect(relay, false);
        t.click("menuscreentext 3 7 " + std::string(relay)); t.wait();
        t.click("menuscreentext 0 3 " + std::string(relay)); t.wait();
        const auto bank = *state.findComputer(relay)->logs;
        require(bank.entries().front().visible->type == 5 && bank.entries().front().visible->data[0] == target,
                "Route did not leave its original relay evidence");
        const auto task = t.deleter();
        // Rows display newest first; select the original physical slot zero.
        t.click("logscreen_log " + std::to_string(bank.entries().size() - 1));
        t.until([&] { return session.logDeleter(task) && session.logDeleter(task)->slot == -1; }, "Live Log Deleter did not complete");
        const auto &edited = *state.findComputer(relay)->logs;
        if (compact) require(edited.entries().size() + 1 == bank.entries().size(), "Version 4 did not remove the selected slot");
        else require(edited.entries().front().visible->type == -1 && edited.entries().front().original == bank.entries().front().original,
                     "Marker deletion did not retain the original routing evidence");
        t.wait(12);
        SDL_Event drop{}; drop.type = SDL_EVENT_MOUSE_BUTTON_UP;
        drop.button.windowID = SDL_GetWindowID(window.get()); drop.button.button = SDL_BUTTON_RIGHT;
        t.desktop.event(drop, ++t.now);
        t.click("logdeleter_close " + std::to_string(task.instance));
        require(!session.logDeleter(task), "Log Deleter close did not retire its completed task");
        t.disconnect();
        t.due(WorldEventKind::SecurityReset);
        require(state.findComputer(target)->logs->entries().front().visible->suspicious == 2 && state.missionBoard->offers.empty(),
                "First breach sweep did not defer investigation admission");
        save("first"); checkpoint("first");
    } else checkpoint(mode == "first" ? "first" : "second");
    if (mode != "second") {
        t.due(WorldEventKind::SecurityReset);
        require(state.missionBoard->offers.size() == 1 && state.missionBoard->offers.front().mission.type == 6 &&
                    state.missionBoard->offers.front().mission.target == target,
                "Live breach sweep did not create the expected investigation");
        checkpoint("admitted");
        t.due(WorldEventKind::NpcMissionDispatch);
        const auto &queue =
            std::ranges::find(state.npcWorld->people, investigator, &SessionNpcPerson::person)->missions;
        require(queue.size() == 1 && queue.front().type == 6 && queue.front().target == target && state.missionBoard->offers.empty(),
                "Live dispatch did not assign and schedule the investigation");
        if (uptake) {
            const auto &events = state.worldSchedule->events;
            const auto attempt =
                std::ranges::find_if(events, isNpcAttemptEvent);
            const auto next =
                std::ranges::find_if(events, Test::matchesScheduledEvent(WorldEventKind::NpcMissionDispatch));
            require(attempt != events.end() && next != events.end() &&
                        npcAttemptInvestigator(*attempt) == state.findPerson(investigator)->name &&
                        next->date - attempt->date == 7 * 3600 &&
                        std::ranges::find(state.npcWorld->people, PersonId(9), &SessionNpcPerson::person)
                            ->missions.empty(),
                    "Selected uptake lost its nondefault investigator or captured attempt date");
        }
        // Both branches perform the same explicit saves, so generation remains
        // part of the complete stored-state comparison.
        if (mode == "play") save("second");
        else { t.desktop.storeState(); session.save(*shared->sessions, *shared->content); }
        checkpoint("second");
    }
    t.due(WorldEventKind::NpcMissionAttempt);
    require(
        std::ranges::find(state.npcWorld->people, investigator, &SessionNpcPerson::person)->missions.empty(),
        "Attempt did not consume the actual assigned investigation");
    const auto &relayBank = *state.findComputer(relay)->logs;
    require((!compact && relayBank.entries().front().visible->type == 5) == caught, "Published recovery did not follow the selected policy");
    const auto notice = std::ranges::find_if(state.messages, [](const auto &message) {
        return message.subject.key == "hacker-elite:caught.warning.subject";
    });
    require((notice != state.messages.end()) == caught, "Passive attribution did not produce the selected warning outcome");
    checkpoint("attempt");
    const auto caughtCount = state.findHost(target)->recentHacks.recent;
    t.wait(12);
    require(state.findHost(target)->recentHacks.recent == caughtCount &&
                std::ranges::find(state.npcWorld->people, investigator, &SessionNpcPerson::person)
                    ->missions.empty(),
            "Completed investigation replayed on a later world update");
    checkpoint("settled");
    std::string subject;
    if (caught) {
        const auto index = std::ranges::find_if(state.messages, [](const auto &message) { return message.subject.key == "hacker-elite:caught.warning.subject"; }) - state.messages.begin();
        t.wait(15); t.click("hud_message " + std::to_string(index));
        const auto header = shared->content->catalogs().format("en", "hacker-elite:desktop.mail.subject",
            {{"value", formatSessionText(*shared->content, "en", state.messages[index].subject)}}).message.text;
        const auto body = formatSessionText(*shared->content, "en", state.messages[index].body);
        t.until([&] { return t.button("email_subject")->caption == header && t.button("email_body box")->caption == body; },
                "Accepted warning did not reach the unchanged mail UI");
        subject = t.button("email_subject")->caption;
    }
    t.desktop.draw(); check(SDL_RenderPresent(renderer.get())); checkpoint("final");
    if (mode == "play") write(results, expected);
    write(root / (scenario + "-" + std::string(mode) + ".json"), Json{{"state",stateValue(session,*shared->content)},{"subject",subject}});
    std::cout << scenario << ' ' << mode << " bounce/deletion/saved investigation/UI passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 7 && argc != 8) return 2;
        run(argv[1],argv[2],argv[3],argv[4],argv[5],argv[6],argc == 8 && std::string_view(argv[7]) == "--logging");
        return 0;
    } catch (const std::exception &error) { std::cerr << "Tracing journey: " << error.what() << '\n'; return 1; }
}
