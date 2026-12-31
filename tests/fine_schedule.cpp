// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "administrator_world_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "game/session_security.h"
#include "engine/event_cadence.h"
#include "game/fine_expiry.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include <algorithm>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool value,const char *why){if(!value)throw std::runtime_error(why);}
OnboardingProfile profile(const ContentSet &content) {
    return {{"Agent","fine-schedule-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
}
SessionState fixture(const ContentSet &content) {
    auto state=createSession(content,profile(content),{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addAdministratorWorld(state);
    for(auto &company:state.companyWorld->companies)company.administrator="";
    for(auto &computer:state.companyWorld->computers)if(computer.address=="criminal")computer.cypherDifficulty=300;
    state.population->people[0].ratings.uplink=0;state.news.emplace();state.gateway.instanceId=INT32_MIN;state.gateway.proximity=0;
    state.date=100000;state.loanInterestNext=state.date;state.missionBoard=SessionMissionBoard{2,{}};
    state.bootComplete=true;state.speed=1;state.generation=1;state.validate(content);return state;
}
struct PhaseOptions {
    bool disabled=false, broken=false;
    std::optional<ScriptFailure> failure{};
    std::optional<std::uint32_t> initialDate{};
};
void phase(const ContentSet &content,PhaseOptions options={}) {
    const auto seed=fixture(content);const auto source=encodeSessionRecord(seed,content);
    for(const bool fresh:{false,true}) {
        if(options.broken) {
            bool failed=false;try{(void)prepareWorldSchedule(content,seed,fresh);}
            catch(const ScriptError &error){require(!options.failure||error.reason==*options.failure,"Wrong initialization failure category");failed=true;}
            catch(...){require(!options.failure,"Initialization lost typed failure");failed=true;}
            require(encodeSessionRecord(seed,content)==source,"Failed initialization mutated its source");
            require(failed,"Missing fine phase ignored a broken initializer");
            for(const bool enabled:{false,true}) {
                auto known=seed;known.worldSchedule.emplace();known.worldSchedule->insertPack(*known.loanInterestNext, Test::basePackEvent("loan-interest"));
                known.worldSchedule->missionDueEnabled=enabled;if(enabled)known.worldSchedule->insertPack(seed.date+77, Test::basePackEvent("mission-due-check"));
                const auto kept=prepareWorldSchedule(content,known,fresh);
                require(kept.worldSchedule->missionDueEnabled==enabled,"Known phase activated a broken initializer");
                if(enabled)require(std::ranges::find_if(kept.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionDueCheck))->date==seed.date+77,"Known deadline was reseeded");
            }
            continue;
        }
        auto after=prepareWorldSchedule(content,seed,fresh);
        const auto event=std::ranges::find_if(after.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionDueCheck));
        if(options.disabled)require(after.worldSchedule->missionDueEnabled==false&&event==after.worldSchedule->events.end(),"Disabled phase was seeded");
        else {
            require(after.worldSchedule->missionDueEnabled==true&&event!=after.worldSchedule->events.end()&&
                event->kind==WorldEventKind::Pack&&event->date==options.initialDate.value_or(seed.date+(fresh?0:86400)),"Default fine opening phase differs");
            if(fresh&&!options.initialDate) {
                const std::vector<WorldEventKind> expected{WorldEventKind::Pack,WorldEventKind::Pack,
                    WorldEventKind::Pack,WorldEventKind::Pack,
                    WorldEventKind::Pack,WorldEventKind::Pack,
                    WorldEventKind::Pack};
                std::vector<WorldEventKind> actual;for(const auto &e:after.worldSchedule->events)actual.push_back(e.kind);
                require(actual==expected &&
                        isStatelessPackEvent(after.worldSchedule->events[0], "hacker-elite", "mission-generation") &&
                        isStatelessPackEvent(after.worldSchedule->events[1], "hacker-elite", "security-reset") &&
                        isStatelessPackEvent(after.worldSchedule->events[2], "hacker-elite", "mission-due-check") &&
                        isStatelessPackEvent(after.worldSchedule->events[3], "hacker-elite", "npc-dispatch") &&
                        isStatelessPackEvent(after.worldSchedule->events[4], "hacker-elite", "offer-expiry") &&
                        isLoanInterestEvent(after.worldSchedule->events[5]) &&
                        isStatelessPackEvent(after.worldSchedule->events.back(), "hacker-elite", "recent-hack-check"),
                        "Opening type 2/3/4/6/8/9 order or deferred type 5 differs");
            }
        }
        require(after.randomSeed==seed.randomSeed&&after.missions==seed.missions,"Phase preparation ran gameplay or RNG");
        require(prepareWorldSchedule(content,after,!fresh).sameWorld(after),"Known phase was reseeded");
        const auto bytes=encodeSessionRecord(after,content);
        require(decodeSessionRecord(bytes,after.profile,content).sameWorld(after),"Fine phase did not round trip");
        auto unknown=after,known=after;unknown.worldSchedule->missionDueEnabled.reset();known.worldSchedule->missionDueEnabled=false;
        std::erase_if(unknown.worldSchedule->events,[](const auto &e){return isStatelessPackEvent(e, "hacker-elite", "mission-due-check");});known.worldSchedule->events=unknown.worldSchedule->events;
        require(!unknown.sameWorld(known),"Fine phase escaped complete-world equality");
    }
}
void query(const ContentSet &content) {
    const auto initialize = [&](std::uint32_t date, bool initial, ScriptCancellation cancellation = {}) {
        return packEventCadence(content, "hacker-elite:missions.fine-expiry", {date, initial, PackCadenceOperation::InitializePhase},
                                nullptr, std::move(cancellation));
    };
    for(const auto now:{1u,UINT32_MAX})
        require(initialize(now,true)==now,"Initial date was narrowed or normalized");
    require(initialize(1,false)==86401u,"Restored phase lost selected cadence");
    bool overflow=false;try{(void)initialize(UINT32_MAX,false);}catch(...){overflow=true;}
    require(overflow,"Overflowing restored phase was accepted");
    auto cancelled=std::make_shared<std::atomic_bool>(true);
    bool stopped=false;
    try{(void)initialize(1,true,cancelled);}
    catch(const ScriptError &error){stopped=error.reason==ScriptFailure::Cancelled;}
    require(stopped,"Cancelled initialization lost its typed failure");
}
void open(GameSession &game,const ContentSet &content,const fs::path &home) {
    auto opening=prepareSession(SessionStorage(home),content,profile(content),{});game.publish(opening,content);
}
void run(GameSession &game,std::uint32_t date) {
    game.state()->date=date;game.state()->worldNextUpdate=0;
    auto change=game.prepareWorldUpdate();const auto expected=change.state();game.commitSecurity(change);
    require(game.state()->sameWorld(expected),"Daily fine publication lost candidate effects");
}
void dispatch(const ContentSet &content,const fs::path &root,bool fail,bool custom) {
    const auto home=root/"session";fs::create_directory(home);auto p=profile(content);p.stage=OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(home);require(profiles.create(p).succeeded()&&profiles.complete(p).succeeded(),"Cannot create fine profile");
    auto seed=fixture(content);seed.generation=0;SessionStorage storage(home);storage.save(seed,content);
    GameSession game;open(game,content,home);auto &state=*game.state();
    for(auto &event:state.worldSchedule->events) {
        event.date=state.date+(isStatelessPackEvent(event, "hacker-elite", "mission-due-check")?0:400000);
        if(isLoanInterestEvent(event))state.loanInterestNext=event.date;
    }
    std::ranges::sort(state.worldSchedule->events,[](const auto &a,const auto &b){return a.date==b.date?a.sequence<b.sequence:a.date<b.date;});
    const auto ordinary=state.missions.front();
    for(std::uint32_t i=0;i<2;++i) {
        auto fine=ordinary;fine.id=51+i;fine.type=20;fine.target=Test::companyInternal;fine.data.clear();fine.displayFile.clear();
        fine.difficulty=17;fine.payment=900;fine.paymentStatus=2;
        fine.fine=FineObjective{{Test::companyInternal,50},"Captured old payer",500+std::int32_t(i),state.date-1,ordinary.description};
        state.missions.push_back(std::move(fine));
    }
    state.missionBoard->nextMissionId=53;state.validate(content);const auto start=state.date;
    run(game,start);require(game.state()->missions.size()==3,"Event ran at equality");
    state.date=start+1;state.worldNextUpdate=0;const auto before=state;const auto bytes=encodeSessionRecord(state,content);
    if(fail) {
        bool failed=false;try{auto dropped=game.prepareWorldUpdate();}catch(...){failed=true;}
        require(failed&&state.sameWorld(before)&&encodeSessionRecord(state,content)==bytes,"Failed fine callback published partial effects");return;
    }
    auto dropped=game.prepareWorldUpdate();require(state.sameWorld(before),"Fine preparation published early");
    Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
    auto accepted=game.prepareWorldUpdate();require(accepted.state().sameWorld(dropped.state()),"Diagnostics changed due processing");
    // A changed queue rejects the prepared command; restoring it permits a fresh command.
    state.worldSchedule->events.front().date++;
    bool stale=false;try{game.commitSecurity(accepted);}catch(...){stale=true;}
    require(stale,"Stale daily queue published");state.worldSchedule=before.worldSchedule;
    auto change=game.prepareWorldUpdate();const auto expected=change.state();game.commitSecurity(change);Debug::configure({});
    require(state.sameWorld(expected)&&state.missions.size()==1,"Due batch did not remove adjacent fines");
    auto isolated=state;isolated.missions=before.missions;isolated.worldSchedule=before.worldSchedule;isolated.worldNextUpdate=before.worldNextUpdate;
    require(isolated.sameWorld(before),"Expiry applied generic ratings, mail, money, evidence or RNG");
    const auto event=std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionDueCheck));
    require(event!=state.worldSchedule->events.end()&&event->date==start+(custom?123:86400),"Daily cadence used processing time");
    require(state.worldSchedule->events.size()==before.worldSchedule->events.size()+4,"Daily callback lost legal requests or successor");
    // Escape exercises captured gateway IDs without entering terminal UI.
    state.gateway.instanceId=INT32_MIN+1;game.save(storage,content);
    if(custom)return;
    run(game,start+1+178*60); // Equality leaves both warnings queued.
    require(std::ranges::count_if(state.worldSchedule->events, isGatewaySeizureWarningEvent)==2,"Warning ran at equality");
    run(game,start+1+178*60+1);
    run(game,start+1+180*60+1);
    require(!state.obituary&&state.worldSchedule->events.size()==before.worldSchedule->events.size(),
            "Fine requests did not execute as captured escapes");
    run(game,start+3*86400+1);
    const auto next=std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionDueCheck));
    require(next!=state.worldSchedule->events.end()&&next->date==start+3*86400,"Daily callback bypassed the two-pass catch-up limit");
    const auto final=encodeSessionRecord(state,content);std::ofstream file(root/"expected.bin",std::ios::binary);file.write(reinterpret_cast<const char*>(final.data()),final.size());
}
void restart(const ContentSet &content,const fs::path &root) {
    GameSession game;open(game,content,root/"session");const auto start=100000u;
    run(game,start+1+178*60);run(game,start+1+178*60+1);run(game,start+1+180*60+1);run(game,start+3*86400+1);
    std::ifstream file(root/"expected.bin",std::ios::binary);const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file),{}};
    const auto expected=decodeSessionRecord(bytes,profile(content),content);
    require(game.state()->sameWorld(expected),"Fresh-process fine continuation changed the complete world");
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        require(argc==5||argc==6,"Expected DATA BASE ROOT MODE [REPLACEMENT]");const IcuData data{fs::path(argv[1])};
        std::vector<fs::path> packs{fs::path(argv[2])};if(argc==6)packs.emplace_back(argv[5]);const auto content=ContentSet::load(packs,&data);
        const auto mode=fs::path(argv[4]).string();
        if (mode == "legacy-phase") {
            const auto defaults = ContentSet::load({fs::path(argv[2])}, &data);
            const auto seed = fixture(content);
            for (const bool fresh : {false, true}) {
                const auto expected = prepareWorldSchedule(defaults, seed, fresh);
                const auto legacy = prepareWorldSchedule(content, seed, fresh);
                require(legacy.worldSchedule == expected.worldSchedule,
                        "Legacy opening changed a deadline, phase or insertion order");
                require(prepareWorldSchedule(content, legacy, false).sameWorld(legacy),
                        "Legacy opening changed a restored queue");
            }
        } else if(mode=="query")query(content);
        else if(mode=="init-instructions"||mode=="init-heap")phase(content,{.broken=true,
            .failure=mode=="init-instructions"?ScriptFailure::Instructions:ScriptFailure::Heap});
        else if(mode=="fixed-low"||mode=="fixed-high")phase(content,{.initialDate=mode=="fixed-low"?1u:UINT32_MAX});
        else if(mode=="phase"||mode=="disabled"||mode=="init-error")phase(content,{.disabled=mode=="disabled",.broken=mode=="init-error"});
        else if(mode=="restart")restart(content,argv[3]);
        else dispatch(content,argv[3],mode=="failure",mode=="custom");
        std::cout<<mode<<" passed\n";return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
