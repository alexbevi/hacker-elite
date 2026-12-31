// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "game/npc_mission_dispatch.h"
#include "game/session_random.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "financial_world_fixture.h"
#include "npc_world_fixture.h"
#include "debug/log.h"
#include <atomic>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
using Json=nlohmann::json;
void require(bool value,const char *why) {if(!value)throw std::runtime_error(why);}
template<class F> void rejects(F action) {
    try {action();}
    catch(const std::exception &e) {
        require(std::string_view(e.what()).find("npc-dispatch-private-marker")==std::string_view::npos,"Private NPC failure escaped");return;
    }
    throw std::runtime_error("Expected NPC dispatch rejection");
}
void vectors(const ContentSet &content,const fs::path &root) {
    Json inputs;std::ifstream(root/"vectors.json")>>inputs;Json output=Json::array();
    for(const auto &input:inputs) {
        std::vector<NpcInvestigator> people;
        for(const auto &p:input.at("people")) people.push_back({p.at("name").get<std::string>(),p.at("targetable").get<bool>(),
            p.at("rating").is_null()?std::nullopt:std::optional(p.at("rating").get<std::int32_t>()),p.at("status").is_null()?std::nullopt:std::optional(p.at("status").get<std::int32_t>())});
        std::vector<NpcMissionOffer> offers;
        for(const auto &o:input.at("offers")) offers.push_back({o.at("id").get<std::uint32_t>(),o.at("date").get<std::uint32_t>(),
            o.at("type").get<std::uint32_t>(),o.at("difficulty").get<std::uint32_t>(),o.at("minimum").get<std::int32_t>(),
            o.value("hacker",std::string{}),o.at("priority").get<bool>()});
        NpcMissionDispatchRule rule(content);NpcInvestigatorChoice agent{-1,input.at("seed").get<std::uint32_t>()};
        try {agent=rule.chooseAgent(people,agent.randomSeed);}
        catch(...) {require(!rule.checkActive(),"Failed NPC selection retained its owner");output.push_back({{"error","agent"}});continue;}
        NpcMissionChoice mission{0,0,agent.randomSeed};
        if(agent.person>=0)try {
            const auto &p=people[agent.person];mission=rule.chooseMission(offers,p.name,*p.rating,input.at("now").get<std::uint32_t>(),
                input.at("notified").get<std::uint32_t>(),agent.randomSeed);
        }catch(...) {require(!rule.checkActive(),"Failed NPC assignment retained its owner");output.push_back({{"error","mission"}});continue;}
        require(rule.checkActive(),"Valid NPC selection retired its owner");
        output.push_back({{"person",agent.person},{"selected_seed",std::get<std::uint32_t>(agent.randomSeed.value())},{"mission",mission.mission},
            {"attempt",mission.attemptDate},{"seed",std::get<std::uint32_t>(mission.randomSeed.value())}});
    }
    std::cout<<output.dump()<<'\n';
}
void replacements(const IcuData &data,const fs::path &base,const fs::path &root) {
    const auto selected=[&](const char *name){return ContentSet::load({base,root/name},&data);};
    const std::vector<NpcInvestigator> people{{"Npc private actor",false,0,{}},{"Other",true,10,0}};
    const std::vector<NpcMissionOffer> offers{{42,100,6,7,7,"PLAYER",false},{43,100,1,2,0,"",false}};
    const auto custom=selected("custom");NpcMissionDispatchRule rule(custom);SessionRandom random(12345);random.draw(5,5);
    require(rule.chooseAgent(people,12345)==NpcInvestigatorChoice{0,12345}&&
        rule.chooseMission(offers,people[0].name,0,900000,800000,12345)==NpcMissionChoice{43,800017,random.state()}&&
        rule.nextDeadline(100,true)==117&&rule.nextDeadline(100)==117,"Custom NPC decisions fell back to native policy");
    const auto signedContent = selected("signed-rank");
    auto signedPeople = people;
    signedPeople.front().rating = INT32_MIN;
    NpcMissionDispatchRule signedRule(signedContent);
    require(signedRule.chooseAgent(signedPeople, 12345) == NpcInvestigatorChoice{1, 12345},
            "Selected investigator rule did not receive the captured signed rank");
    const auto fresh=selected("fresh");NpcMissionDispatchRule freshRule(fresh);
    for(unsigned i=0;i<3;++i)require(freshRule.chooseAgent(people,12345)==NpcInvestigatorChoice{0,12345}&&
        freshRule.chooseMission(offers,people[0].name,0,900000,800000,12345)==NpcMissionChoice{42,800001,12345}&&
        freshRule.nextDeadline(100)==101,"NPC exports retained a Lua heap between calls");
    for(const auto name:{"feature","retired-v2","schema","signature","extra-export"})
        rejects([&]{const auto content=selected(name);NpcMissionDispatchRule failed(content);});
    for(const auto name:{"module","agent-index","agent-return","agent-host","agent-status","agent-late","agent-budget"}) {
        const auto content=selected(name);NpcMissionDispatchRule failed(content);
        rejects([&]{failed.chooseAgent(people,12345);});require(!failed.checkActive(),"Invalid NPC selection retained its owner");
        rejects([&]{failed.nextDeadline(100);});
    }
    for(const auto name:{"mission-index","mission-date","mission-duplicate","mission-return","mission-host","mission-late","mission-budget","mission-missing-attempt","mission-early-attempt","mission-double-attempt"}) {
        const auto content=selected(name);NpcMissionDispatchRule failed(content);
        rejects([&]{failed.chooseMission(offers,people[0].name,0,900000,800000,12345);});
        require(!failed.checkActive(),"Invalid NPC assignment retained its owner");
    }
    for(const auto name:{"cadence-host","cadence-equal","cadence-overflow"}) {
        const auto content=selected(name);NpcMissionDispatchRule failed(content);rejects([&]{failed.nextDeadline(100);});
        require(!failed.checkActive(),"Invalid NPC cadence retained its owner");
    }
    const auto baseContent=ContentSet::load({base},&data);NpcMissionDispatchRule native(baseContent);
    require(native.nextDeadline(100,true)==100&&native.nextDeadline(100)==28900,"Native NPC deadlines differ");
    const std::vector<NpcInvestigator> unknown{{"Untargetable",false,{},{}},{"Known",true,1,0}};
    SessionRandom one(12345);one.draw(0,0);
    require(native.chooseAgent(unknown,12345)==NpcInvestigatorChoice{1,one.state()},
        "Untargetable unknown ratings became fabricated eligibility facts");
    const std::vector<NpcInvestigator> repeatedMailboxes{
        {"internal@Research.net", false, {}, 0, true}, {"Known", true, 1, 0},
        {"internal@Research.net", false, {}, 0, true}};
    require(native.chooseAgent(repeatedMailboxes, 12345) == NpcInvestigatorChoice{1, one.state()},
        "Repeated mailbox names changed the investigator choice");
    auto uncaptured=unknown;uncaptured[0].targetable=true;NpcMissionDispatchRule missing(baseContent);
    rejects([&]{missing.chooseAgent(uncaptured,12345);});require(!missing.checkActive(),"Unknown requested rank retained its owner");
    auto invalid=people;invalid[1].name=invalid[0].name;rejects([&]{native.chooseAgent(invalid,12345);});
    invalid=people;invalid[0].name=std::string(1,char(255));rejects([&]{native.chooseAgent(invalid,12345);});
    auto badOffers=offers;badOffers[1].id=42;rejects([&]{native.chooseMission(badOffers,"Npc",1,100,100,12345);});
    rejects([&]{native.chooseMission(offers,"Npc",-1,100,100,12345);});rejects([&]{native.chooseAgent(people,0);});
    require(native.checkActive(),"Caller errors retired a healthy dispatch owner");
    NpcMissionDispatchRule overflow(baseContent);rejects([&]{overflow.nextDeadline(UINT32_MAX);});require(!overflow.checkActive(),"Overflow retained cadence owner");
    auto cancellation=std::make_shared<std::atomic_bool>(false);NpcMissionDispatchRule cancelled(baseContent,cancellation);
    cancellation->store(true);rejects([&]{cancelled.chooseAgent(people,12345);});cancellation->store(false);
    rejects([&]{cancelled.chooseAgent(people,12345);});
}
auto disk(const fs::path &home) {
    std::map<fs::path,std::pair<std::string,fs::file_time_type>> result;
    for(const auto &entry:fs::directory_iterator(home))if(entry.is_regular_file()) {
        std::ifstream input(entry.path(),std::ios::binary);
        result.emplace(entry.path().filename(),std::pair{std::string(std::istreambuf_iterator<char>(input),{}),
            entry.last_write_time()});
    }
    return result;
}
void initialization(const IcuData &data,const fs::path &base,const fs::path &root) {
    const auto defaults=ContentSet::load({base},&data);
    const auto selected=[&](const char *name) {return ContentSet::load({base,root/name},&data);};
    NpcMissionDispatchRule native(defaults);
    for(unsigned count:{0u,1u,256u}) {
        SessionPopulation population;
        for(unsigned i=0;i<count;++i)population.people.push_back({i+1,"Person "+std::to_string(i),"","","",30,0,0,true,{}});
        population.nextPersonId=count+1;
        const auto initialized=native.initialize(population);
        require(initialized.playerStatus==0&&initialized.people.size()==count,"Native constructor status/cohort differ");
        for(unsigned i=0;i<count;++i)require(initialized.people[i]==SessionNpcPerson{i+1,0,{},{},{}},
            "Native preparation invented grants/queues or changed person order");
    }
    SessionPopulation population{10,{{7,"Saved owner é","","","",30,0,0,false,SessionAgentFacts{"Handle"}, {.uplink=14}},
        {9,"Other owner","","","",40,0,0,true,{}}},{}};
    const auto custom=selected("init-custom");NpcMissionDispatchRule customRule(custom);
    require(customRule.initialize(population)==SessionNpcWorld{INT32_MIN,{{7,7,{},{},{}},{9,-9,{},{},{}}}},
        "Selected status policy was replaced by native zero initialization");
    const auto fresh=selected("init-fresh");NpcMissionDispatchRule freshRule(fresh);
    for(unsigned i=0;i<3;++i)require(freshRule.initialize(population)==SessionNpcWorld{1,{{7,1,{},{},{}},{9,1,{},{},{}}}},
        "Status initialization retained a previous Lua heap");
    for(const auto key:{"module","init-no-player","init-no-person","init-duplicate","init-duplicate-person",
        "init-index","init-overflow","init-fraction","init-host","init-phase","init-late","init-budget","init-return"}) {
        const auto content=selected(key);NpcMissionDispatchRule failed(content);
        rejects([&]{failed.initialize(population);});require(!failed.checkActive(),"Failed initialization retained its owner");
        rejects([&]{failed.chooseAgent({},12345);});
    }
    rejects([&]{const auto content=selected("init-signature");NpcMissionDispatchRule failed(content);});
    auto malformed=population;malformed.people[1].id=7;
    rejects([&]{native.initialize(malformed);});require(native.checkActive(),"Invalid caller facts retired status owner");
    auto cancellation=std::make_shared<std::atomic_bool>(true);NpcMissionDispatchRule cancelled(defaults,cancellation);
    rejects([&]{cancelled.initialize(population);});require(!cancelled.checkActive(),"Cancelled status owner remained active");
    const OnboardingProfile profile{{"Agent","npc-dispatch-private-marker"},{3,true},
        OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(defaults)};
    auto state=createSession(defaults,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    const auto module=selected("module");
    require(prepareNpcWorld(module,state).sameWorld(state),"Unknown population became an empty NPC cohort");
    auto empty=state;empty.population.emplace();
    const auto preparedEmpty=prepareNpcWorld(defaults,empty);
    require(preparedEmpty.npcWorld==SessionNpcWorld{0,{}}&&
        prepareNpcWorld(module,preparedEmpty).sameWorld(preparedEmpty),"Known empty population was left unknown or refilled");
    Test::addFinancialWorld(state);
    const auto before=state;
    const auto prepared=prepareNpcWorld(defaults,state);
    require(!state.npcWorld&&prepared.npcWorld==SessionNpcWorld{0,{{7,0,{},{},{}},{9,0,{},{},{}}}},
        "Default preparation changed its source or failed to initialize missing status");
    auto stripped=prepared;stripped.npcWorld.reset();
    require(stripped.sameWorld(before),"Status preparation changed world/RNG/schedule facts");
    rejects([&]{prepareNpcWorld(module,state);});require(state.sameWorld(before),"Failed preparation changed accepted facts");
    state=prepared;Test::addNpcWorld(state);
    require(prepareNpcWorld(module,state).sameWorld(state),"Known statuses/grants/queues/events reran initialization");
}
void opening(const IcuData &data,const fs::path &base,const fs::path &root,const fs::path &home,bool restart) {
    const auto custom=ContentSet::load({base,root/"init-custom"},&data);
    const auto failed=ContentSet::load({base,root/"module"},&data);
    if(!restart) {
        fs::create_directory(home);
        OnboardingProfile profile{{"Agent","npc-dispatch-private-marker"},{3,true},
            OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(custom)};
        const OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded()&&profiles.complete(profile).succeeded(),"NPC profile setup failed");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        auto state=createSession(custom,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
        Test::addFinancialWorld(state);
        const auto factory=[&](ScriptCancellation) {return state;};
        const auto files=disk(home);
        GameSession session;
        auto pending=prepareSession(SessionStorage(home),custom,profile,factory);
        require(!state.npcWorld&&pending.state()->npcWorld==SessionNpcWorld{INT32_MIN,{{7,-7,{},{},{}},{9,-9,{},{},{}}}}&&
            !pending.state()->worldSchedule->events.empty()&&disk(home)==files,
            "Opening published status early or bypassed selected initialization");
        require(std::ranges::count_if(pending.state()->worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::NpcMissionDispatch))==1 &&
            std::ranges::none_of(pending.state()->worldSchedule->events,[](const auto &event){return isNpcAttemptEvent(event);}),
            "Opening did not initialize exactly one uptake phase without attempting a mission");
        fs::create_directory(home/"Agent.state0");rejects([&]{session.publish(pending,custom);});
        require(!session.state()&&pending.state()&&disk(home)==files,"Failed NPC publication consumed preparation");
        fs::remove(home/"Agent.state0");session.publish(pending,custom);
        session.state()->npcWorld.reset();
        std::erase_if(session.state()->worldSchedule->events,[](const auto &event){return isStatelessPackEvent(event, "hacker-elite", "npc-dispatch");});
        session.save(SessionStorage(home),custom);
        const auto legacyFiles=disk(home);
        const auto legacyRandom=session.state()->randomSeed;
        auto migrating=prepareSession(SessionStorage(home),custom,profile,{});
        require(migrating.state()->npcWorld==SessionNpcWorld{INT32_MIN,{{7,-7,{},{},{}},{9,-9,{},{},{}}}}&&
            migrating.state()->randomSeed==legacyRandom&&disk(home)==legacyFiles,
            "Restored missing NPC facts reran RNG, skipped selected migration or rewrote saved records");
        const auto &restoredQueue = migrating.state()->worldSchedule->events;
        const auto dispatch = std::ranges::find_if(restoredQueue, Test::matchesScheduledEvent(WorldEventKind::NpcMissionDispatch));
        require(dispatch != restoredQueue.end() && dispatch->date == migrating.state()->date + 17 &&
                    dispatch->sequence == session.state()->worldSchedule->nextSequence,
                "Missing NPC dispatch did not use the restored cadence or preserve insertion order");
        const auto seedOff = ContentSet::load({base, root / "seed-off"}, &data);
        const auto declined = prepareSession(SessionStorage(home), seedOff, profile, {});
        require(std::ranges::none_of(declined.state()->worldSchedule->events,
                    Test::matchesScheduledEvent(WorldEventKind::NpcMissionDispatch)) &&
                    declined.state()->worldSchedule == session.state()->worldSchedule &&
                    declined.state()->randomSeed == legacyRandom && disk(home) == legacyFiles,
                "Selected NPC opening rule did not decline seeding or changed the saved queue or RNG");
        session.publish(migrating,custom);
        require(disk(home)==legacyFiles,"Publishing restored NPC preparation wrote a save implicitly");
        std::erase_if(session.state()->worldSchedule->events,[](const auto &event){return isStatelessPackEvent(event, "hacker-elite", "npc-dispatch");});
        Test::addNpcWorld(*session.state());session.state()->npcWorld->people[0].status=-19;
        session.save(SessionStorage(home),custom);
    }
    OnboardingProfile profile;require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"Cannot reload NPC profile");
    const auto stored=SessionStorage(home).load(profile,failed);require(stored&&stored->state.npcWorld,"NPC saved facts absent");
    const auto files=disk(home);const auto npc=stored->state.npcWorld;const auto schedule=stored->state.worldSchedule;
    auto restored=prepareSession(SessionStorage(home),failed,profile,{});
    require(restored.state()->npcWorld==npc&&restored.state()->worldSchedule==schedule&&
        restored.state()->randomSeed==stored->state.randomSeed&&disk(home)==files,
        "Known NPC facts were regenerated, rebound or written during restored opening");
    const auto seedGuard = ContentSet::load({base, root / "seed-guard"}, &data);
    const auto guarded = prepareSession(SessionStorage(home), seedGuard, profile, {});
    require(guarded.state()->sameWorld(*restored.state()) && disk(home) == files,
            "Opening consulted seed eligibility for an existing NPC dispatch event");
    GameSession session;session.publish(restored,failed);
    require(session.state()->npcWorld==npc&&session.state()->npcWorld->people[0].status==-19&&disk(home)==files,
        "Restart lost captured statuses/grants/queues or retried a failed provider");
}
} // namespace
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        require(argc==4||argc==5,"Expected DATA BASE ROOT [--logging]");const IcuData data{fs::path(argv[1])};
        const auto content=ContentSet::load({fs::path(argv[2])},&data);
        const bool inspect=argc==5&&fs::path(argv[4])=="--inspect";
        if(inspect) {
            for(const auto folder:{"preparation","logged-preparation"})opening(data,argv[2],argv[3],fs::path(argv[3])/folder,true);
            return 0;
        }
        if(argc==5)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        initialization(data,argv[2],argv[3]);
        opening(data,argv[2],argv[3],fs::path(argv[3])/(argc==5?"logged-preparation":"preparation"),false);
        vectors(content,fs::path(argv[3]));replacements(data,argv[2],argv[3]);return 0;
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
