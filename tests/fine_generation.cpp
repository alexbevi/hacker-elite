// SPDX-License-Identifier: GPL-3.0-or-later
#include "financial_world_fixture.h"
#include "game/fine_generation.h"
#include "game/world_limits.h"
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
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
Json wire(const SessionState &state, const ContentSet &content) {
    const auto bytes = encodeSessionRecord(state, content);
    return Json::parse(bytes.begin()+8, bytes.end()-4).at("state");
}
void run(const ContentSet &content, const fs::path &root) {
    Json cases; std::ifstream(root/"cases.json") >> cases;
    Json output = Json::array();
    for (const auto &test : cases) {
        OnboardingProfile profile{{"Agent", "fine-private-password"}, {3,true},
            OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
        auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
        Test::addFinancialWorld(state); state.missionBoard = SessionMissionBoard{2,{}}; state.generation=1;
        if(test.value("inspect",false)) {
            std::ifstream input(root/"candidate.state",std::ios::binary);
            const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
            const auto restored=decodeSessionRecord(bytes,state.profile,content);
            require(encodeSessionRecord(restored,content)==bytes,"Inspection rewrote captured fine facts or identity");
            output.push_back({{"inspected",wire(restored,content)}});continue;
        }
        auto &computers = state.companyWorld->computers;
        const auto names=test.value("names", std::vector<std::string>{"Middle","Zebra","Apple"});
        for(std::size_t i=0;i<computers.size();++i) {
            computers[i].name=names.at(i);
            std::ranges::find(state.hosts,computers[i].address,&SessionHost::address)->targetable=true;
        }
        if(test.value("large",false))while(state.hosts.size()<maxWorldHosts) {
            const auto index=state.hosts.size();const auto address="172.30.0."+std::to_string(index);
            auto host=state.hosts.front();host.address=address;host.targetable=true;state.hosts.push_back(std::move(host));
            auto computer=computers.front();computer.address=address;computer.name="Tree "+std::to_string(1000+index);
            computers.push_back(std::move(computer));
        }
        for(std::size_t i=0;i<computers.size();++i) {
            if(test.value("offline",-1)==int(i))computers[i].running=false;
            if(test.value("closed",-1)==int(i)||test.value("all_closed",false))computers[i].externallyOpen=false;
            if(test.value("untargetable",-1)==int(i)||test.value("all_untargetable",false))
                std::ranges::find(state.hosts,computers[i].address,&SessionHost::address)->targetable=false;
        }
        if(test.value("government",-1)>=0) {
            state.companyWorld->companies.push_back({"Government",{},{},0,0,0,0,false});
            computers.at(test["government"].get<std::size_t>()).company="Government";
        }
        if(test.value("empty",false)||test.value("unknown_bank",false)) {
            state.financial->people.clear();computers[2].running=false;
            if(test.value("unknown_bank",false))state.financial->banks.erase(state.financial->banks.begin());
            else {state.financial->banks[0].accounts=FinancialBank{};computers[1].records={};}
        }
        if(test.value("no_banks",false))for(auto &computer:computers)computer.running=false;
        if(test.value("singleton",false))computers[2].running=false;
        if(test.value("long_payer",false))state.population->people[0].name=std::string(64,'p');
        if(test.contains("payer_name"))state.population->people[0].name=test["payer_name"].get<std::string>();
        if(test.value("negative_accounts",false)) {
            FinancialBank accounts(0);computers[1].records={};
            state.financial->people[0].accounts.clear();state.financial->people[1].accounts.clear();
            for(const auto number:{INT32_MIN,0,INT32_MAX}) {
                const auto person=number==INT32_MAX?9u:7u;
                accounts.insert({number,OwnedFinancialAccount{person,0,0,{}}});
                const auto key=std::to_string(number);
                computers[1].records.insertSorted({{"Name",key},{"Password","fine-private-password"},
                    {"Security","3"},{"Account Number",key}},"Name");
                state.financial->people[person==7?0:1].accounts.push_back({Test::companyInternal,number});
            }
            state.financial->banks[0].accounts=std::move(accounts);
        }
        if(test.value("full",false))while(state.missions.size()<256){auto m=state.missions.front();m.id=state.missionBoard->nextMissionId++;state.missions.push_back(std::move(m));}
        if(test.value("exhausted",false))state.missionBoard->nextMissionId=std::uint64_t(UINT32_MAX)+1;
        if(test.value("last_id",false))state.missionBoard->nextMissionId=UINT32_MAX;
        if(test.contains("order")) {
            const auto original=computers;computers.clear();
            for(const auto &index:test["order"])computers.push_back(original.at(index.get<std::size_t>()));
        }
        state.randomSeed=test.at("seed").get<std::uint32_t>();
        try {state.validate(content);}
        catch(const std::exception &error){throw std::runtime_error("Fine fixture "+std::to_string(output.size())+": "+error.what());}
        const auto before=wire(state,content);
        FineGenerationRequest request{test.value("npc",false)?SessionActorReference(PersonActor{7}):SessionActorReference(PlayerActor{}),
            "Fixture Company",test.value("amount",500),test.value("due",state.date+604800),state.missions.front().description};
        if(test.value("unknown_actor",false))request.payer=PersonActor{999};
        if(test.value("unknown_company",false))request.company="Unknown company";
        auto cancellation=std::make_shared<std::atomic_bool>(test.value("cancelled",false));
        Json actual;
        Debug::configure(test.value("diagnostics",false)?Debug::Configuration{1,
            std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Scripts)}:Debug::Configuration{});
        try {
            const auto fine=generateFine(content,state,request,cancellation);
            const auto repeat=generateFine(content,state,request);
            require(fine.mission==repeat.mission&&fine.randomSeed==repeat.randomSeed,"Fine query retained hidden state");
            Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
            const auto logged=generateFine(content,state,request);
            Debug::configure({});
            require(logged.mission==fine.mission&&logged.randomSeed==fine.randomSeed,"Diagnostics changed fine generation");
            auto after=state;
            if(after.missions.size()==256)after.missions.back()=fine.mission;
            else after.missions.push_back(fine.mission);
            ++after.missionBoard->nextMissionId;after.randomSeed=fine.randomSeed;
            const auto bytes=encodeSessionRecord(after,content);
            if(test.value("save_candidate",false)) {
                std::ofstream file(root/"candidate.state",std::ios::binary);
                file.write(reinterpret_cast<const char *>(bytes.data()),std::streamsize(bytes.size()));
                require(bool(file),"Could not write synthetic fine candidate");
            }
            require(decodeSessionRecord(bytes,state.profile,content).sameWorld(after),"Fine candidate lost captured facts on reload");
            const auto encoded=wire(after,content);
            actual={{"mission",encoded["missions"].back()},{"seed",std::get<std::uint32_t>(fine.randomSeed.value())},
                {"description",formatSessionText(content,"en",fine.mission.description)},
                {"details",formatSessionText(content,"en",fine.mission.details)}};
        } catch(const ScriptError &error) {
            require(std::string_view(error.what()).find("private-fine-error")==std::string_view::npos,"Private script error escaped");
            actual={{"error",true},{"failure",int(error.reason)}};
        } catch(const std::exception &error) {
            require(std::string_view(error.what()).find("private-fine-error")==std::string_view::npos,"Private generation error escaped");
            actual={{"error",true}};
        }
        require(wire(state,content)==before,"Fine factory changed input world, grants, money or RNG");
        output.push_back({{"before",before},{"actual",actual}});
    }
    std::cout<<output.dump()<<'\n';
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        require(argc==4||argc==5,"Expected DATA BASE ROOT [REPLACEMENT]");
        const IcuData data{fs::path(argv[1])};std::vector<fs::path> packs{fs::path(argv[2])};
        if(argc==5)packs.emplace_back(argv[4]);
        const auto content=ContentSet::load(packs,&data);run(content,fs::path(argv[3]));return 0;
    } catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
