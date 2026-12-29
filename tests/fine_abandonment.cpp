// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "lua_json_scenario.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

using namespace HackerElite;
namespace {
using Json=nlohmann::json;
namespace fs=std::filesystem;
void require(bool value,const char *why){if(!value)throw std::runtime_error(why);}
Json run(const ContentSet &content,const fs::path &root, bool includeReason) {
    Json cases;std::ifstream(root/"cases.json")>>cases;Json output=Json::array();
    for(const auto &test:cases) {
        const auto home=root/("profile-"+std::to_string(output.size()));fs::create_directory(home);
        OnboardingProfile profile{{"Agent","fine-abandon-private"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)};
        OnboardingProfiles profiles(home);require(profiles.create(profile).succeeded()&&profiles.complete(profile).succeeded(),"Cannot create profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        auto token=std::make_shared<std::atomic_bool>(false);
        auto opening=prepareSession(SessionStorage(home),content,profile,[&](ScriptCancellation cancel){
            return createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345),cancel);
        },token);
        GameSession game;game.publish(opening,content);auto &state=*game.state();state.bootComplete=true;
        auto &mission=state.missions.front();const auto id=mission.id;
        if(!test.value("ordinary",false)) {
            mission.type=20;mission.data.clear();mission.displayFile.clear();
            mission.fine=FineObjective{{mission.target,INT32_MIN},"Captured old payer",test.value("amount",500),1,mission.description};
        }
        mission.difficulty=test.value("difficulty",0u);mission.payment=900;mission.paymentStatus=2;
        state.uplinkRating=test.value("rank",1u);state.mail->uplinkScore=test.value("score",1);state.creditRating=16;
        if(test.value("unknown_gateway",false))state.gateway.instanceId.reset();
        if(test.value("no_schedule",false))state.worldSchedule.reset();
        if(test.value("full_queue",false))while(state.worldSchedule->events.size()<256)
            state.worldSchedule->insertLegal(arrestEventName,state.date+100000,{"Captured",mission.details,{},{}});
        if(test.value("last_sequence",false))state.worldSchedule->nextSequence=UINT64_MAX;
        if(test.value("full_inbox",false))while(state.messages.size()<256){auto m=state.messages.front();m.id=state.mail->nextMessageId++;state.messages.push_back(std::move(m));}
        if(test.value("last_message",false))state.mail->nextMessageId=UINT32_MAX;
        const auto before=state;const auto bytes=encodeSessionRecord(state,content);
        if(test.value("cancelled",false))token->store(true);
        try {
            auto pending=game.prepareMissionAbandonment(id);
            require(encodeSessionRecord(state,content)==bytes,"Abandonment preparation changed live state");
            const auto after=pending.state();
            require(after.missions.empty()&&after.account==before.account&&after.financial==before.financial&&
                after.links==before.links&&after.gateway==before.gateway&&after.hosts==before.hosts&&
                after.randomSeed==before.randomSeed&&after.date==before.date&&
                after.neuromancerRating==before.neuromancerRating&&after.mail->neuromancerScore==before.mail->neuromancerScore,
                "Fine failure changed rewards, evidence, links, gateway, clock or RNG");
            if(test.value("stale",false)) {
                ++state.worldSchedule->nextSequence;const auto changed=encodeSessionRecord(state,content);
                bool rejected=false;try{game.commitMailSend(pending);}catch(...){rejected=true;}
                require(rejected&&encodeSessionRecord(state,content)==changed,"Stale queue was overwritten");
                --state.worldSchedule->nextSequence;output.push_back({{"stale",true}});continue;
            }
            Json events=Json::array(),subjects=Json::array();
            if(after.worldSchedule)for(const auto &event:after.worldSchedule->events)
                if(event.sequence>=before.worldSchedule->nextSequence) {
                    require(event.seizure.has_value(),"Unexpected default refusal kind");
                    Json observed{{"kind",worldEventKindName(Test::legacyFixtureEventKind(event))}, {"offset",event.date-before.date},
                        {"gateway",event.seizure->gatewayId},{"name",event.seizure->name},
                        {"amount",std::get<std::int64_t>(event.seizure->reason.arguments.at("amount"))}};
                    if (includeReason) {
                        observed["producer"] = event.seizure->reason.behavior;
                        observed["reason"] = event.seizure->reason.key;
                    }
                    events.push_back(std::move(observed));
                }
            for(std::size_t i=before.messages.size();i<after.messages.size();++i)
                subjects.push_back(formatSessionText(content,"en",after.messages[i].subject));
            const auto &failure=after.messages.back();
            Json result{{"score",after.mail->uplinkScore},{"rank",after.uplinkRating},{"credit",after.creditRating},
                {"subjects",subjects},{"sender",failure.sender},{"body",formatSessionText(content,"en",failure.body)},{"events",events}};
            game.commitMailSend(pending);require(state.sameWorld(after),"Mail publication lost refusal queue or effects");
            bool repeated=false;try{(void)game.prepareMissionAbandonment(id);}catch(...){repeated=true;}
            require(repeated&&state.sameWorld(after),"Repeated abandonment changed state");
            const auto saved=encodeSessionRecord(state,content);require(decodeSessionRecord(saved,profile,content).sameWorld(state),"Failure candidate did not round trip");
            if(test.value("reload",false)) {
                game.save(SessionStorage(home),content);auto restored=prepareSession(SessionStorage(home),content,profile,{});
                require(restored.state()->worldSchedule==state.worldSchedule&&restored.state()->messages==state.messages,"Opening regenerated refusal requests/mail");
            }
            output.push_back(std::move(result));
        }catch(const ScriptError &error) {
            require(encodeSessionRecord(state,content)==bytes,"Script error published partial refusal");
            output.push_back({{"error",true},{"failure",int(error.reason)}});
        }catch(const std::exception &) {
            require(encodeSessionRecord(state,content)==bytes,"Error published partial refusal");output.push_back({{"error",true}});
        }
    }
    return output;
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        require(argc==4||argc==5,"Expected DATA BASE ROOT [REPLACEMENT]");
        Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        const IcuData data{fs::path(argv[1])};
        std::vector<fs::path> packs{fs::path(argv[2])};if(argc==5)packs.emplace_back(argv[4]);const auto content=ContentSet::load(packs,&data);
        const fs::path root(argv[3]);
        const auto scenario = root / "scenario.lua";
        const bool check = fs::exists(scenario);
        const auto results = run(content, root, check);
        if (check) Test::checkJsonScenario(scenario, results);
        std::cout << results.dump() << '\n';
        return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
