// SPDX-License-Identifier: GPL-3.0-or-later
#include "software_market_world_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
Json wire(const SessionState &state, const ContentSet &content) {
    const auto bytes = encodeSessionRecord(state,content);
    return Json::parse(bytes.begin()+8,bytes.end()-4).at("state");
}
void authenticate(GameSession &game, const ContentSet &content) {
    auto route = game.prepareConnection({"127.0.0.1","128.185.0.8"},true,content);
    game.commitConnection(route);
    auto login = game.prepareAuthentication("Agent","advance-private-marker");
    require(login.has_value(),"Advance fixture login failed"); game.commitAuthentication(*login);
}
void run(const ContentSet &content, const fs::path &root) {
    const auto home=root/"profiles"; fs::create_directory(home);
    OnboardingProfile profile{{"Agent","advance-private-marker"},{3,true},
        OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)};
    OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),"Cannot create advance profile");
    profile.stage=OnboardingProfile::Stage::GatewayConnected;
    SessionStorage storage(home); GameSession game;
    auto opening=prepareSession(storage,content,profile,[&](auto token) {
        return createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345),token);
    });
    game.publish(opening,content); game.state()->bootComplete=true;
    Test::addFinancialMarketWorld(*game.state()); game.save(storage,content);
    auto ready=prepareSession(storage,content,profile,{}); game.publish(ready,content); authenticate(game,content);
    auto baseline=*game.state(); baseline.uplinkRating=10;
    auto offer=SessionMissionOffer{baseline.missions.front(),baseline.date,baseline.missions.front().details,1,1};
    offer.mission.id=2; offer.mission.contactTerms=SessionMissionContact{111,{},{},{}};
    offer.mission.links={"128.185.0.4"};
    offer.mission.codes={{"128.185.0.4","NAME:'advance', CODE:'grant-code'"}};
    auto other=offer; other.mission.id=3;
    baseline.missionBoard=SessionMissionBoard{4,{offer,other}};
    std::erase(baseline.links,"128.185.0.4");
    for(auto &host:baseline.hosts) if(host.address=="128.185.0.4")host.display=0;
    Json cases; std::ifstream(root/"cases.json")>>cases; Json output=Json::array();
    for(const auto &test:cases) {
        game.interruptMissionContact();
        const auto generation=game.state()->generation;
        *game.state()=baseline; auto &state=*game.state(); state.generation=generation;
        state.account.balance=test.value("balance",0);
        state.missionBoard->offers.front().mission.payment=test.value("payment",-101);
        state.missionBoard->offers.front().mission.paymentStatus=test.value("status",2);
        if(test.value("full",false)) while(state.missions.size()<255) {
            auto mission=state.missions.front(); mission.id=state.missionBoard->nextMissionId++;
            state.missions.push_back(std::move(mission));
        }
        for(unsigned i=0;i<test.value("logs",0u);++i)
            state.account.logs.append({state.date,"unknown","Agent",1,0,
                {std::string(missionBoardTarget),"org.hackerelite.base:mail.payment.description",{}}});
        state.validate(content);
        const bool contact=test.at("flow")=="contact";
        if(contact) {
            auto start=game.prepareMissionContact(2,content);
            require(start.outcome()==MissionContactOutcome::Eligible,"Advance Contact unavailable");
            game.commitMissionContact(start);
        }
        const auto before=state; Json actual;
        try {
            const auto publish=[&](auto &pending, auto commit) {
                const auto prepared=pending.state();
                require(state.sameWorld(before),"Advance preparation changed the live world");
                actual["after"]=wire(prepared,content);
                if(test.value("stale",false)) {
                    SessionRandom changedRandom(state.randomSeed);
                    changedRandom.draw(0, 0);
                    state.randomSeed = changedRandom.state();
                    const auto changed=state;
                    bool rejected=false; try{commit(pending);}catch(const std::exception &){rejected=true;}
                    require(rejected && state.sameWorld(changed),"Stale advance published a balance, assignment or fine");
                    actual["stale"]=true; return;
                }
                if(test.value("save_before",false))game.save(storage,content);
                const auto *bank=&*state.findHost("128.185.0.4")->files;
                commit(pending);
                require(state.sameWorld(prepared) && &*state.findHost("128.185.0.4")->files==bank,
                    "Advance publication lost its candidate or replaced a borrowed file bank");
                require(state.links.front()=="128.185.0.4" && state.findHost("128.185.0.4")->display==1 &&
                    std::ranges::find(state.codes,offer.mission.codes.front())!=state.codes.end(),"Advance lost assignment grants");
                if(test.value("reload",false)) {
                    game.save(storage,content); const auto saved=state;
                    auto restored=prepareSession(storage,content,profile,{}); game.publish(restored,content);
                    require(game.state()->missions==saved.missions && game.state()->missionBoard==saved.missionBoard &&
                        game.state()->account==saved.account && game.state()->randomSeed==saved.randomSeed &&
                        game.state()->worldSchedule==saved.worldSchedule && !game.missionContactId(),
                        "Reopening changed an advance, fine, ID, RNG or saved daily phase");
                    authenticate(game,content);
                }
            };
            if(contact) {
                auto pending=game.prepareMissionContactQuestion(MissionContactQuestion::Agree);
                require(pending.outcome()==MissionContactOutcome::Agreed,"Contact did not agree");
                publish(pending,[&](auto &change){game.commitMissionContact(change);});
            } else {
                auto pending=game.prepareMissionAdmission(2,content);
                require(pending.outcome()==MissionAdmissionOutcome::Accepted,"Automatic advance did not accept");
                publish(pending,[&](auto &change){game.commitMissionAdmission(change);});
            }
        } catch(const std::exception &error) {
            require(game.state()->sameWorld(before),"Failed advance changed live money, grants, mission ID or RNG");
            require(std::string_view(error.what()).find("advance-private-marker")==std::string_view::npos,"Private advance error escaped");
            actual={{"error",true}};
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
        if(argc!=4 && argc!=5)return 2;
        const IcuData data{fs::path(argv[1])}; std::vector<fs::path> packs{fs::path(argv[2])};
        if(argc==5)packs.emplace_back(argv[4]); const auto content=ContentSet::load(packs,&data);
        run(content,fs::path(argv[3])); return 0;
    } catch(const std::exception &error) {std::cerr<<error.what()<<'\n';return 1;}
}
