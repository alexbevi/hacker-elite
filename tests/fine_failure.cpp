// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "administrator_world_fixture.h"
#include "game/fine_failure.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
constexpr std::string_view fineFailureTarget = "hacker-elite:missions.fine-failure";
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
std::string stage;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
OnboardingProfile profile(const ContentSet &content) {
    return {{"Agent","fine-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
}
SessionActorReference actor(const Json &test) {
    const auto kind=test.value("actor",std::string("person"));
    if(kind=="player")return PlayerActor{};
    if(kind=="mailbox")return MailboxActor{"Fixture Company"};
    return PersonActor{kind=="missing"?999u:7u};
}
SessionState fixture(const ContentSet &content) {
    auto state=createSession(content,profile(content),{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addAdministratorWorld(state);
    for(auto &company:state.companyWorld->companies)company.administrator="";
    for(auto &computer:state.companyWorld->computers)if(computer.address=="criminal")computer.cypherDifficulty=300;
    state.npcWorld->playerStatus=17;state.npcWorld->people[0].status=-29;
    state.actorWorld->mailboxes[0].status=INT32_MAX;state.population->people[0].ratings.uplink=0;
    state.gateway.instanceId=INT32_MIN;state.news.emplace();state.bootComplete=true;state.speed=1;state.generation=1;
    state.worldSchedule.emplace();state.loanInterestNext=state.date+30000;
    state.worldSchedule->selectInsertion(content);
    state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
    state.validate(content);return state;
}
Json observe(const ContentSet &content,const SessionState &before,const SessionState &after) {
    auto isolated=after;isolated.worldSchedule=before.worldSchedule;
    require(isolated.sameWorld(before)&&isolated.generation==before.generation,"Unpaid fine changed assignments, money, status, mail, news or RNG");
    for(const auto &old:before.worldSchedule->events) {
        const auto found=std::ranges::find(after.worldSchedule->events,old.sequence,&WorldEvent::sequence);
        require(found!=after.worldSchedule->events.end()&&*found==old,"Unpaid fine changed an existing event");
    }
    Json result=Json::array();
    for(const auto &event:after.worldSchedule->events) {
        if(event.sequence<before.worldSchedule->nextSequence)continue;
        const auto &reason=event.legal?event.legal->reason:event.seizure->reason;
        require(reason.behavior==fineFailureTarget,"Fine reason lost its producer");
        const auto wrapped=event.legal?event.legal->wrappedDate:event.seizure->wrappedDate;
        result.push_back({{"kind",worldEventKindName(Test::legacyFixtureEventKind(event))},{"date",event.date},{"sequence",event.sequence},
            {"name",event.legal?event.legal->name:event.seizure->name},{"reason",formatSessionText(content,"en",reason)},
            {"wrapped",wrapped?Json(*wrapped):Json(nullptr)},
            {"address",event.legal&&event.legal->address?Json(*event.legal->address):Json(nullptr)},
            {"gateway",event.seizure?Json(event.seizure->gatewayId):Json(nullptr)}});
    }
    require(after.worldSchedule->nextSequence==before.worldSchedule->nextSequence+result.size(),"Fine request identities differ");
    return result;
}
void vectors(const ContentSet &content,const fs::path &root) {
    Json cases;std::ifstream(root/"cases.json")>>cases;Json output=Json::array();const auto seed=fixture(content);
    for(const auto &test:cases) {
        stage="fine vector "+std::to_string(output.size());auto state=seed;state.date=test.value("now",100u);
        if(test.value("unknown_gateway",false))state.gateway.instanceId.reset();
        if(test.contains("gateway"))state.gateway.instanceId=test["gateway"].get<std::int32_t>();
        if(test.value("agent",false))state.population->people[0].agent=SessionAgentFacts{"Other alias"};
        if(test.contains("capacity"))while(state.worldSchedule->events.size()<test["capacity"].get<std::size_t>())
            state.worldSchedule->insertLegal(arrestEventName,state.date,{"Unrelated saved actor",state.messages.front().from,{},{}});
        if(test.value("last_sequence",false))state.worldSchedule->nextSequence=UINT64_MAX-1;
        if(test.value("unknown_queue",false)){state.worldSchedule.reset();state.loanInterestNext.reset();}
        const auto original=state;const auto token=std::make_shared<std::atomic_bool>(test.value("cancelled",false));
        try {
            const auto amount=test.value("amount",1500);auto after=prepareUnpaidFine(content,state,actor(test),amount,fineFailureTarget,token);
            const auto shown=observe(content,state,after);
            require(shown==observe(content,state,prepareUnpaidFine(content,state,actor(test),amount,fineFailureTarget,token)),"Fine rule retained invocation state");
            const auto bytes=encodeSessionRecord(after,content);
            require(decodeSessionRecord(bytes,after.profile,content).sameWorld(after),"Fine request round trip lost payloads");
            const auto previous=after.worldSchedule->events;
            for(std::size_t i=0;i<after.worldSchedule->events.size();++i) {
                auto &event=after.worldSchedule->events[i];
                const bool warning=event.legal?event.legal->wrappedDate.has_value():event.seizure&&event.seizure->wrappedDate.has_value();
                if(!warning)continue;
                if(event.legal)event.legal->name="Changed warning copy";else event.seizure->name="Changed warning copy";
                for(std::size_t j=0;j<previous.size();++j)if(i!=j)
                    require(after.worldSchedule->events[j]==previous[j],"Warning copy changed another event");
                break;
            }
            output.push_back(shown);
        } catch(const ScriptError &error) {
            require(std::string_view(error.what()).find("fine-private")==std::string_view::npos,"Private fine failure escaped");
            output.push_back({{"error",true},{"failure",int(error.reason)}});
        } catch(const std::exception &error) {
            require(std::string_view(error.what()).find("fine-private")==std::string_view::npos,"Private fine failure escaped");
            output.push_back({{"error",true}});
        }
        require(state.sameWorld(original)&&state.generation==original.generation,"Fine request changed its input world");
    }
    std::ofstream(root/"observed.json")<<output;
}
void pending(const ContentSet &content,const fs::path &root,bool restart) {
    const auto home=root/"pending";SessionStorage storage(home);const auto p=profile(content);
    if(!restart) {
        fs::create_directory(home);auto checkpoint=p;checkpoint.stage=OnboardingProfile::Stage::GatewaySelected;
        OnboardingProfiles profiles(home);require(profiles.create(checkpoint).succeeded()&&profiles.complete(checkpoint).succeeded(),"Fine checkpoint setup failed");
        auto seed=fixture(content);seed.generation=0;storage.save(seed,content);
        auto opening=prepareSession(storage,content,p,{});GameSession game;game.publish(opening,content);
        auto &state=*game.state();auto deadline=state.date+30000;
        for(auto &event:state.worldSchedule->events){event.date=deadline++;if(isLoanInterestEvent(event))state.loanInterestNext=event.date;}
        auto captured=prepareUnpaidFine(content,state,PersonActor{7},1500,fineFailureTarget);
        storage.save(captured,content);return;
    }
    auto opening=prepareSession(storage,content,p,{});GameSession game;game.publish(opening,content);
    const auto start=game.state()->date;
    const auto run=[&](std::uint32_t date) {
        game.state()->date=date;game.state()->worldNextUpdate=0;auto update=game.prepareWorldUpdate();
        const auto expected=update.state();game.commitSecurity(update);
        require(game.state()->sameWorld(expected),"Fine legal execution published incomplete effects");
    };
    run(start+178*60);require(game.state()->actorFacts(PersonActor{7})->status==-29,"Fine warning ran at its exact deadline");
    run(start+178*60+1);require(game.state()->actorFacts(PersonActor{7})->status==-29&&game.state()->news->empty(),"NPC fine warning changed status/news");
    run(start+180*60+1);require(game.state()->actorFacts(PersonActor{7})->status==1&&game.state()->news->size()==1,"Saved unpaid fine did not arrest");
    require(game.state()->news->front().data2==" ","Fine arrest lost the native absent-address news marker");
    game.save(storage,content);require(storage.load(p,content)->state.sameWorld(*game.state()),"Saved fine legal result changed");
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        require(argc>=4&&argc<=6,"Expected DATA BASE ROOT [REPLACEMENT] [MODE]");const IcuData data{fs::path(argv[1])};
        std::vector<fs::path> packs{fs::path(argv[2])};if(argc>=5&&fs::path(argv[4])!=fs::path("-"))packs.emplace_back(argv[4]);
        const auto content=ContentSet::load(packs,&data);
        stage="fine fixture";
        if(argc==6)pending(content,argv[3],fs::path(argv[5])==fs::path("restart"));
        else vectors(content,argv[3]);return 0;
    }catch(const std::exception &error){std::cerr<<stage<<": "<<error.what()<<'\n';return 1;}
}
