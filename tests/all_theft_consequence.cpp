// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "game/mission_generation.h"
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
void require(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }
SessionState world(const ContentSet &content) {
    OnboardingProfile profile{{"Agent","theft-consequence-private-key"},{3,true},
        OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    auto state = createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addCompanyWorld(state);
    state.population = SessionPopulation{2,{{1,"NPC Owner",Test::companyPublic,Test::companyPublic,Test::companyPublic,
        30,0,0,true,SessionAgentFacts{"Npc"}, {.uplink=7}}}, {}};
    state.missionBoard = SessionMissionBoard{2,{}};
    state.news = std::vector<SessionNews>{{state.date+500,17,"old"," ",std::string("Earlier"),{}},
        {state.date-1,18,"older","",std::string("Older"),SessionNewsText{std::string{}}}};
    for(auto &computer:state.companyWorld->computers) computer.logs.emplace();
    state.generation=1;
    return state;
}
void run(const std::filesystem::path &data,const std::filesystem::path &base,const std::filesystem::path &root) {
    IcuData icu(data);
    const auto content=ContentSet::load({base},&icu);
    Json cases;std::ifstream(root/"cases.json")>>cases;
    const auto original=world(content);
    Json results=Json::array();
    for(const auto &test:cases) {
        auto state=original;
        auto &sourceHost=*std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address);
        sourceHost.recentHacks={test.value("recent",0),INT32_MIN,INT32_MAX};
        const auto sourceAddress=sourceHost.address;
        const auto traceAddress=test.value("distinct",false)?Test::companyPublic:Test::companyInternal;
        // The first link determines investigation identity independently of news.
        if(test.value("distinct",false)) {
            auto employer=state.companyWorld->companies.front();
            employer.name="Trace Employer";employer.mailbox="internal@Trace Employer.net";
            state.companyWorld->companies.front().publicHost.clear();
            state.companyWorld->companies.push_back(employer);
            auto &trace=*std::ranges::find(state.companyWorld->computers,Test::companyPublic,&SessionComputer::address);
            trace.company=employer.name;
            auto &traceHost=*std::ranges::find(state.hosts,Test::companyPublic,&SessionHost::address);
            traceHost.recentHacks={3,17,-7};
            traceHost.owner.arguments["company"]=employer.name;
        }
        state.randomSeed=test.value("seed",1u);
        if(test.value("unknown",false)) state.news.reset();
        if(test.value("full",false)) state.news->resize(4096,state.news->front());
        auto mission=state.missions.front();mission.type=1;mission.data="ALL";mission.target=sourceAddress;
        mission.links=test.value("missing_link",false)?std::vector<std::string>{}:std::vector<std::string>{traceAddress};
        mission.allFileTheft=AllFileTheftObjective{state.account.bank,2,test.value("total",123),test.value("category",std::string("SOFTWARE"))};
        if(test.value("missing_source",false)) mission.target=state.hosts.front().address;
        if(test.value("missing_objective",false)) mission.allFileTheft.reset();
        if(test.value("deletion",false)) { mission.type=2; mission.allFileTheft.reset(); }
        const auto captured=mission;
        const auto before=state;
        try { state.validate(content); }
        catch (...) { throw std::runtime_error("Invalid theft fixture: "+test.dump()); }
        std::optional<ContentSet> replacement;
        if(test.contains("provider")) replacement.emplace(ContentSet::load({base,root/test.at("provider").get<std::string>()},&icu));
        const auto &selected=replacement?*replacement:content;
        auto cancellation=std::make_shared<std::atomic_bool>(test.value("cancelled",false));
        unsigned reads=0;
        const MissionGenerationSource words=[&](std::string_view key) {
            ++reads;require(key=="data/wordlist.txt","Unexpected theft consequence resource");
            if(test.value("cancel_after_news",false))cancellation->store(true);
            if(test.value("empty_words",false))return std::vector<std::uint8_t>{};
            const std::string text="amber\nbirch\ncedar\ndawn\nember\n";
            return std::vector<std::uint8_t>(text.begin(),text.end());
        };
        std::unique_ptr<MissionGeneration> rule;
        Json value;
        const auto actor=test.value("npc",true)?std::optional<PersonId>{1}:std::nullopt;
        try {
            rule=std::make_unique<MissionGeneration>(selected,cancellation);
            const auto candidate=rule->fileCompleted(state,mission,actor,words);
            const auto &after=candidate.state;
            require(rule->checkActive(),"Valid consequence retired its rule");
            require(after.news.has_value()==state.news.has_value(),"Consequence invented news history");
            if(state.news) {
                const auto n=state.news->size();
                require(after.news->size()>=n&&std::equal(state.news->begin(),state.news->end(),after.news->end()-n),
                        "Consequence changed prior news order or values");
            }
            value={{"outcome",int(candidate.result.outcome)},{"seed",std::get<std::uint32_t>(after.randomSeed.value())},
                {"published",candidate.result.newsPublished},{"reported",candidate.result.reported},
                {"news_count",after.news?after.news->size():0},{"reads",reads}};
            if(candidate.result.newsPublished) {
                const auto &news=after.news->front();
                value["news"]={{"date",news.date},{"type",news.type},{"data1",news.data1},{"data2",news.data2},
                    {"headline",formatSessionText(selected,"en",std::get<SessionText>(news.headline))},
                    {"details",formatSessionText(selected,"en",std::get<SessionText>(*news.details))}};
            }
            if(!replacement) {
                auto deletion=mission;deletion.type=2;deletion.allFileTheft.reset();
                const auto twin=MissionGeneration(content).fileCompleted(state,deletion,actor,words);
                auto stripped=after;stripped.news=state.news;
                require(stripped.sameWorld(twin.state)&&candidate.result.outcome==twin.result.outcome&&
                    candidate.result.mission==twin.result.mission&&!candidate.result.reported,
                    "Theft news changed completion-factory RNG, grants, offers or unrelated facts");
                if(candidate.result.mission) {
                    const auto &job=std::ranges::find(after.missionBoard->offers,candidate.result.mission,
                        [](const auto &offer){return offer.mission.id;})->mission;
                    require(job.target==traceAddress&&job.links.front()==traceAddress,
                            "Theft investigation used the news source instead of the first link");
                }
            }
            if(test.value("save",false)) {
                const auto bytes=encodeSessionRecord(after,selected);
                require(decodeSessionRecord(bytes,state.profile,selected).sameWorld(after),
                        "Theft news, trace offer or temporary account changed on restore");
            }
        }catch(const std::exception &error) {
            require(std::string_view(error.what()).find("theft-consequence-private-marker")==std::string_view::npos,
                    "Private consequence failure escaped");
            require(!rule || !rule->checkActive(),"Failed consequence did not retire its rule");
            value={{"error",true}};
        }
        require(state.sameWorld(before)&&mission==captured,"Consequence changed borrowed world or objective");
        results.push_back(std::move(value));
    }
    std::cout<<Json{{"date",original.date},{"results",results}}.dump()<<'\n';
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        if(argc!=4&&argc!=5)return 2;
        if(argc==5)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        run(argv[1],argv[2],argv[3]);return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
