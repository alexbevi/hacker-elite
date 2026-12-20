// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "generated_offer_fixture.h"
#include "game/mission_generation.h"
#include "game/mission_board.h"
#include "game/mission_contact.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
constexpr std::string_view npc = "NPC Owner";
void require(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }
Json wire(const SessionState &state, const ContentSet &content) {
    const auto bytes = encodeSessionRecord(state,content);
    return Json::parse(bytes.begin()+8,bytes.end()-4).at("state");
}
SessionComputer &target(SessionState &state) {
    return *std::ranges::find(state.companyWorld->computers,Test::companyInternal,&SessionComputer::address);
}
SessionState world(const ContentSet &content) {
    OnboardingProfile profile{{"Agent","admission-private-key"},{3,true},
        OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    auto state = createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addCompanyWorld(state);
    state.population = SessionPopulation{3,{
        {1,std::string(npc),Test::companyPublic,Test::companyPublic,Test::companyPublic,30,0,0,true,SessionAgentFacts{"Npc"}, {.uplink=7}},
        {2,"Agent",Test::companyPublic,Test::companyPublic,Test::companyPublic,30,0,0,true,{}}}, {}};
    state.missionBoard = SessionMissionBoard{2,{}};
    state.news.emplace();
    for (auto &c : state.companyWorld->computers) c.logs.emplace();
    state.generation = 1;
    state.validate(content);
    return state;
}
Json counters(const SessionState &state) {
    const auto &value = state.findHost(Test::companyInternal)->recentHacks;
    return {value.recent,value.currentPeriod,value.previousPeriod};
}
Json pending(const SessionState &state) {
    Json result = Json::array();
    for (const auto &offer : state.missionBoard->offers)
        result.push_back({{"id",offer.mission.id},{"date",offer.date},{"type",offer.mission.type},
            {"hacker",offer.mission.traceHacker.value_or("")},
            {"first",offer.mission.links.empty() ? "" : offer.mission.links.front()}});
    return result;
}
void vectors(const ContentSet &content, const fs::path &root, bool logging) {
    Json cases; std::ifstream(root/"cases.json") >> cases;
    const auto original = world(content);
    const auto words = [&] {
        std::ifstream input(root/"words.txt",std::ios::binary);
        return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(input),{});
    }();
    Json results = Json::array();
    for (const auto &test : cases) {
        auto state = original;
        const auto hacker = test.value("hacker",std::string("PLAYER"));
        const MissionGenerationSource setupSource = [&](std::string_view name) {
            require(name=="data/wordlist.txt","Unexpected trace resource");return words;
        };
        if (test.value("duplicate",false) || test.value("assigned",false)) {
            target(state).security.action=9;
            state = MissionGeneration(content).computerHacked(state,Test::companyInternal,AccessLog{state.date,"","PLAYER"},setupSource).state;
            auto &offer=state.missionBoard->offers.back(); offer.date=test.value("old",false)?1:state.date;
            offer.mission.traceHacker=hacker;offer.mission.npcPriority=hacker=="PLAYER";
            if(test.value("other_target",false)) {offer.mission.target=Test::companyPublic;offer.mission.links={Test::companyPublic};}
            if(test.value("other_hacker",false)) offer.mission.traceHacker=std::string(npc);
            if(test.value("assigned",false)) {state.missions.push_back(offer.mission);state.missionBoard->offers.clear();}
        }
        target(state).security.type=test.at("type").get<std::int32_t>();
        target(state).security.action=test.at("action").get<std::int32_t>();
        state.randomSeed=test.at("seed").get<std::uint32_t>();
        if(test.value("wrap",false)) {
            auto at=std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address);
            at->recentHacks={INT32_MAX,INT32_MAX,17};
        }
        if(test.contains("collision")) target(state).addAccount({test.at("collision").get<std::string>(),"old-private-code",3});
        if(test.value("full_accounts",false))
            while(target(state).accounts().size()<256)
                target(state).addAccount({"account-"+std::to_string(target(state).accounts().size()),"old-private-code",3});
        if(test.value("full_records",false))
            while(target(state).records.entries().size()<RecordBank::maxRecords)
                target(state).records.append({{"Name","Data "+std::to_string(target(state).records.entries().size())}});
        if(test.value("full_board",false)) {
            auto m=state.missions.front();state.missionBoard->offers.clear();
            for(unsigned i=0;i<256;++i) {m.id=100+i;state.missionBoard->offers.push_back({m,state.date,m.description,0,0});}
            state.missionBoard->nextMissionId=356;
        }
        try { state.validate(content); }
        catch (...) { throw std::runtime_error("Invalid admission fixture at vector "+std::to_string(results.size())); }
        const auto before=wire(state,content);const auto originalRecord=encodeSessionRecord(state,content);
        Json names=Json::array();for(const auto &a:target(state).accounts())names.push_back(a.name);
        Json baseline{{"date",state.date},{"seed",std::get<std::uint32_t>(state.randomSeed.value())},{"recent",counters(state)},
            {"next",state.missionBoard->nextMissionId},{"pending",pending(state)},
            {"record_next",target(state).records.nextId()},{"record_count",target(state).records.entries().size()},
            {"account_count",target(state).accounts().size()},{"account_names",names}};
        unsigned reads=0;
        const MissionGenerationSource source=[&](std::string_view name) {
            ++reads;require(name=="data/wordlist.txt","Unexpected trace resource");
            if(test.value("empty_words",false))return std::vector<std::uint8_t>{};
            if(test.value("nul_words",false))return std::vector<std::uint8_t>{'a',0,'b'};
            return words;
        };
        MissionGeneration rule(content);
        Json actual;
        std::optional<TraceAdmissionCandidate> generated;
        try {
            if (test.value("completed",false)) {
                auto mission=state.missions.front();mission.type=2;mission.data="ALL";mission.links={Test::companyInternal};
                if(test.value("missing_link",false))mission.links.clear();
                generated=rule.fileCompleted(state,mission,hacker=="PLAYER"?std::nullopt:std::optional<PersonId>(1),source);
            } else generated=rule.computerHacked(state,Test::companyInternal,AccessLog{state.date,"",hacker},source);
        }
        catch(const std::exception &e) {
            require(std::string_view(e.what()).find("admission-private-marker")==std::string_view::npos,"Private admission failure escaped");
            actual={{"error",true}};
        }
        if(generated) {
            const auto &after=generated->state;auto remaining=wire(after,content);
            const auto &banks=before.at("company_world").at("computers");
            for(std::size_t i=0;i<banks.size();++i)
                if(banks[i].at("address")==Test::companyInternal)
                    remaining["company_world"]["computers"][i]["records"]=banks[i]["records"];
            for(std::size_t i=0;i<state.hosts.size();++i)
                if(state.hosts[i].address==Test::companyInternal) remaining["hosts"][i]["recent_hacks"]=before["hosts"][i]["recent_hacks"];
            remaining["mission_board"]=before.at("mission_board");remaining["random_state"]=before.at("random_state");
            remaining["news"]=before.at("news");
            require(remaining==before,"Investigation changed an unrelated world field");
            for(const auto &old:state.missionBoard->offers) {
                const auto found=std::ranges::find(after.missionBoard->offers,old.mission.id,[](const auto &o){return o.mission.id;});
                require(found!=after.missionBoard->offers.end()&&*found==old,"Investigation modified an existing offer");
            }
            const auto &oldRecords=target(state).records.entries();const auto &records=after.findComputer(Test::companyInternal)->records.entries();
            require(records.size()>=oldRecords.size()&&std::equal(oldRecords.begin(),oldRecords.end(),records.begin()),"Investigation changed existing records");
            Json added=Json::array();for(std::size_t i=oldRecords.size();i<records.size();++i)added.push_back({{"id",records[i].id},{"fields",records[i].fields}});
            Json offer=nullptr,texts=nullptr;
            if(generated->result.mission) {
                const auto afterWire=wire(after,content);
                for(const auto &item:afterWire["mission_board"]["offers"])if(item["mission"]["id"]==generated->result.mission)offer=item;
                const auto found=std::ranges::find(after.missionBoard->offers,generated->result.mission,[](const auto &o){return o.mission.id;});
                const auto &m=found->mission;
                require(m.traceReceiver && m.traceReceiver->empty(),
                    "New computer investigation omitted its known empty receiver");
                texts={{"description",formatSessionText(content,"en",m.description)},{"public",formatSessionText(content,"en",found->publicDetails)},
                    {"details",formatSessionText(content,"en",m.details)},{"employer",formatSessionText(content,"en",m.employer)}};
                require(MissionBoardRule(content).admit(0,*found).outcome==
                    (hacker=="PLAYER"?MissionAdmissionOutcome::Denied:MissionAdmissionOutcome::InsufficientRating),"Trace admission did not use captured hacker before rank");
                require(MissionContactRule(content).eligible(0,found->minimumRating,{},6,hacker)==
                    (hacker=="PLAYER"?MissionContactOutcome::Denied:MissionContactOutcome::InsufficientRating),
                    "Trace Contact did not check the captured hacker before rank");
            }
            actual={{"outcome",int(generated->result.outcome)},{"mission",generated->result.mission},{"reported",generated->result.reported},
                {"seed",std::get<std::uint32_t>(after.randomSeed.value())},{"recent",counters(after)},{"next",after.missionBoard->nextMissionId},
                {"pending",pending(after)},{"records",added},{"offer",offer},{"text",texts},{"reads",reads}};
            require(rule.checkActive(),"Valid admission retired the selected rule");
        }
        require(encodeSessionRecord(state,content)==originalRecord,"Investigation changed its borrowed input");
        if (test.value("verify_saved_admission", false)) {
            require(generated && generated->result.mission && generated->state.missionBoard->offers.size() == 1,
                    "The saved trace replay needs one generated investigation");
            const auto &mission = generated->state.missionBoard->offers.front().mission;
            require(mission.traceHacker == npc && !mission.npcPriority && mission.traceReceiver == "",
                    "The saved trace replay lost its generated non-Player suspect");
            const auto home = root / (logging ? "generated-trace-logged" : "generated-trace");
            Test::GeneratedOffer::verifySavedAdmission(content, generated->state, home);
        }
        results.push_back({{"before",baseline},{"actual",actual}});
    }
    std::cout<<results.dump()<<'\n';
}
void newsVectors(const ContentSet &content, const fs::path &root) {
    Json cases; std::ifstream(root/"cases.json") >> cases;
    const auto original=world(content);
    Json results=Json::array();
    for(const auto &test:cases) {
        auto state=original;
        target(state).name=test.at("name").get<std::string>();
        target(state).security.type=test.value("type",0);
        target(state).security.action=test.value("action",0);
        state.randomSeed=test.at("seed").get<std::uint32_t>();
        auto &host=*std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address);
        host.recentHacks.recent=test.at("recent").get<std::int32_t>();
        if(test.value("unknown",false))state.news.reset();
        else {
            state.news=std::vector<SessionNews>{{state.date,1,"10.20.30.41","","Earlier",{}},
                {state.date,18,"older-data","","Older",SessionNewsText{std::string{}}}};
            if(test.value("full",false))state.news->resize(4096,state.news->front());
        }
        const AccessLog incident{state.date-93500,"10.10.10.10",test.value("hacker",std::string("PLAYER")),4,2,{}};
        const auto before=encodeSessionRecord(state,content);
        MissionGeneration rule(content);Json result;
        try {
            const auto value=rule.computerHacked(state,Test::companyInternal,incident);
            const auto &after=value.state;
            require(decodeSessionRecord(encodeSessionRecord(after,content),state.profile,content).sameWorld(after),
                "Breach news changed on save round trip");
            const auto count=after.news?after.news->size():0;
            require(!after.news||!state.news||(count>=state.news->size()&&
                std::equal(state.news->begin(),state.news->end(),after.news->end()-state.news->size())),
                "Breach news changed prior order or entries");
            result={{"seed",std::get<std::uint32_t>(after.randomSeed.value())},{"published",value.result.newsPublished},{"count",count},
                {"date",after.date},{"incident",incident.date},{"outcome",int(value.result.outcome)},
                {"recent",after.findHost(Test::companyInternal)->recentHacks.recent}};
            if(value.result.newsPublished) {
                const auto &item=after.news->front();
                result["news"]={{"date",item.date},{"type",item.type},{"data1",item.data1},{"data2",item.data2},
                    {"headline",formatSessionText(content,"en",std::get<SessionText>(item.headline))},
                    {"details",formatSessionText(content,"en",std::get<SessionText>(*item.details))}};
            }
        } catch(const std::exception &error) {
            require(std::string_view(error.what()).find("news-private-marker")==std::string_view::npos,
                "Private news failure escaped");
            require(!rule.checkActive(),"Invalid news did not retire the selected admission owner");result={{"error",true}};
        }
        require(encodeSessionRecord(state,content)==before,"Breach news preparation changed its borrowed input");
        results.push_back(std::move(result));
    }
    std::cout<<results.dump()<<'\n';
}
} // namespace
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        require(argc>=4&&argc<=6,"Expected DATA BASE ROOT [--news] [--logging]");
        const IcuData data{fs::path(argv[1])};const auto content=ContentSet::load({fs::path(argv[2])},&data);
        const bool news=argc>=5&&fs::path(argv[4])=="--news";
        const bool logging = argc == (news ? 6 : 5);
        if(logging)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        if(news)newsVectors(content,fs::path(argv[3]));else vectors(content,fs::path(argv[3]),logging);return 0;
    } catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
