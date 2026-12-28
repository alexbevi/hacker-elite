// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "npc_trace_fixture.h"
#include "app/desktop.h"
#include "content/sha256.h"
#include "debug/log.h"
#include "game/npc_mission_attempt.h"
#include "game/mission_generation.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
constexpr PersonId actor=9;
std::string phase="setup";
void require(bool value,const char *why) {if(!value)throw std::runtime_error(why);}
auto &queue(auto &state) {return *std::ranges::find(state.npcWorld->people,actor,&SessionNpcPerson::person);}
auto &target(auto &state) {return *std::ranges::find(state.companyWorld->computers,Test::npcTraceTarget,&SessionComputer::address);}
auto bytes(const SessionState &state,const ContentSet &content) {return encodeSessionRecord(state,content);}
SessionState model(const ContentSet &content) {
    OnboardingProfile p{{"Agent","npc-shutdown-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    auto state=createSession(content,p,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addNpcTraceWorld(state,0);state.news.emplace();
    for(auto &computer:state.companyWorld->computers)computer.logs.emplace();
    for(auto &host:state.hosts)host.targetable=false;
    for(unsigned i=0;i<10;++i) {
        auto computer=target(state);computer.address="shutdown-relay-"+std::to_string(i);computer.name="Shutdown relay "+std::to_string(i);
        state.companyWorld->computers.push_back(computer);auto host=*state.findHost(Test::npcTraceTarget);host.address=computer.address;host.targetable=true;state.hosts.push_back(host);
    }
    auto &mission=queue(state).missions.front();mission.type=8;mission.traceHacker.reset();mission.data=Test::npcTraceTarget;
    mission.target=Test::companyPublic;mission.displayFile="Private display decoy";mission.links={Test::companyPublic};
    state.links.insert(state.links.begin(),Test::npcTraceTarget);
    state.worldSchedule.emplace();state.worldSchedule->missionDueEnabled=false;state.loanInterestNext=state.date+1000000;
    for(const auto kind:{WorldEventKind::MissionGeneration,WorldEventKind::SecurityReset,WorldEventKind::OfferExpiry,
            WorldEventKind::LoanInterest,WorldEventKind::NpcMissionDispatch})state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent(worldEventKindName(kind)));
    state.generation=1;state.randomSeed=12345;state.validate(content);return state;
}
struct Fixture {
    const ContentSet &content;fs::path home;GameSession game;
    std::shared_ptr<std::atomic_bool> cancellation=std::make_shared<std::atomic_bool>(false);
    Fixture(const ContentSet &selected,const Resources::Reader &reader,fs::path path,SessionState state)
        :content(selected),home(std::move(path)) {
        fs::create_directories(home);auto p=state.profile;p.stage=OnboardingProfile::Stage::GatewaySelected;OnboardingProfiles profiles(home);
        require(profiles.create(p).succeeded()&&profiles.complete(p).succeeded(),"Cannot prepare shutdown profile");
        state.generation=0;SessionStorage storage(home);storage.save(state,content);p.stage=OnboardingProfile::Stage::GatewayConnected;
        auto opening=prepareSession(storage,content,p,{},cancellation,nullptr,reader);game.publish(opening,content);game.state()->bootComplete=true;
    }
};
void due(GameSession &game) {
    auto &state=*game.state();state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("npc-attempt", state.findPerson(actor)->name));state.worldNextUpdate=0;
}
struct Options {bool already=false,retained=false,omitted=false,noRoute=false,connected=false,recovery=false,modem=false;};
void live(const ContentSet &content,const Resources::Reader &reader,const fs::path &home,Options options={}) {
    auto initial=model(content);if(options.already)target(initial).running=false;
    if(options.recovery) {
        target(initial).revelationVersion=0.0f;
        auto &host=*std::ranges::find(initial.hosts,Test::npcTraceTarget,&SessionHost::address);
        host.files=FileBank(20);host.files->format();
    }
    if (options.modem) {
        Test::addNpcTraceModem(initial);
        queue(initial).missions.front().data = Test::npcTraceModem;
    }
    Fixture f(content,reader,home,std::move(initial));auto &state=*f.game.state();
    if(options.connected) {
        auto connection=f.game.prepareConnection({"127.0.0.1",Test::npcTraceTarget},true,content);f.game.commitConnection(connection);
        const auto account=target(state).accounts().front();auto login=f.game.prepareAuthentication(account.name,account.password);
        require(login.has_value(),"Cannot authenticate connected shutdown target");f.game.commitAuthentication(*login);
        require(f.game.permitsRemote(RemoteOperation::ReadLogs),"Connected shutdown grant missing");
    }
    due(f.game);const auto before=bytes(state,content);const auto *person=state.findPerson(actor);const auto *computer=state.findComputer(Test::npcTraceTarget);
    const auto *host=state.findHost(Test::npcTraceTarget);const auto oldConnection=person->connection;
    auto command=f.game.prepareWorldUpdate();const auto expected=command.state();
    require(bytes(state,content)==before,"Shutdown preparation published effects");
    require(target(expected).running==options.omitted&&expected.findComputer(Test::companyPublic)->running,
        "Shutdown used display/generic target or ignored selected omission");
    require(queue(expected).missions.size()==unsigned(options.retained),"Shutdown ignored selected head retention");
    require(expected.missions==state.missions&&expected.mail==state.mail&&expected.financial==state.financial&&expected.account==state.account&&
        expected.news==state.news&&expected.missionBoard==state.missionBoard&&expected.findPerson(actor)->ratings==person->ratings,
        "Shutdown invented a reward, investigation, news or balance consequence");
    require(expected.connected==state.connected&&expected.route==state.route,"NPC shutdown disconnected the Player");
    require(expected.findPerson(actor)->connection==(options.noRoute?oldConnection:std::optional(SessionActorConnection{0,0,{person->localHost}})),
        "Shutdown omitted or forced connection setup");
    if(options.noRoute)require(target(expected).logs==target(state).logs&&expected.randomSeed==state.randomSeed,"Shutdown without a route wrote evidence or drew RNG");
    else {
        const auto address = options.modem ? Test::npcTraceModem : Test::npcTraceTarget;
        const auto connection=prepareNpcConnection(content,state,actor,address);
        if (options.modem) {
            require(queue(state).missions.front().data == address, "Opening lost the saved modem objective");
            const auto &route = connection.observation.route;
            require(route.size() > 2 && route.back() == address, "NPC dialled the owning computer address");
            const auto &relay = *expected.findComputer(route[route.size() - 2]);
            require(std::ranges::any_of(relay.logs->entries(), [&](const auto &pair) {
                return pair.original && pair.original->owner == person->name &&
                    pair.original->type == 5 && pair.original->data[0] == address;
            }), "Relay evidence lost the literal modem number");
            for (const int kind : {2, 3}) {
                require(std::ranges::any_of(target(expected).logs->entries(), [&](const auto &pair) {
                    return pair.original && pair.original->owner == person->name &&
                        pair.original->type == kind && pair.original->source == relay.address;
                }), "Modem connection evidence missed the owning computer");
            }
        }
        require(expected.randomSeed==connection.state.randomSeed&&target(expected).logs==target(connection.state).logs,
            "Shutdown added consequence RNG or lost its actual bounce evidence");
    }
    auto stale=f.game.prepareWorldUpdate();target(state).running=!target(state).running;bool rejected=false;
    try{f.game.commitSecurity(stale);}catch(...){rejected=true;}target(state).running=!target(state).running;
    require(rejected,"Stale running state was accepted");f.game.commitSecurity(command);
    require(state.sameWorld(expected)&&state.findComputer(Test::npcTraceTarget)==computer&&state.findPerson(actor)==person&&state.findHost(Test::npcTraceTarget)==host,
        "Shutdown lost publication effects or moved borrowed owners");
    if(options.connected)require(f.game.permitsRemote(RemoteOperation::ReadLogs),"Running-only publication revoked the existing Player grant");
    auto connection=f.game.prepareConnection({"127.0.0.1",Test::npcTraceTarget},true,content);
    require(connection.outcome()==(options.omitted?ConnectionOutcome::Allowed:ConnectionOutcome::Offline),"Authentication retained the pre-shutdown running flag");
    if(options.recovery) {
        const auto route=state.route;
        auto recovery=f.game.prepareSecurityReset();f.game.commitSecurity(recovery);
        require(target(state).running&&state.news->front().type==6&&state.connected&&state.route==route&&
            f.game.permitsRemote(RemoteOperation::ReadLogs),"Offline recovery lost the connected Player or its valid grant");
    }
    const SessionStorage storage(home);
    f.game.save(storage,content);
    if (options.modem) {
        const auto saved = storage.load(state.profile, content);
        require(saved && saved->state.sameWorld(state), "Reopening changed modem shutdown or bounce evidence");
    }
    const auto saved=bytes(state,content);std::cout<<ContentDetail::sha256(std::string(saved.begin(),saved.end()))<<'\n';
}
void generatedUptake(const ContentSet &content, const Resources::Reader &reader, const fs::path &home) {
    constexpr auto uptake = WorldEventKind::NpcMissionDispatch;
    constexpr auto attempt = WorldEventKind::NpcMissionAttempt;
    auto initial = model(content);
    for (auto &owner : initial.npcWorld->people) {
        owner.missions.clear();
        owner.status = 0;
    }
    for (auto &person : initial.population->people)
        person.targetable = person.id == actor;
    initial.findPerson(actor)->ratings.uplink = 30;
    initial.missionBoard->offers.clear();
    target(initial).security.type = 4;
    auto &targetHost = *std::ranges::find(initial.hosts, Test::npcTraceTarget, &SessionHost::address);
    targetHost.targetable = true;
    initial.uplinkRating = 10;
    initial.randomSeed = 4;

    auto offered = MissionGeneration(content).generate(initial);
    require(offered.missionBoard->offers.size() == 1, "Generation did not produce one shutdown offer");
    const auto offer = offered.missionBoard->offers.front();
    require(offer.mission.id == initial.missionBoard->nextMissionId && offer.mission.type == 8 &&
                offer.mission.data == Test::npcTraceTarget && !offer.mission.npcPriority,
            "Generated shutdown offer changed the target, identity or priority");

    const auto due = offer.date + 7 * 86400;
    Fixture fixture(content, reader, home, std::move(offered));
    auto &game = fixture.game;
    auto &schedule = *game.state()->worldSchedule;
    std::erase_if(schedule.events, [](const auto &event) { return Test::matchesScheduledEvent(uptake)(event); });
    const auto deferred = due + 1000000;
    for (auto &event : schedule.events) event.date = deferred;
    std::ranges::sort(schedule.events, {}, &WorldEvent::sequence);
    schedule.insertPack(due - 1, Test::basePackEvent(worldEventKindName(uptake)));
    schedule.insertPack(due, Test::basePackEvent(worldEventKindName(uptake)));
    game.state()->loanInterestNext = deferred;
    const SessionStorage storage(home);
    const auto reopen = [&] {
        auto &live = *game.state();
        game.save(storage, content);
        auto opening = prepareSession(storage, content, live.profile, {}, {}, nullptr, reader);
        require(opening.state()->sameWorld(live), "The generated shutdown checkpoint changed on reopen");
        game.publish(opening, content);
    };
    const auto sweepAt = [&](std::uint32_t date) {
        auto &live = *game.state();
        live.date = date;
        live.worldNextUpdate = date - 1;
        auto update = game.prepareWorldUpdate();
        game.commitSecurity(update);
    };

    reopen();
    const auto beforeCutoff = game.state()->randomSeed;
    sweepAt(due);
    require(game.state()->missionBoard->offers == std::vector{offer} && queue(*game.state()).missions.empty() &&
                Test::firstScheduledDeadline(*game.state()->worldSchedule, uptake) == due && game.state()->randomSeed != beforeCutoff,
            "The NPC callback did not leave the offer on the board at exactly seven days");
    sweepAt(due + 1);
    const auto &assigned = *game.state();
    const auto event = std::ranges::find_if(assigned.worldSchedule->events, isNpcAttemptEvent);
    require(assigned.missionBoard->offers.empty() && queue(assigned).missions == std::vector{offer.mission} &&
                event != assigned.worldSchedule->events.end() && npcAttemptInvestigator(*event) == assigned.findPerson(actor)->name &&
                event->date > due && target(assigned).running,
            "Generated offer lost its identity or named attempt during uptake");
    const auto attemptDate = event->date;

    reopen();
    sweepAt(attemptDate);
    require(queue(*game.state()).missions == std::vector{offer.mission} && target(*game.state()).running,
            "The reopened shutdown attempt ran at its exact deadline");
    const auto before = *game.state();
    sweepAt(attemptDate + 1);
    const auto &after = *game.state();
    require(!target(after).running && queue(after).missions.empty() &&
                !Test::firstScheduledDeadline(*after.worldSchedule, attempt) && after.financial == before.financial &&
                after.account == before.account && after.missions == before.missions && after.news == before.news,
            "Generated shutdown lost its target or created an unrelated consequence");
    reopen();
}
void failures(const IcuData &icu,const fs::path &base,const fs::path &root,const Resources::Reader &reader) {
    for(const auto name:{"late","double","module","wrong-kind","connection-late"}) {
        phase=name;const auto content=ContentSet::load({base,root/name},&icu);auto state=model(content);
        if(std::string_view(name)=="wrong-kind") {auto &mission=queue(state).missions.front();mission.type=6;mission.target=Test::npcTraceTarget;mission.links={Test::npcTraceTarget};
            mission.data.clear();mission.displayFile.clear();mission.traceHacker=state.findPerson(7)->name;}
        Fixture f(content,reader,root/(std::string(name)+"-failed"),std::move(state));due(f.game);const auto before=bytes(*f.game.state(),content);bool failed=false;
        try{(void)f.game.prepareWorldUpdate();}catch(const std::exception &error) {
            require(std::string(error.what()).find("npc-shutdown-private")==std::string::npos,"Private shutdown error escaped");failed=true;
        }
        require(failed&&bytes(*f.game.state(),content)==before,"Failed shutdown published offline state, evidence, head removal or RNG");
    }
    const auto content=ContentSet::load({base},&icu);Fixture f(content,reader,root/"cancelled",model(content));due(f.game);
    const auto before=bytes(*f.game.state(),content);{auto dropped=f.game.prepareWorldUpdate();}
    require(bytes(*f.game.state(),content)==before,"Dropped shutdown published effects");
    auto command=f.game.prepareWorldUpdate();f.cancellation->store(true);bool failed=false;try{f.game.commitSecurity(command);}catch(...){failed=true;}
    require(failed&&bytes(*f.game.state(),content)==before,"Cancelled shutdown published effects");
}
void recurring(const IcuData &icu,const fs::path &base,const fs::path &root,const Resources::Reader &reader,bool restart) {
    for(const auto name:{"default","omitted"}) {
        const auto content=std::string_view(name)=="default"?ContentSet::load({base},&icu):ContentSet::load({base,root/name},&icu);
        const auto step=[&](GameSession &game,const fs::path &home) {
            auto &state=*game.state();auto event=std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::NpcMissionDispatch));
            require(event!=state.worldSchedule->events.end(),"Missing recurring uptake");state.date=event->date+3;state.worldNextUpdate=0;
            auto uptake=game.prepareWorldUpdate();game.commitSecurity(uptake);event=std::ranges::find_if(state.worldSchedule->events, isNpcAttemptEvent);
            require(event!=state.worldSchedule->events.end(),"Uptake omitted shutdown attempt");state.date=event->date+3;state.worldNextUpdate=0;
            auto attempt=game.prepareWorldUpdate();game.commitSecurity(attempt);game.save(SessionStorage(home),content);
        };
        const auto expected=root/(std::string(name)+"-continuous.bin");
        if(!restart)for(const auto mode:{"continuous","restarted"}) {
            auto state=model(content);auto mission=queue(state).missions.front();queue(state).missions.clear();state.missionBoard->offers.clear();
            for(auto &person:state.population->people)person.targetable=person.id==actor;
            queue(state).status=0;
            for(unsigned i=0;i<3;++i) {mission.id=state.missionBoard->nextMissionId++;mission.npcPriority=true;state.missionBoard->offers.push_back({mission,state.date,mission.details,0,-1});}
            std::erase_if(state.worldSchedule->events,[](const auto &event){return isStatelessPackEvent(event, "hacker-elite", "npc-dispatch");});state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("npc-dispatch"));
            Fixture f(content,reader,root/(std::string(name)+"-"+mode),std::move(state));step(f.game,f.home);
            if(std::string_view(mode)=="continuous") {step(f.game,f.home);step(f.game,f.home);const auto saved=bytes(*f.game.state(),content);
                std::ofstream out(expected,std::ios::binary);out.write(reinterpret_cast<const char*>(saved.data()),saved.size());}
        }else {
            const auto home=root/(std::string(name)+"-restarted");OnboardingProfile p;require(OnboardingProfiles(home).load("Agent",p).succeeded(),"Recurring shutdown profile missing");
            auto opening=prepareSession(SessionStorage(home),content,p,{}, {},nullptr,reader);GameSession game;game.publish(opening,content);step(game,home);step(game,home);
            require(bytes(*game.state(),content)==Detail::readFile(expected,16*1024*1024),"Restart changed shutdown state, logs, RNG, queues or schedule");
        }
    }
}
void recovery(const IcuData &icu,const fs::path &base,const fs::path &root,const Resources::Reader &reader,bool restart) {
    for(const auto name:{"default","custom"}) {
        const bool custom=std::string_view(name)=="custom";
        const auto content=custom?ContentSet::load({base,root/"recovery-news"},&icu):ContentSet::load({base},&icu);
        const auto stem=std::string("recovery-")+name;
        const auto recover=[&](GameSession &game,const fs::path &home) {
            auto &state=*game.state();const auto event=std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::SecurityReset));
            require(event!=state.worldSchedule->events.end(),"Recovery cadence missing");state.date=event->date+1;state.worldNextUpdate=state.date-2;
            auto change=game.prepareWorldUpdate();game.commitSecurity(change);game.save(SessionStorage(home),content);
        };
        const auto write=[&](std::string_view suffix,const SessionState &state) {
            const auto data=bytes(state,content);std::ofstream out(root/(stem+std::string(suffix)),std::ios::binary);
            out.write(reinterpret_cast<const char*>(data.data()),data.size());
        };
        if(!restart)for(const auto mode:{"continuous","restarted"}) {
            auto state=model(content);target(state).revelationVersion=0.0f;
            auto &host=*std::ranges::find(state.hosts,Test::npcTraceTarget,&SessionHost::address);
            host.files=FileBank(20);host.files->format();require(host.files->insert({"retained",1,2}).has_value(),"Cannot prepare recovery data");
            Fixture f(content,reader,root/(stem+"-"+mode),std::move(state));due(f.game);
            auto attempt=f.game.prepareWorldUpdate();f.game.commitSecurity(attempt);
            require(!target(*f.game.state()).running&&f.game.state()->news->empty(),"NPC attempt did not earn a pending offline recovery");
            auto &events=f.game.state()->worldSchedule->events;
            std::erase_if(events,[](const auto &e){return isStatelessPackEvent(e, "hacker-elite", "security-reset");});
            f.game.state()->worldSchedule->insertPack(f.game.state()->date+5, Test::basePackEvent("security-reset"));
            f.game.save(SessionStorage(f.home),content);
            if(std::string_view(mode)=="continuous") {
                recover(f.game,f.home);require(target(*f.game.state()).running&&f.game.state()->news->front().type==(custom?5:6),
                    "Selected recurring recovery did not restore the NPC target or change news outcome");
                require(!f.game.state()->findHost(Test::npcTraceTarget)->files->formatted(),"Recurring recovery kept the deletion flag");
                write("-online.bin",*f.game.state());recover(f.game,f.home);write("-continued.bin",*f.game.state());
            }
        }else {
            const auto home=root/(stem+"-restarted");OnboardingProfile p;
            require(OnboardingProfiles(home).load("Agent",p).succeeded(),"Offline recovery profile missing");
            auto opening=prepareSession(SessionStorage(home),content,p,{}, {},nullptr,reader);GameSession game;game.publish(opening,content);
            require(!target(*game.state()).running&&game.state()->news->empty(),"Saved opening replayed offline recovery");
            recover(game,home);require(bytes(*game.state(),content)==Detail::readFile(root/(stem+"-online.bin"),16*1024*1024),
                "First saved recovery differs from uninterrupted news, running state, RNG or queue");
            recover(game,home);require(bytes(*game.state(),content)==Detail::readFile(root/(stem+"-continued.bin"),16*1024*1024),
                "Second saved reset differs from uninterrupted world or RNG");
        }
    }
}
struct UiOptions {bool custom=false,recovered=false;};
void ui(const fs::path &data,const fs::path &base,const fs::path &root,const fs::path &font,UiOptions options) {
    const auto custom=options.custom,recovered=options.recovered;
    require(SDL_Init(SDL_INIT_VIDEO),"Cannot initialize shutdown UI");struct Quit{~Quit(){SDL_Quit();}}quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Shutdown",1024,768,SDL_WINDOW_HIDDEN),SDL_DestroyWindow);
    require(bool(window),"Cannot create shutdown window");std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
    require(bool(renderer),"Cannot create shutdown renderer");
    const auto home=root/(recovered?(custom?"recovery-custom-restarted":"recovery-default-restarted"):(custom?"omitted-restarted":"default-restarted"));
    std::vector<std::string> args{"test","--login","macos",(root/"ui").string(),data.string(),base.string(),"--profiles",home.string(),"--fallback",font.string()};
    std::vector<char*> argv;for(auto &arg:args)argv.push_back(arg.data());auto shared=loadCatalogLogin(argv.size(),argv.data(),1);
    if(custom)shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/(recovered?"recovery-news":"omitted")},&shared->data));
    OnboardingProfile p;require(shared->onboarding->load("Agent",p).succeeded(),"Saved UI shutdown profile missing");
    auto opening=prepareSession(*shared->sessions,*shared->content,p,{}, {},nullptr,shared->resources->reader());GameSession game;game.publish(opening,*shared->content);
    game.state()->speed=0;
    Desktop desktop(*renderer,*shared,game,*game.state(),0,Desktop::Entry::Restored);desktop.start(0);
    const auto click=[&](std::string_view id,unsigned now) {
        const auto button=desktop.buttons().get(id);require(bool(button),"Shutdown UI control missing");SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;
        require(SDL_RenderCoordinatesToWindow(renderer.get(),button->bounds.x+1.f,button->bounds.y+1.f,&event.button.x,&event.button.y),"Cannot map shutdown pointer");desktop.event(event,now);
    };
    game.state()->speed=1;click("okbutton 0 0 127.0.0.1",1);desktop.update(1000);click("linksscreen_link 0",1001);
    for(unsigned i=0;i<50;++i)desktop.update(1200+i*110);
    desktop.update(12000);require(!desktop.takeError(),"Shutdown connection view failed");
    require(game.state()->connected==(custom||recovered),"Saved shutdown/recovery did not change live connection outcome");
    if(recovered) require(desktop.buttons().get("useridscreen_name")&&desktop.buttons().get("useridscreen_code"),"Recovered computer did not open the live UserID view");
    if(!custom&&!recovered) {
        const auto message=desktop.buttons().get("messagescreen_message");require(bool(message),"Offline page missing");
        const auto expected=shared->content->catalogs().lookup("en","hacker-elite:desktop.gateway.connection.offline.body").message.text;
        require(message->caption==expected,"Existing offline page did not display the saved shutdown outcome");
    }
    desktop.draw();require(SDL_RenderPresent(renderer.get()),"Cannot render shutdown result");
}
}
int main(int argc,char **argv) {
    try {
        if(argc!=6&&argc!=7)return 2;const fs::path data=argv[1],base=argv[2],root=argv[3],font=argv[5];const std::string mode=argv[4];
        if(mode=="recovery-ui"||mode=="custom-recovery-ui") {ui(data,base,root,font,{.custom=mode=="custom-recovery-ui",.recovered=true});return 0;}
        if(mode=="ui"||mode=="custom-ui") {ui(data,base,root,font,{.custom=mode=="custom-ui"});return 0;}
        const IcuData icu{data};Resources resources;resources.load(root/"dataset",ResourceVariant::MacOS);const auto reader=resources.reader();
        if(mode=="generated-uptake") {phase=mode;generatedUptake(ContentSet::load({base},&icu),reader,root/mode);return 0;}
        if (mode == "modem") {
            phase = mode;
            live(ContentSet::load({base}, &icu), reader, root / "modem", {.modem = true});
            live(ContentSet::load({base, root / "modem-bank"}, &icu), reader, root / "modem-custom", {.modem = true});
            return 0;
        }
        if(mode=="recovery-connected") {const auto content=ContentSet::load({base},&icu);live(content,reader,root/"recovery-connected",{.connected=true,.recovery=true});return 0;}
        if(mode=="recovery"||mode=="recovery-restart") {recovery(icu,base,root,reader,mode=="recovery-restart");return 0;}
        if(mode=="recurring"||mode=="restart") {recurring(icu,base,root,reader,mode=="restart");return 0;}
        if(mode=="inspect") {
            const auto content=ContentSet::load({base,root/"late"},&icu);
            for(const auto run:{"on","off"})for(const auto name:{"stopped","already","retained","omitted","no-route","connected"}) {
                const auto home=root/run/name;OnboardingProfile p;require(OnboardingProfiles(home).load("Agent",p).succeeded(),"Saved shutdown inspection profile missing");
                SessionStorage storage(home);auto saved=storage.load(p,content);auto opening=prepareSession(storage,content,p,{}, {},nullptr,reader);GameSession game;game.publish(opening,content);
                require(saved.has_value(),"Saved shutdown inspection state missing");
                auto expected=saved->state;expected.connected=false;expected.route={"127.0.0.1"};
                require(game.state()->sameWorld(expected),"Changed attempt provider replayed shutdown");
            }
            return 0;
        }
        if(argc==7)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        const auto content=ContentSet::load({base},&icu);const auto selected=[&](const char *name){return ContentSet::load({base,root/name},&icu);};
        phase="stopped";live(content,reader,root/mode/phase);phase="already";live(content,reader,root/mode/phase,{.already=true});
        phase="retained";live(selected("retained"),reader,root/mode/phase,{.retained=true});phase="omitted";live(selected("omitted"),reader,root/mode/phase,{.omitted=true});
        phase="no-route";live(selected("no-route"),reader,root/mode/phase,{.noRoute=true});phase="connected";live(content,reader,root/mode/phase,{.connected=true});
        if(argc==6)failures(icu,base,root,reader);return 0;
    }catch(const std::exception &error){std::cerr<<phase<<": "<<error.what()<<'\n';return 1;}
}
