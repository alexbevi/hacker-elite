// SPDX-License-Identifier: GPL-3.0-or-later
#include "software_market_world_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "game/session_mail.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value,const char *why) {if(!value)throw std::runtime_error(why);}
Json wire(const SessionState &state,const ContentSet &content) {
    const auto bytes=encodeSessionRecord(state,content);
    return Json::parse(bytes.begin()+8,bytes.end()-4).at("state");
}
void run(const ContentSet &content,const fs::path &root) {
    const auto home=root/"profiles";fs::create_directory(home);
    OnboardingProfile profile{{"Agent","reward-private-marker"},{3,true},
        OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)};
    OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded()&&profiles.complete(profile).succeeded(),"Cannot create reward profile");
    profile.stage=OnboardingProfile::Stage::GatewayConnected;
    SessionStorage storage(home);GameSession game;
    auto opening=prepareSession(storage,content,profile,[&](auto token) {
        return createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345),token);
    });
    game.publish(opening,content);game.state()->bootComplete=true;
    Test::addFinancialMarketWorld(*game.state());game.save(storage,content);
    auto ready=prepareSession(storage,content,profile,{});game.publish(ready,content);
    auto baseline=*game.state();baseline.worldNextUpdate=0;baseline.speed=1;
    auto &mission=baseline.missions.front();mission.target=Test::companyInternal;mission.contact="internal@Fixture Company.net";
    mission.data=mission.displayFile="Fixture data";mission.difficulty=0;mission.links={Test::companyInternal};
    mission.details.arguments["target_file"]=mission.displayFile;mission.details.arguments["contact"]=mission.contact;
    baseline.missionBoard=SessionMissionBoard{4,{}};
    baseline.loanInterestNext=4000000000u;baseline.worldSchedule.emplace();
    baseline.worldSchedule->insert(WorldEventKind::LoanInterest,*baseline.loanInterestNext);
    baseline.worldSchedule->missionDueEnabled=true;
    baseline.worldSchedule->insert(WorldEventKind::MissionDueCheck,4000000001u);
    baseline.worldSchedule->insert(WorldEventKind::MissionGeneration,4000000002u);
    baseline.worldSchedule->insert(WorldEventKind::SecurityReset,4000000003u);
    baseline.worldSchedule->insert(WorldEventKind::OfferExpiry,4000000004u);
    if (baseline.npcWorld) baseline.worldSchedule->insert(WorldEventKind::NpcMissionDispatch,4000000005u);
    Json cases;std::ifstream(root/"cases.json")>>cases;Json output=Json::array();bool failed=false;
    for(const auto &test:cases) {
        if(failed) {auto fresh=prepareSession(storage,content,profile,{});game.publish(fresh,content);failed=false;}
        const auto generation=game.state()->generation;
        *game.state()=baseline;auto &state=*game.state();state.generation=generation;
        state.account.balance=test.value("balance",0);
        state.missions.front().payment=test.value("payment",-101);
        state.missions.front().paymentStatus=test.value("status",0);
        if(test.value("order",false)) {
            state.missions.front().type=2;state.missions.front().data=state.missions.front().displayFile="ALL";
            state.missions.front().details.arguments["target_file"]=std::string("ALL");
            auto second=state.missions.front();second.id=2;state.missions.push_back(std::move(second));
        }
        if(test.value("full",false)) while(state.missions.size()<256) {
            auto extra=state.missions.front();extra.id=state.missionBoard->nextMissionId++;
            extra.contact="unrelated";extra.details.arguments["contact"]=extra.contact;state.missions.push_back(std::move(extra));
        }
        for(unsigned i=0;i<test.value("logs",0u);++i)state.account.logs.append({state.date,"unknown","Agent",1,0,
            {std::string(mailRuleTarget),"org.hackerelite.base:mail.payment.description",{}}});
        const auto &claim=state.missions.front();const auto description=formatSessionText(content,"en",claim.description);
        SessionDraft draft{claim.contact,"Ignored",description,FileData{claim.data,1,2,0,0,1,0},{{claim.id,description}}};
        state.mail->pending.push_back({state.mail->nextQueueId++,state.date,"PLAYER",claim.contact,std::move(draft),{}});
        state.validate(content);const auto before=state;Json actual;
        try {
            if(test.value("order",false)) {
                Json hooks=Json::array();SessionMail mail(content);
                auto delivered=mail.prepare(state,[&](const SessionState &value,const SessionMission &completed) {
                    hooks.push_back({{"mission",completed.id},{"seed",std::get<std::uint32_t>(value.randomSeed.value())},{"balance",value.account.balance}});
                    auto candidate=value;SessionRandom random(candidate.randomSeed);(void)random.draw(0,9);candidate.randomSeed=random.state();
                    candidate.validate(content);
                    return TraceAdmissionCandidate{std::move(candidate),{TraceAdmissionOutcome::Declined,random.state(),0,false,false}};
                });
                require(state.sameWorld(before)&&delivered.completed==2&&hooks.size()==2,"Completion hooks did not remain private and ordered");
                actual={{"after",wire(delivered.state,content)},{"hooks",std::move(hooks)}};
            } else {
                auto pending=game.prepareWorldUpdate();const auto prepared=pending.state();
                require(state.sameWorld(before),"Reward preparation changed the live world");
                if(test.value("stale",false)) {
                    SessionRandom changedRandom(state.randomSeed);
                    changedRandom.draw(0, 0);
                    state.randomSeed = changedRandom.state();
                    const auto changed=state;bool rejected=false;
                    try{game.commitSecurity(pending);}catch(const std::exception &){rejected=true;}
                    require(rejected&&state.sameWorld(changed),"Stale reward published a partial world");
                    actual={{"after",wire(prepared,content)},{"stale",true}};
                } else {
                    if(test.value("save_before",false))game.save(storage,content);
                    const auto *bank=&*state.findHost(Test::companyInternal)->files;
                    game.commitSecurity(pending);
                    require(state.sameWorld(prepared) && &*state.findHost(Test::companyInternal)->files==bank,
                        "Reward publication lost effects or replaced a borrowed bank");
                    actual["after"]=wire(state,content);
                    if(test.value("reload",false)) {
                        game.save(storage,content);const auto saved=state;
                        auto restored=prepareSession(storage,content,profile,{});game.publish(restored,content);
                        require(game.state()->account==saved.account,"Saved reward changed account");
                        require(game.state()->missions==saved.missions,"Saved reward changed missions");
                        require(game.state()->missionBoard==saved.missionBoard,"Saved reward changed board");
                        require(game.state()->randomSeed==saved.randomSeed,"Saved reward changed RNG");
                        require(game.state()->mail==saved.mail,"Saved reward changed mail");
                        require(game.state()->worldSchedule==saved.worldSchedule,"Saved reward changed schedule");
                    }
                }
            }
        }catch(const std::exception &error) {
            require(std::string_view(error.what()).find("reward-private-marker")==std::string_view::npos,"Private reward error escaped");
            if (!game.state()->sameWorld(before)) throw std::runtime_error(
                "Failed reward changed the world for " + test.dump() + ": " + error.what());
            actual={{"error",true}};failed=true;
        }
        output.push_back({{"before",wire(before,content)},{"actual",std::move(actual)}});
    }
    std::ofstream(root/"observed.json")<<output.dump();
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        if(argc!=4&&argc!=5)return 2;
        const IcuData data{fs::path(argv[1])};std::vector<fs::path> packs{fs::path(argv[2])};if(argc==5)packs.emplace_back(argv[4]);
        const auto content=ContentSet::load(packs,&data);run(content,fs::path(argv[3]));return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
