// SPDX-License-Identifier: GPL-3.0-or-later
#include "administrator_world_fixture.h"
#include "game/npc_mission_attempt.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include "content/sha256.h"
#include <algorithm>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
constexpr auto target="trace-target";
void require(bool value,const char *why) {if(!value)throw std::runtime_error(why);}
template<class F> void rejects(F action) {
    try {action();} catch(const std::exception &error) {
        require(std::string_view(error.what()).find("npc-attempt-private")==std::string_view::npos,"Private attempt text escaped");return;
    }
    throw std::runtime_error("Expected NPC attempt rejection");
}
OnboardingProfile profile(const ContentSet &content) {
    return {{"Agent","npc-attempt-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
}
SessionState fixture(const ContentSet &content,int action=31,bool mailbox=false,int status=0) {
    auto state=createSession(content,profile(content),{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addAdministratorWorld(state);
    for(auto &company:state.companyWorld->companies)company.administrator="";
    for(auto &computer:state.companyWorld->computers) {
        computer.logs.emplace();if(computer.address=="criminal")computer.cypherDifficulty=300;
    }
    for(auto &person:state.population->people) {person.ratings={3,4,10,6,10};person.incomingMail.emplace();}
    auto &investigator=state.population->people[1];investigator.ratings={9,0,10,100,0};investigator.agent=SessionAgentFacts{"Investigator"};
    auto &box=state.actorWorld->mailboxes[0];box.localHost="academic";box.status=status;box.ratings={3,4,10,6,10};box.incomingMail.emplace();
    state.npcWorld->playerStatus=0;state.npcWorld->people[0].status=status;state.npcWorld->people[1].status=17;
    auto comp=Test::companyFacts().computers[1];comp.address=target;comp.name="Trace target";comp.security.action=action;comp.logs.emplace();
    state.companyWorld->computers.push_back(std::move(comp));
    auto host=*state.findHost(Test::companyPublic);host.address=target;state.hosts.push_back(std::move(host));
    const auto origin=mailbox?"academic":Test::companyPublic;
    const auto suspect=state.population->people[0].name;
    AccessLog entry{state.date-60,origin,suspect,2,1,{}};
    state.companyWorld->computers.back().logs->append(entry);
    auto &source=*std::ranges::find(state.companyWorld->computers,origin,&SessionComputer::address);
    AccessLog local{state.date-60,"LOCAL",suspect,4,0,{std::string(target),{},{}}};source.logs->append(local);
    const SessionActorConnection connection{1,0,{origin,target}};
    state.population->people[0].connection=connection;box.connection=connection;
    auto &criminal=*std::ranges::find(state.companyWorld->computers,"criminal",&SessionComputer::address);
    for(const auto &name:{suspect,state.companyWorld->companies[0].mailbox})
        criminal.records.append({{"Name",name},{"Convictions","None"}});
    auto mission=state.missions.front();mission.id=state.missionBoard->nextMissionId++;mission.type=6;
    mission.target=target;mission.links={target};mission.data.clear();mission.displayFile.clear();mission.traceHacker=suspect;
    state.npcWorld->people[1].missions.push_back(std::move(mission));
    state.worldSchedule.emplace();state.worldSchedule->missionDueEnabled=false;
    state.loanInterestNext=state.date+100000;state.worldSchedule->insert(WorldEventKind::LoanInterest,*state.loanInterestNext);
    state.gateway.instanceId=17;state.worldNextUpdate=0;state.bootComplete=true;state.speed=1;state.validate(content);return state;
}
SecurityResetSource source(const Resources::Reader &reader) {return [reader](std::string_view key){return reader.read(key);};}
struct ReadyAttempt { SessionState state; NpcAttemptObservation observation; };
ReadyAttempt prepare(const ContentSet &content,const SessionState &before,std::string_view investigator,
        const SecurityResetSource &reader={}) {
    auto detached=before;auto schedule=std::move(*detached.worldSchedule);detached.worldSchedule.reset();
    auto result=prepareNpcMissionAttempt(content,detached,schedule,investigator,reader);
    result.state.worldSchedule=std::move(result.schedule);result.state.validate(content);
    return {std::move(result.state),std::move(result.observation)};
}
void privateChecks(const ContentSet &content,const Resources::Reader &reader) {
    for(int action=0;action<32;++action)for(bool mailbox:{false,true}) {
        const auto before=fixture(content,action,mailbox);
        const auto original=encodeSessionRecord(before,content);
        const auto result=prepare(content,before,before.population->people[1].name,source(reader));
        const auto &after=result.state;
        require(result.observation.outcome==NpcAttemptOutcome::Caught && after.npcWorld->people[1].missions.empty(),"NPC trace did not catch before removing its head");
        require(after.account==before.account && after.population->people[1].ratings==before.population->people[1].ratings &&
            after.missions==before.missions && after.missionBoard==before.missionBoard,"Investigation used Player rewards or changed assignment identity");
        require(after.findHost(target)->recentHacks.recent==before.findHost(target)->recentHacks.recent+1,"Caught prefix did not increment recent hacks");
        require(after.worldSchedule->events.size()==before.worldSchedule->events.size()+2*std::size_t(bool(action&8)+bool(action&16)),"Independent legal request branches were lost");
        const auto actor=mailbox?SessionActorReference(MailboxActor{"Fixture Company"}):SessionActorReference(PersonActor{7});
        const auto connection=after.findActorConnection(actor);
        if(action&1)require(connection && *connection && (*connection)->trace==0 && (*connection)->cursor==0 &&
            (*connection)->route==std::vector<std::string>{std::string(*after.actorFacts(actor)->localHost)},"Caught connection did not reset");
        require(encodeSessionRecord(before,content)==original,"Attempt changed its source candidate");
        require(decodeSessionRecord(encodeSessionRecord(after,content),after.profile,content).sameWorld(after),"Attempt codec changed accepted outcomes");
    }
    auto skipped=fixture(content,31,false,1);
    const auto skip=prepare(content,skipped,skipped.population->people[1].name,source(reader));
    require(skip.observation.outcome==NpcAttemptOutcome::Skipped && skip.state.randomSeed==skipped.randomSeed &&
        skip.state.findHost(target)->recentHacks==skipped.findHost(target)->recentHacks,"Nonzero culprit status did not skip caught effects");
    auto empty=skipped;empty.npcWorld->people[1].missions.clear();empty.population->people[1].ratings.uplink.reset();empty.population->people[1].agent.reset();
    require(prepare(content,empty,empty.population->people[1].name).state.sameWorld(empty),"Empty queue required rank or invented an attempt");
    auto missing=skipped;missing.companyWorld->computers.back().logs.reset();
    rejects([&]{prepare(content,missing,missing.population->people[1].name);});
    auto unknown=fixture(content,31,true);unknown.actorWorld->mailboxes[0].status.reset();
    const auto original=encodeSessionRecord(unknown,content);
    rejects([&]{prepare(content,unknown,unknown.population->people[1].name,source(reader));});
    require(encodeSessionRecord(unknown,content)==original,"Unknown culprit status published recovery or removed the head");
    auto unsupported=skipped;const auto id=unsupported.npcWorld->people[1].missions.front().id;
    unsupported.npcWorld->people[1].missions.front()=unsupported.missions.front();
    unsupported.npcWorld->people[1].missions.front().id=id;
    unsupported.validate(content);
    rejects([&]{prepare(content,unsupported,unsupported.population->people[1].name,source(reader));});
}
struct LiveOptions {
    int action=31;
    bool mailbox=false;
    int status=0;
    bool fail=false, exhausted=false, empty=false, player=false, batch=false;
};
void live(const ContentSet &content,const Resources::Reader &reader,const fs::path &home,LiveOptions options={}) {
    fs::create_directories(home);const auto p=profile(content);auto checkpoint=p;checkpoint.stage=OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(home);require(profiles.create(checkpoint).succeeded()&&profiles.complete(checkpoint).succeeded(),"Cannot create NPC profile");
    SessionStorage storage(home);auto initial=fixture(content,options.action,options.mailbox,options.status);
    if(options.player) {
        auto gateway=initial.companyWorld->computers[0];gateway.address="127.0.0.1";gateway.name="Fixture Gateway";
        gateway.security.type=16;gateway.records={};gateway.logs.emplace();
        initial.companyWorld->computers.push_back(std::move(gateway));
        if(!initial.initializedWorld)initial.initializedWorld.emplace();
        initial.initializedWorld->roles[InitializedComputerRole::Gateway]="127.0.0.1";
        std::ranges::find(initial.hosts,"127.0.0.1",&SessionHost::address)->targetable=true;
        initial.gateway.instanceId=17;
        auto &targetComputer=*std::ranges::find(initial.companyWorld->computers,target,&SessionComputer::address);
        targetComputer.logs.emplace();targetComputer.logs->append({initial.date-60,"127.0.0.1","PLAYER",2,1,{}});
        initial.companyWorld->computers.back().logs->append({initial.date-60,"LOCAL","PLAYER",4,0,{std::string(target),{},{}}});
        initial.npcWorld->people[1].missions.front().traceHacker="PLAYER";
    }
    if(options.exhausted)initial.companyWorld->computers.back().logs.emplace();
    if(options.empty)initial.npcWorld->people[1].missions.clear();
    initial.generation=0;storage.save(initial,content);
    auto opening=prepareSession(storage,content,p,{}, {},nullptr,reader);GameSession game;game.publish(opening,content);
    auto &state=*game.state();state.worldSchedule->events.clear();state.loanInterestNext=state.date+100000;
    state.worldSchedule->insert(WorldEventKind::LoanInterest,*state.loanInterestNext);
    for(const auto kind:{WorldEventKind::MissionGeneration,WorldEventKind::SecurityReset,WorldEventKind::OfferExpiry})
        state.worldSchedule->insert(kind,state.date+100000);
    state.worldSchedule->insert(WorldEventKind::NpcMissionAttempt,state.date-2,state.population->people[1].name);
    if(options.batch) {
        std::erase_if(state.worldSchedule->events,[](const auto &event){return event.kind==WorldEventKind::LoanInterest;});
        state.loanInterestNext=state.date-1;state.worldSchedule->insert(WorldEventKind::LoanInterest,*state.loanInterestNext);
        state.worldSchedule->missionDueEnabled=true;
        state.worldSchedule->insert(WorldEventKind::MissionDueCheck,state.date-1);
    }
    state.worldNextUpdate=0;state.validate(content);
    const auto before=encodeSessionRecord(state,content);
    if(options.fail) {
        rejects([&]{game.prepareWorldUpdate();});require(encodeSessionRecord(state,content)==before,"Failed NPC world update changed the queue, banks or RNG");return;
    }
    auto pending=game.prepareWorldUpdate();const auto expected=pending.state();
    require(encodeSessionRecord(state,content)==before,"NPC preparation published before review");
    auto stale=game.prepareWorldUpdate();state.population->people[0].ratings.credit=11;
    rejects([&]{game.commitSecurity(stale);});state.population->people[0].ratings.credit=10;
    game.commitSecurity(pending);
    require(game.state()->sameWorld(expected),"World publication omitted NPC ratings, records, connections, queue or evidence");
    rejects([&]{game.commitSecurity(pending);});
    game.save(storage,content);const auto saved=storage.load(p,content);require(saved&&saved->state.sameWorld(*game.state()),"Saved NPC result changed");
    auto restore=prepareSession(storage,content,p,{}, {},nullptr,reader);game.publish(restore,content);
    require(game.state()->sameWorld(saved->state),"Opening replayed an NPC attempt");
    const auto bytes=encodeSessionRecord(*game.state(),content);std::cout<<ContentDetail::sha256(std::string(bytes.begin(),bytes.end()))<<'\n';
}
}
int main(int argc,char **argv) {
    try {
        if(argc!=5&&argc!=6)return 2;const IcuData data{fs::path(argv[1])};const fs::path base=argv[2],root=argv[3];
        const auto content=ContentSet::load({base},&data);Resources assets;assets.load(root/"dataset",ResourceVariant::MacOS);const auto reader=assets.reader();
        if(argc==6)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        privateChecks(content,reader);
        live(content,reader,root/argv[4]/"person");
        live(content,reader,root/argv[4]/"mailbox",{.mailbox=true});
        live(content,reader,root/argv[4]/"skipped",{.status=1});
        live(content,reader,root/argv[4]/"exhausted",{.exhausted=true});
        live(content,reader,root/argv[4]/"empty",{.empty=true});
        live(content,reader,root/argv[4]/"player",{.player=true});
        live(content,reader,root/argv[4]/"batch",{.batch=true});
        const auto suppressed=ContentSet::load({base,root/"suppressed"},&data);
        live(suppressed,reader,root/argv[4]/"suppressed");
        const auto player=ContentSet::load({base,root/"player"},&data);
        live(player,reader,root/argv[4]/"attributed-player");
        if(argc==5) {
            auto model=ContentSet::load({base,root/"late"},&data);
            live(model,reader,root/"late-run",{.fail=true});
        }
        return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
