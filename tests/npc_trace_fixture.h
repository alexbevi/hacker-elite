// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "scheduled_event_fixture.h"
#include "administrator_world_fixture.h"
#include <algorithm>

namespace HackerElite::Test {
inline constexpr auto npcTraceTarget = "trace-target";
inline void addNpcTraceWorld(SessionState &state,int action=31,bool mailbox=false,int status=0) {
    constexpr auto target=npcTraceTarget;
    Test::addAdministratorWorld(state);
    for(auto &company:state.companyWorld->companies)company.administrator="";
    for(auto &computer:state.companyWorld->computers) {
        computer.logs.emplace();if(computer.address=="criminal")computer.cypherDifficulty=300;
    }
    for(auto &person:state.population->people) {person.ratings={3,4,10,6,10};person.incomingMail.emplace();}
    auto &investigator=state.population->people[1];investigator.ratings={9,0,10,100,0};investigator.agent=SessionAgentFacts{"Investigator"};
    auto &box=state.actorWorld->mailboxes[0];box.localHost="academic";box.status=status;box.ratings={3,4,10,6,10};box.incomingMail.emplace();
    state.npcWorld->playerStatus=0;state.npcWorld->people[0].status=status;state.npcWorld->people[1].status=17;
    auto comp=Test::companyFacts().computers[1];comp.address=target;comp.name="Trace target";comp.security.action=action;comp.logs.emplace();
    state.companyWorld->computers.push_back(std::move(comp));
    auto host=*state.findHost(Test::companyPublic);host.address=target;state.hosts.push_back(std::move(host));
    const auto origin=mailbox?"academic":Test::companyPublic;
    const auto suspect=state.population->people[0].name;
    AccessLog entry{state.date-60,origin,suspect,2,1,{}};
    state.companyWorld->computers.back().logs->append(entry);
    auto &source=*std::ranges::find(state.companyWorld->computers,origin,&SessionComputer::address);
    AccessLog local{state.date-60,"LOCAL",suspect,4,0,{std::string(target),{},{}}};source.logs->append(local);
    const SessionActorConnection connection{1,0,{origin,target}};
    state.population->people[0].connection=connection;box.connection=connection;
    auto &criminal=*std::ranges::find(state.companyWorld->computers,"criminal",&SessionComputer::address);
    for(const auto &name:{suspect,state.companyWorld->companies[0].mailbox})
        criminal.records.append({{"Name",name},{"Convictions","None"}});
    auto mission=state.missions.front();mission.id=state.missionBoard->nextMissionId++;mission.type=6;
    mission.target=target;mission.links={target};mission.data.clear();mission.displayFile.clear();mission.traceHacker=suspect;
    state.npcWorld->people[1].missions.push_back(std::move(mission));
    state.worldSchedule.emplace();state.worldSchedule->missionDueEnabled=false;
    state.loanInterestNext=state.date+100000;state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
    state.gateway.instanceId=17;state.worldNextUpdate=0;state.bootComplete=true;state.speed=1;
}
inline constexpr auto npcTraceModem = "0123-456789";
inline void addNpcTraceModem(SessionState &state, std::string_view location = npcTraceTarget,
                             std::string_view number = npcTraceModem) {
    auto &computer = *std::ranges::find(state.companyWorld->computers, location, &SessionComputer::address);
    computer.security.type = 0x40;
    computer.layout = ComputerLayout::LanRouter;
    computer.lanTopology = LanTopology{{
        {0, LanNodeKind::Router, 10, 20, 2},
        {1, LanNodeKind::Modem, 60, 35, 2, {}, SessionPasswordChallenge{"modem-fixture-key", 200}}
    }, {{0, 1, 3}}};
    auto alias = *state.findHost(location);
    alias.address = number;
    alias.files.reset();
    alias.display = 1;
    alias.listed = false;
    alias.targetable = false;
    alias.lanDialUp = LanDialUp{std::string(location), 1};
    state.hosts.push_back(std::move(alias));
}
inline void attributeNpcTraceToPlayer(SessionState &state) {
    constexpr auto target=npcTraceTarget;
    auto gateway=state.companyWorld->computers[0];gateway.address="127.0.0.1";gateway.name="Fixture Gateway";
    gateway.security.type=16;gateway.records={};gateway.logs.emplace();
    state.companyWorld->computers.push_back(std::move(gateway));
    if(!state.initializedWorld)state.initializedWorld.emplace();
    state.initializedWorld->roles[InitializedComputerRole::Gateway]="127.0.0.1";
    std::ranges::find(state.hosts,"127.0.0.1",&SessionHost::address)->targetable=true;
    state.gateway.instanceId=17;
    auto &targetComputer=*std::ranges::find(state.companyWorld->computers,target,&SessionComputer::address);
    targetComputer.logs.emplace();targetComputer.logs->append({state.date-60,"127.0.0.1","PLAYER",2,1,{}});
    state.companyWorld->computers.back().logs->append({state.date-60,"LOCAL","PLAYER",4,0,{std::string(target),{},{}}});
    state.npcWorld->people[1].missions.front().traceHacker="PLAYER";
}
}
