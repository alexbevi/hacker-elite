// SPDX-License-Identifier: GPL-3.0-or-later
#include "financial_world_fixture.h"
#include "actor_world_fixture.h"
#include "game/caught_response.h"
#include "game/fine_assignment.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

using namespace HackerElite;
namespace {
using Json=nlohmann::json;
namespace fs=std::filesystem;
constexpr auto target="10.20.30.99";
void require(bool value,const char *why){if(!value)throw std::runtime_error(why);}
Json wire(const SessionState &state,const ContentSet &content) {
    const auto bytes=encodeSessionRecord(state,content);return Json::parse(bytes.begin()+8,bytes.end()-4).at("state");
}
SessionState fixture(const ContentSet &content,const Json &test) {
    OnboardingProfile profile{{"Agent","fine-assignment-private"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    auto state=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addFinancialWorld(state);Test::addActorWorld(state);
    state.missionBoard=SessionMissionBoard{2,{}};state.generation=1;
    auto computer=Test::companyFacts().computers[1];computer.address=target;computer.name="Caught target é";
    computer.security={2,15,test.value("action",6),{{1,2,false,false},{4,1,true,false},{8,3,false,false}}};
    computer.records={};for(const auto name:{"reader","admin","readwrite","readonly"})computer.addAccount({name,std::string("original-")+name,1});
    state.companyWorld->computers.push_back(std::move(computer));
    auto host=*state.findHost(Test::companyPublic);host.address=target;state.hosts.push_back(std::move(host));
    state.companyWorld->companies.front().size=test.value("size",3);state.date=test.value("date",state.date);
    state.randomSeed=test.value("seed",12345u);state.account.balance=test.value("balance",3000);
    while(state.missions.size()<test.value("missions",test.value("full",false)?256u:1u)) {
        auto m=state.missions.front();m.id=state.missionBoard->nextMissionId++;state.missions.push_back(std::move(m));
    }
    if(test.value("exhausted",false))state.missionBoard->nextMissionId=std::uint64_t(UINT32_MAX)+1;
    if(test.value("last_id",false))state.missionBoard->nextMissionId=UINT32_MAX;
    if(test.value("unknown_board",false)) {
        state.missionBoard.reset();
        if(state.worldSchedule)std::erase_if(state.worldSchedule->events,[](const auto &event){
            return isStatelessPackEvent(event, "hacker-elite", "mission-generation")||isStatelessPackEvent(event, "hacker-elite", "offer-expiry");
        });
    }
    if(test.value("no_bank",false))for(auto &c:state.companyWorld->computers)if(c.security.type&8)c.running=false;
    if(test.value("full_inbox",false))while(state.messages.size()<256){auto m=state.messages.back();m.id=state.mail->nextMessageId++;state.messages.push_back(std::move(m));}
    while(state.account.logs.size()<test.value("logs",test.value("full_logs",false)?SessionAccountLogBank::maxSlots:0u))
        state.account.logs.append({state.date,"unknown","Agent",1,0,state.missions.front().description});
    state.validate(content);return state;
}
Json run(const ContentSet &content,const fs::path &root) {
    Json cases;std::ifstream(root/"cases.json")>>cases;Json results=Json::array();
    for(const auto &test:cases) {
        const auto prepared=[&]() -> std::optional<SessionState> {
            try { return fixture(content,test); }
            catch(const std::exception &error) {
                if(test.value("fixture_invalid",false))return {};
                throw std::runtime_error("Fine assignment fixture "+test.dump()+": "+error.what());
            }
        }();
        if(!prepared){results.push_back({{"fixture_error",true}});continue;}
        const auto &state=*prepared;const auto before=state;const auto encoded=encodeSessionRecord(state,content);
        unsigned reads=0;auto token=std::make_shared<std::atomic_bool>(test.value("cancelled",false));
        const SecurityResetSource source=[&](std::string_view key) {
            require(key=="data/wordlist.txt","Fine composition read an unrelated resource");++reads;
            if(test.value("resource_error_at",0)==int(reads))throw std::runtime_error("fine-assignment-private");
            if(test.value("cancel_at",0)==int(reads))token->store(true);
            const std::string words="amber birch cedar dawn ember";return std::vector<std::uint8_t>(words.begin(),words.end());
        };
        const SessionActorReference recipient=test.value("npc",false)?SessionActorReference(PersonActor{7}):SessionActorReference(PlayerActor{});
        const auto prepare=[&](const SessionState &input) {
            if(test.value("direct",false))return prepareFineAssignment(content,input,
                {recipient,"Fixture Company",test.value("amount",500),test.value("due",input.date+604800),input.missions.front().description},token);
            return prepareCaughtResponse(content,input,recipient,target,source,token);
        };
        Json actual;
        try {
            const auto after=prepare(state);const auto firstReads=reads;
            reads=0;Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
            const auto logged=prepare(state);Debug::configure({});
            require(logged.sameWorld(after)&&reads==firstReads,"Diagnostics changed fine composition or resource order");
            const auto restored=decodeSessionRecord(encoded,state.profile,content);reads=0;
            require(prepare(restored).sameWorld(after)&&reads==firstReads,"Saved continuation changed fine composition");
            const auto bytes=encodeSessionRecord(after,content);
            require(decodeSessionRecord(bytes,state.profile,content).sameWorld(after),"Assigned fine did not round trip");
            auto isolated=after;
            isolated.missions=state.missions;isolated.missionBoard=state.missionBoard;isolated.randomSeed=state.randomSeed;
            isolated.account=state.account;isolated.messages=state.messages;isolated.mail=state.mail;
            auto &changed=isolated.companyWorld->computers.back();const auto &old=state.companyWorld->computers.back();
            changed.records=old.records;changed.security.systems=old.security.systems;
            require(isolated.sameWorld(state),"Fine composition changed another owner, logs, grants, ratings, schedule or route");
            actual={{"after",wire(after,content)},{"offences",Json::array()}};
            for(const auto &mission:after.missions)if(mission.fine)actual["offences"].push_back(formatSessionText(content,"en",mission.fine->offence));
        } catch(const ScriptError &error) {
            require(std::string_view(error.what()).find("fine-assignment-private")==std::string_view::npos,"Private fine failure escaped");
            actual={{"error",true},{"failure",int(error.reason)}};
        } catch(const std::exception &error) {
            require(std::string_view(error.what()).find("fine-assignment-private")==std::string_view::npos,"Private source failure escaped");actual={{"error",true}};
        }
        Debug::configure({});require(state.sameWorld(before)&&encodeSessionRecord(state,content)==encoded,"Fine composition changed its input");
        actual["reads"]=reads;results.push_back({{"before",wire(state,content)},{"actual",std::move(actual)}});
    }
    return results;
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        require(argc==4||argc==5,"Expected DATA BASE ROOT [REPLACEMENT]");const IcuData data{fs::path(argv[1])};
        std::vector<fs::path> packs{fs::path(argv[2])};if(argc==5)packs.emplace_back(argv[4]);
        const auto content=ContentSet::load(packs,&data);std::cout<<run(content,argv[3]).dump()<<'\n';return 0;
    } catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
