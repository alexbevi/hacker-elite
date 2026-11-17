// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/npc_mission_dispatch.h"
#include "game/session_random.h"
#include "debug/log.h"
#include <atomic>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
using Json=nlohmann::json;
void require(bool value,const char *why) {if(!value)throw std::runtime_error(why);}
template<class F> void rejects(F action) {
    try {action();}
    catch(const std::exception &e) {
        require(std::string_view(e.what()).find("npc-dispatch-private-marker")==std::string_view::npos,"Private NPC failure escaped");return;
    }
    throw std::runtime_error("Expected NPC dispatch rejection");
}
void vectors(const ContentSet &content,const fs::path &root) {
    Json inputs;std::ifstream(root/"vectors.json")>>inputs;Json output=Json::array();
    for(const auto &input:inputs) {
        std::vector<NpcInvestigator> people;
        for(const auto &p:input.at("people")) people.push_back({p.at("name").get<std::string>(),p.at("targetable").get<bool>(),
            p.at("rating").get<std::int32_t>(),p.at("status").is_null()?std::nullopt:std::optional(p.at("status").get<std::int32_t>())});
        std::vector<NpcMissionOffer> offers;
        for(const auto &o:input.at("offers")) offers.push_back({o.at("id").get<std::uint32_t>(),o.at("date").get<std::uint32_t>(),
            o.at("type").get<std::uint32_t>(),o.at("difficulty").get<std::uint32_t>(),o.at("minimum").get<std::int32_t>(),
            o.value("hacker",std::string{}),o.at("priority").get<bool>()});
        NpcMissionDispatchRule rule(content);NpcInvestigatorChoice agent{-1,input.at("seed").get<std::uint32_t>()};
        try {agent=rule.chooseAgent(people,agent.randomSeed);}
        catch(...) {require(!rule.checkActive(),"Failed NPC selection retained its owner");output.push_back({{"error","agent"}});continue;}
        NpcMissionChoice mission{0,0,agent.randomSeed};
        if(agent.person>=0)try {
            const auto &p=people[agent.person];mission=rule.chooseMission(offers,p.name,p.rating,input.at("now").get<std::uint32_t>(),
                input.at("notified").get<std::uint32_t>(),agent.randomSeed);
        }catch(...) {require(!rule.checkActive(),"Failed NPC assignment retained its owner");output.push_back({{"error","mission"}});continue;}
        require(rule.checkActive(),"Valid NPC selection retired its owner");
        output.push_back({{"person",agent.person},{"selected_seed",agent.randomSeed},{"mission",mission.mission},
            {"attempt",mission.attemptDate},{"seed",mission.randomSeed}});
    }
    std::cout<<output.dump()<<'\n';
}
void replacements(const IcuData &data,const fs::path &base,const fs::path &root) {
    const auto selected=[&](const char *name){return ContentSet::load({base,root/name},&data);};
    const std::vector<NpcInvestigator> people{{"Npc private actor",false,0,{}},{"Other",true,10,0}};
    const std::vector<NpcMissionOffer> offers{{42,100,6,7,7,"PLAYER",false},{43,100,1,2,0,"",false}};
    const auto custom=selected("custom");NpcMissionDispatchRule rule(custom);SessionRandom random(12345);random.draw(5,5);
    require(rule.chooseAgent(people,12345)==NpcInvestigatorChoice{0,12345}&&
        rule.chooseMission(offers,people[0].name,0,900000,800000,12345)==NpcMissionChoice{43,800017,random.state()}&&
        rule.nextDeadline(100,true)==117&&rule.nextDeadline(100)==117,"Custom NPC decisions fell back to native policy");
    const auto fresh=selected("fresh");NpcMissionDispatchRule freshRule(fresh);
    for(unsigned i=0;i<3;++i)require(freshRule.chooseAgent(people,12345)==NpcInvestigatorChoice{0,12345}&&
        freshRule.chooseMission(offers,people[0].name,0,900000,800000,12345)==NpcMissionChoice{42,800001,12345}&&
        freshRule.nextDeadline(100)==101,"NPC exports retained a Lua heap between calls");
    for(const auto name:{"feature","schema","signature","extra-export"})
        rejects([&]{const auto content=selected(name);NpcMissionDispatchRule failed(content);});
    for(const auto name:{"module","agent-index","agent-return","agent-host","agent-status","agent-late","agent-budget"}) {
        const auto content=selected(name);NpcMissionDispatchRule failed(content);
        rejects([&]{failed.chooseAgent(people,12345);});require(!failed.checkActive(),"Invalid NPC selection retained its owner");
        rejects([&]{failed.nextDeadline(100);});
    }
    for(const auto name:{"mission-index","mission-date","mission-duplicate","mission-return","mission-host","mission-late","mission-budget"}) {
        const auto content=selected(name);NpcMissionDispatchRule failed(content);
        rejects([&]{failed.chooseMission(offers,people[0].name,0,900000,800000,12345);});
        require(!failed.checkActive(),"Invalid NPC assignment retained its owner");
    }
    for(const auto name:{"cadence-host","cadence-equal","cadence-overflow"}) {
        const auto content=selected(name);NpcMissionDispatchRule failed(content);rejects([&]{failed.nextDeadline(100);});
        require(!failed.checkActive(),"Invalid NPC cadence retained its owner");
    }
    const auto baseContent=ContentSet::load({base},&data);NpcMissionDispatchRule native(baseContent);
    require(native.nextDeadline(100,true)==100&&native.nextDeadline(100)==28900,"Native NPC deadlines differ");
    auto invalid=people;invalid[1].name=invalid[0].name;rejects([&]{native.chooseAgent(invalid,12345);});
    invalid=people;invalid[0].name=std::string(1,char(255));rejects([&]{native.chooseAgent(invalid,12345);});
    auto badOffers=offers;badOffers[1].id=42;rejects([&]{native.chooseMission(badOffers,"Npc",1,100,100,12345);});
    rejects([&]{native.chooseMission(offers,"Npc",-1,100,100,12345);});rejects([&]{native.chooseAgent(people,0);});
    require(native.checkActive(),"Caller errors retired a healthy dispatch owner");
    NpcMissionDispatchRule overflow(baseContent);rejects([&]{overflow.nextDeadline(UINT32_MAX);});require(!overflow.checkActive(),"Overflow retained cadence owner");
    auto cancellation=std::make_shared<std::atomic_bool>(false);NpcMissionDispatchRule cancelled(baseContent,cancellation);
    cancellation->store(true);rejects([&]{cancelled.chooseAgent(people,12345);});cancellation->store(false);
    rejects([&]{cancelled.chooseAgent(people,12345);});
}
} // namespace
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        require(argc==4||argc==5,"Expected DATA BASE ROOT [--logging]");const IcuData data{fs::path(argv[1])};
        const auto content=ContentSet::load({fs::path(argv[2])},&data);
        if(argc==5)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        vectors(content,fs::path(argv[3]));replacements(data,argv[2],argv[3]);return 0;
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
