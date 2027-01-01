// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "lua_json_scenario.h"
#include "administrator_world_fixture.h"
#include "game/fine_expiry.h"
#include "game/fine_failure.h"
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
constexpr std::string_view fineFailureTarget = "hacker-elite:missions.fine-failure";
using Json=nlohmann::json;
namespace fs=std::filesystem;
std::string stage;
void require(bool value,const char *why){if(!value)throw std::runtime_error(why);}
SessionState fixture(const ContentSet &content,const Json &test) {
    OnboardingProfile profile{{"Agent","fine-expiry-private"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    auto state=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addAdministratorWorld(state);for(auto &company:state.companyWorld->companies)company.administrator="";
    state.population->people[0].ratings.uplink=0;state.news.emplace();state.gateway.instanceId=INT32_MIN;
    state.date=test.value("now",100000u);state.worldSchedule.emplace();state.loanInterestNext=200000u;
    state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
    const auto ordinary=state.missions.front();state.missions.clear();std::uint32_t id=1;
    for(const auto &row:test.value("missions",Json::array())) {
        auto mission=ordinary;mission.id=id++;
        if(!row.is_null()) {
            mission.type=20;mission.data.clear();mission.displayFile.clear();mission.target=Test::companyInternal;
            mission.fine=FineObjective{{Test::companyInternal,50},"Captured old payer",row.value("amount",500),row.value("due",1u),ordinary.description};
            mission.difficulty=17;mission.payment=900;mission.paymentStatus=2;
        }
        state.missions.push_back(std::move(mission));
    }
    state.missionBoard=SessionMissionBoard{id,{}};
    if(test.value("last_id",false)&&!state.missions.empty()) {
        state.missions.back().id=UINT32_MAX;state.missionBoard->nextMissionId=std::uint64_t(UINT32_MAX)+1;
    }
    if(test.value("unknown_gateway",false))state.gateway.instanceId.reset();
    if(test.value("agent",false))state.population->people[0].agent=SessionAgentFacts{"Captured alias"};
    if(test.value("no_schedule",false))state.worldSchedule.reset();
    if(test.value("full",false)||test.contains("capacity"))while(state.worldSchedule->events.size()<test.value("capacity",255u))
        state.worldSchedule->insertLegal(shootingEventName,1,{"Saved unrelated",ordinary.description,{},{}});
    if(test.value("last_sequence",false))state.worldSchedule->nextSequence=UINT64_MAX-1;
    if(test.value("receipt",false)||test.value("malformed_receipt",false)) {
        auto &bank=state.financial->banks.front().accounts;auto entries=bank.entries();
        auto &account=std::get<OwnedFinancialAccount>(entries.front().value);
        AccessLog receipt{state.date,"ignored","ignored",7,0,{std::nullopt,std::string("500"),std::string("Captured old payer")}};
        if(test.value("malformed_receipt",false))receipt.data[1].reset();
        account.logs.append(std::move(receipt));bank=FinancialBank::restore(std::move(entries),bank.previousNumber());
    }
    state.validate(content);return state;
}
Json describe(const ContentSet &content,const WorldEvent &event) {
    const auto &reason=event.seizure?event.seizure->reason:event.legal->reason;
    const auto wrapped=event.seizure?event.seizure->wrappedDate:event.legal->wrappedDate;
    require(reason.behavior==fineFailureTarget,"Fine reason lost selected producer authority");
    return {{"kind",worldEventKindName(Test::legacyFixtureEventKind(event))},{"date",event.date},{"sequence",event.sequence},
        {"name",event.seizure?event.seizure->name:event.legal->name},{"reason",formatSessionText(content,"en",reason)},
        {"wrapped",wrapped?Json(*wrapped):Json(nullptr)}, {"gateway",event.seizure?Json(event.seizure->gatewayId):Json(nullptr)},
        {"address",event.legal&&event.legal->address?Json(*event.legal->address):Json(nullptr)}};
}
SessionState prepareExpiryCandidate(const ContentSet &content, const SessionState &source,
                                    ScriptCancellation cancellation = {}) {
    auto candidate = source;
    require(candidate.worldSchedule.has_value(), "Fine expiry fixture needs a queue");
    auto schedule = std::move(*candidate.worldSchedule);
    candidate.worldSchedule.reset();
    schedule.selectInsertion(content);
    FineExpiryEffects effects(content, candidate, schedule, std::move(cancellation));
    effects.run("hacker-elite:missions.fine-expiry-flow", "fine-expiry-flow-v1");
    candidate.worldSchedule = std::move(schedule);
    candidate.validate(content);
    return candidate;
}

Json run(const ContentSet &content,const fs::path &root) {
    Json cases;std::ifstream(root/"cases.json")>>cases;Json output=Json::array();
    for(const auto &test:cases) {
        stage="case "+std::to_string(output.size())+" fixture";
        const auto state=fixture(content,test);stage="case "+std::to_string(output.size())+" source encoding";const auto bytes=encodeSessionRecord(state,content);
        auto cancellation=std::make_shared<std::atomic_bool>(test.value("cancelled",false));Json result;
        try {
            if(test.value("deadline",false)) {
                const auto date = fineExpiryDeadline(content, "hacker-elite:missions.fine-expiry",
                    test.value("previous", state.date), test.value("initial", false), cancellation);
                result = {{"date", date}};
            } else {
                const auto after=prepareExpiryCandidate(content,state,cancellation);Json events=Json::array(),remaining=Json::array();
                for(const auto &event:after.worldSchedule->events)if(event.sequence>=state.worldSchedule->nextSequence)events.push_back(describe(content,event));
                for(const auto &mission:after.missions)remaining.push_back(mission.id);
                auto isolated=after;isolated.missions=state.missions;isolated.worldSchedule=state.worldSchedule;
                require(isolated.sameWorld(state),"Overdue fine changed ratings, rewards, mail, evidence, RNG or another owner");
                for(const auto &old:state.worldSchedule->events) {
                    const auto found=std::ranges::find(after.worldSchedule->events,old.sequence,&WorldEvent::sequence);
                    require(found!=after.worldSchedule->events.end()&&*found==old,"Fine expiry changed an existing event");
                }
                require(after.worldSchedule->nextSequence==state.worldSchedule->nextSequence+events.size(),"Fine queue allocation differs");
                const auto restored=decodeSessionRecord(bytes,state.profile,content);
                require(prepareExpiryCandidate(content,restored).sameWorld(after),"Saved input changed expiry continuation");
                const auto saved=encodeSessionRecord(after,content);
                require(decodeSessionRecord(saved,state.profile,content).sameWorld(after),"Fine requests/removals did not round trip");
                Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
                require(prepareExpiryCandidate(content,state).sameWorld(after),"Diagnostics changed fine expiry");Debug::configure({});
                Json expired=Json::array();
                for(const auto &mission:state.missions)if(std::ranges::find(after.missions,mission.id,&SessionMission::id)==after.missions.end())expired.push_back(mission.id);
                result={{"expired",expired},{"remaining",remaining},{"events",events}};
            }
        } catch(const ScriptError &error) {
            require(std::string_view(error.what()).find("fine-expiry-private")==std::string_view::npos,"Private fine expiry failure escaped");
            result={{"error",true},{"failure",int(error.reason)}};
        } catch(const std::exception &error) {
            require(std::string_view(error.what()).find("fine-expiry-private")==std::string_view::npos,"Private fine failure escaped");result={{"error",true}};
        }
        Debug::configure({});require(encodeSessionRecord(state,content)==bytes,"Fine query changed its source world");output.push_back(std::move(result));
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
        require(argc==4||argc==5,"Expected DATA BASE ROOT [REPLACEMENT]");const IcuData data{fs::path(argv[1])};
        std::vector<fs::path> packs{fs::path(argv[2])};if(argc==5)packs.emplace_back(argv[4]);const auto content=ContentSet::load(packs,&data);
        const fs::path root(argv[3]);
        const auto result = run(content, root);
        const auto scenario = root / "scenario.lua";
        if (fs::exists(scenario)) Test::checkJsonScenario(scenario, result);
        else std::cout << result.dump() << '\n';
        return 0;
    } catch(const std::exception &error){std::cerr<<stage<<": "<<error.what()<<'\n';return 1;}
}
