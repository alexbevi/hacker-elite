// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "npc_trace_fixture.h"
#include "game/game_session.h"
#include "game/access_codes.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "content/sha256.h"
#include "debug/log.h"
#include <algorithm>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool value,const char *why) {if(!value)throw std::runtime_error(why);}
enum class Teardown { Native, Omitted, Forced };
struct Scenario {
    int action = 9;
    Teardown teardown = Teardown::Native;
    bool failure = false, unknownGateway = false;
    std::string_view failureStage;
};
void exercise(const ContentSet &content,const Resources::Reader &reader,const fs::path &home,Scenario scenario={}) {
    fs::create_directories(home);
    OnboardingProfile profile{{"Agent","active-caught-private"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)};
    OnboardingProfiles profiles(home);require(profiles.create(profile).succeeded()&&profiles.complete(profile).succeeded(),"Cannot create active profile");
    profile.stage=OnboardingProfile::Stage::GatewayConnected;
    auto state=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addNpcTraceWorld(state,scenario.action);Test::attributeNpcTraceToPlayer(state);
    state.npcWorld->playerStatus=17;
    auto &criminal=*std::ranges::find(state.companyWorld->computers,"criminal",&SessionComputer::address);
    criminal.records.append({{"Name","Agent"},{"Convictions","None"}});
    if(scenario.unknownGateway)state.gateway.instanceId.reset();
    state.generation=0;
    SessionStorage storage(home);storage.save(state,content);
    auto opening=prepareSession(storage,content,profile,{}, {},nullptr,reader);GameSession game;game.publish(opening,content);
    auto &before=*game.state();
    for (auto &event : before.worldSchedule->events)
        event.date = before.date + 100000;
    before.loanInterestNext = before.worldSchedule->firstLoanInterestDeadline();
    const auto target=Test::npcTraceTarget;
    const auto password=*before.findComputer(target)->records.first("Name","admin")->field("Password");
    before.rememberCode({target,userIdAccessCode("admin",password)});
    auto connection=game.prepareConnection({"127.0.0.1",target},true,content);game.commitConnection(connection);
    auto login=game.prepareAuthentication("admin",password);require(bool(login),"Cannot prepare active login");game.commitAuthentication(*login);
    require(game.security()&&game.security()->progress.tracing,"Active fixture did not begin tracing");
    before.date=game.security()->progress.deadline+1;before.worldNextUpdate=0;before.validate(content);
    const auto original=encodeSessionRecord(before,content);const auto progress=game.security()->progress;
    if(scenario.failure) {
        bool failed=false;try{(void)game.prepareWorldUpdate();}catch(const std::exception &error){
            const std::string_view message = error.what();
            require(message.find("active-caught-private") == message.npos, "Active failure leaked rule text");
            require(scenario.failureStage.empty() || message.find(scenario.failureStage) != message.npos,
                    "Active failure lost its consequence stage");
            failed = true;
        }
        require(failed && encodeSessionRecord(before,content)==original && game.security() && game.security()->progress==progress && game.remotePrincipal(),
            "Late active failure published prefix, codes, trace retirement or legal requests");return;
    }
    auto pending = game.prepareWorldUpdate();
    const auto expected=pending.state();
    const bool disconnected=scenario.teardown==Teardown::Forced || (scenario.teardown==Teardown::Native && (scenario.action&1));
    require(pending.caught() && pending.dispatchesWorld() && pending.outcome()==(disconnected?SecurityCaughtOutcome::Disconnect:SecurityCaughtOutcome::None),
        "Active catch did not select complete world publication");
    require(expected.connected!=disconnected && expected.findHost(target)->recentHacks==RecentHacks{1,1,0} && expected.npcWorld->playerStatus==17,
        "Active catch used passive status admission or lost native counters");
    require(expected.npcWorld->people[1].missions==before.npcWorld->people[1].missions,"Active catch consumed an NPC queue");
    const auto convictions=*expected.findComputer("criminal")->records.first("Name","Agent")->field("Convictions");
    require(convictions==(scenario.action>=4?"Unauthorised systems access\n":"None"),"Active prefix lost the criminal-record branch");
    const auto countKind = [&](WorldEventKind kind) {
        return std::ranges::count_if(expected.worldSchedule->events, Test::matchesScheduledEvent(kind));
    };
    const auto requests=int(bool(scenario.action&8))+int(bool(scenario.action&16));
    require(countKind(WorldEventKind::GatewaySeizure)==requests && countKind(WorldEventKind::GatewaySeizureWarning)==requests,
        "Active catch lost independent legal bits");
    for(const auto &event:expected.worldSchedule->events)if(event.seizure)require(event.seizure->gatewayId==17,"Active legal request lost gateway identity");
    require(std::ranges::count(expected.missions,20,&SessionMission::type)==int(bool(scenario.action&4)),"Active catch did not assign its fine");
    const auto warnings=std::ranges::count_if(expected.messages,[](const auto &message){return message.subject.key=="hacker-elite:caught.warning.subject";});
    require(warnings==int(bool(scenario.action&2)),"Active catch lost its warning");
    require(encodeSessionRecord(before,content)==original && game.remotePrincipal() && game.security()->progress==progress,
        "Active preparation changed the accepted world or access");
    auto stale=game.prepareWorldUpdate();before.creditRating+=1;
    bool rejected=false;try{game.commitSecurity(stale);}catch(...){rejected=true;}before.creditRating-=1;
    require(rejected,"Stale active candidate was accepted");game.commitSecurity(pending);
    require(game.state()->sameWorld(expected),"Active publication omitted prepared effects");
    require(disconnected ? !game.security() && !game.remotePrincipal() : bool(game.security()),"Active retirement did not match its policy");
    if(!disconnected) {
        game.state()->date=game.state()->worldNextUpdate+1;
        auto repeated=game.prepareWorldUpdate();require(repeated.caught() && repeated.state().findHost(target)->recentHacks.recent==2,
            "Fully traced connected Player did not repeat the native caught call");game.commitSecurity(repeated);
    }
    game.save(storage,content);const auto saved=storage.load(profile,content);require(bool(saved),"Active result did not save");
    auto restoredExpected=saved->state;restoredExpected.connected=false;restoredExpected.route={"127.0.0.1"};
    auto restored=prepareSession(storage,content,profile,{}, {},nullptr,reader);game.publish(restored,content);
    require(game.state()->sameWorld(restoredExpected) && !game.security(),"Opening replayed active consequences or retained transient tracing");
    const auto bytes=encodeSessionRecord(*game.state(),content);std::cout<<ContentDetail::sha256(std::string(bytes.begin(),bytes.end()))<<'\n';
}
}
int main(int argc,char **argv) {
    try {
        if(argc!=5&&argc!=6)return 2;
        const IcuData data{fs::path(argv[1])};const fs::path base=argv[2],root=argv[3];
        const auto content=ContentSet::load({base},&data);Resources assets;assets.load(root/"dataset",ResourceVariant::MacOS);
        if(argc==6)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        for(int action=1;action<32;++action)exercise(content,assets.reader(),root/argv[4]/std::to_string(action),{.action=action});
        const auto noAdmission=ContentSet::load({base,root/"no-admission"},&data);
        exercise(noAdmission,assets.reader(),root/argv[4]/"no-admission");
        const auto projected=ContentSet::load({base,root/"projected"},&data);
        exercise(projected,assets.reader(),root/argv[4]/"projected",{.action=31});
        const auto omitted=ContentSet::load({base,root/"omitted"},&data);
        exercise(omitted,assets.reader(),root/argv[4]/"omitted",{.action=1,.teardown=Teardown::Omitted});
        const auto forced=ContentSet::load({base,root/"forced"},&data);
        exercise(forced,assets.reader(),root/argv[4]/"forced",{.action=2,.teardown=Teardown::Forced});
        if(argc==5) {
            const auto late=ContentSet::load({base,root/"late"},&data);
            exercise(late,assets.reader(),root/"late-run",{.action=31,.failure=true,.failureStage="Caught legal preparation failed"});
            for (const auto *name : {"skipped-flow", "partial-flow"}) {
                const auto flow = ContentSet::load({base, root / name}, &data);
                exercise(flow, assets.reader(), root / (std::string(name) + "-run"),
                         {.action=31,.failure=true,.failureStage="trace-consequences"});
            }
            exercise(content,assets.reader(),root/"unknown-id",{.failure=true,.unknownGateway=true});
        }
        return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
