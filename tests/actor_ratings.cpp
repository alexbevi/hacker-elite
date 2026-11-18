// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/actor_ratings.h"
#include "game/actor_history.h"
#include "game/actor_connections.h"
#include "game/incoming_mail.h"
#include "game/actor_world.h"
#include "game/game_session.h"
#include "profiles/onboarding_profile.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "financial_world_fixture.h"
#include "actor_world_fixture.h"
#include <array>
#include <algorithm>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool value,const char *why){if(!value)throw std::runtime_error(why);}
template<class F> void rejects(F operation) {
    try { operation(); } catch(const std::exception &error) {
        require(std::string_view(error.what()).find("actor-rating-private-marker")==std::string_view::npos,"Private rating error escaped");
        return;
    }
    throw std::runtime_error("Expected actor rating rejection");
}
bool complete(const SessionRatings &r){return r.uplink && r.neuromancer && r.credit && r.uplinkScore && r.neuromancerScore;}
void run(const fs::path &data,const fs::path &base,const fs::path &root) {
    const IcuData icu(data);const auto content=ContentSet::load({base},&icu);
    const auto selected=[&](std::string_view key){return ContentSet::load({base,root/key},&icu);};
    const auto person=createActorRatings(content,{ActorRatingKind::Person});
    require(person==SessionRatings{0,0,0,0,0} && createActorRatings(content,{ActorRatingKind::Mailbox})==person,
        "Constructor facts were inferred from score thresholds instead of retaining independent zeroes");
    constexpr std::array<std::int32_t,17> thresholds{0,1,2,6,15,35,60,90,125,160,220,300,400,600,1000,1500,2500};
    for(std::int32_t rank=0;rank<17;++rank) {
        auto prior=person;prior.neuromancer=4;prior.neuromancerScore=-7;prior.credit=rank%2?25:-4;
        const auto r=createActorRatings(content,{ActorRatingKind::Agent,rank,prior});
        require(r==SessionRatings{rank,4,std::max(*prior.credit,rank),thresholds[rank],-7},
            "Agent setter lost threshold scores, credit high-water or independent Neuromancer fields");
    }
    rejects([&]{createActorRatings(content,{ActorRatingKind::Agent,42,person});});
    rejects([&]{createActorRatings(content,{ActorRatingKind::Agent,2,{}});});
    const auto custom=selected("custom");
    require(createActorRatings(custom,{ActorRatingKind::Agent,42,person})==SessionRatings{42,9,-13,777,INT32_MIN},
        "Custom constructor or out-of-default-range rank fell back");
    for(const auto name:{"module","feature","signature","schema","key","missing","duplicate","read","overflow","error"}) {
        rejects([&]{const auto rules=selected(name);createActorRatings(rules,{ActorRatingKind::Person});});
    }
    for(const auto &[name,reason]:std::array{std::pair{"budget",ScriptFailure::Instructions},
            std::pair{"heap",ScriptFailure::Heap},std::pair{"calls",ScriptFailure::HostCalls}}) {
        const auto rules=selected(name);
        try{createActorRatings(rules,{ActorRatingKind::Person});throw std::runtime_error("Expected rating limit failure");}
        catch(const ScriptError &error){require(error.reason==reason,"Actor rating limit category was lost");}
    }
    auto token=std::make_shared<std::atomic_bool>(true);
    try{createActorRatings(content,{ActorRatingKind::Person},token);throw std::runtime_error("Expected cancellation");}
    catch(const ScriptError &error){require(error.reason==ScriptFailure::Cancelled,"Rating cancellation category changed");}
    OnboardingProfile profile{{"Agent","actor-rating-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    auto state=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addFinancialWorld(state);Test::addActorWorld(state);state.generation=1;
    state.population->people[0].connection=SessionActorConnection{255,INT32_MIN,{Test::companyInternal,Test::companyPublic,Test::companyInternal}};
    state.population->people[1].connection=SessionActorConnection{};
    state.actorWorld->mailboxes[0].connection=SessionActorConnection{0,INT32_MAX,{}};
    state.population->people[0].agent=SessionAgentFacts{"Legacy agent"};state.population->people[0].ratings.uplink=42;
    require(prepareActorRatingHistory(content,state).sameWorld(state),"Default restore inferred constructor scores or reevaluated old agent rank");
    const auto before=encodeSessionRecord(state,content);
    const auto filled=prepareActorRatingHistory(custom,state);
    const auto separate = prepareIncomingMail(custom, prepareActorConnectionHistory(custom, filled));
    auto owned = state;
    const auto *hosts = owned.hosts.data();
    const auto *people = owned.population->people.data();
    ActorHistoryPreparation history(custom, std::move(owned));
    history.prepareRatings(); history.prepareConnections(); history.prepareIncomingMail();
    const auto combined = history.takeState();
    require(combined.sameWorld(separate) && combined.hosts.data() == hosts && combined.population->people.data() == people,
            "Combined history changed ordered outcomes or copied canonical owners");
    require(filled.population->people[0].ratings==SessionRatings{42,9,-4,777,INT32_MIN} &&
            filled.population->people[1].ratings==SessionRatings{42,9,20,777,INT32_MIN} &&
            filled.actorWorld->mailboxes[0].ratings==SessionRatings{42,9,-13,777,INT32_MIN},"Selected missing-fact preparation overwrote known rank/credit or lost partial history");
    auto projection=filled;
    for(const auto &p:state.population->people)projection.findPerson(p.id)->ratings=p.ratings;
    projection.actorWorld->mailboxes[0].ratings=state.actorWorld->mailboxes[0].ratings;
    require(projection.sameWorld(state) && encodeSessionRecord(state,content)==before,"Rating preparation changed Player, identities, status, records, RNG or source");
    for(const auto name:{"known-write","late","phase"}) {
        const auto rules=selected(name);rejects([&]{prepareActorRatingHistory(rules,state);});
        require(encodeSessionRecord(state,content)==before,"Late rating failure published an earlier actor");
        ActorHistoryPreparation failed(rules, state);
        rejects([&] { failed.prepareRatings(); });
        rejects([&] { failed.takeState(); });
    }
    const auto broken=selected("module");
    auto zeroes=state;
    for(auto &p:zeroes.population->people)p.ratings=person;
    zeroes.actorWorld->mailboxes[0].ratings=person;
    require(prepareActorRatingHistory(broken,zeroes).sameWorld(zeroes),"Known zeroes activated a preparation rule");
    auto knownZero=state;knownZero.population->people[0].ratings.credit=0;
    const auto knownWrite=selected("known-write");
    rejects([&]{prepareActorRatingHistory(knownWrite,knownZero);});
    const auto restored=decodeSessionRecord(encodeSessionRecord(filled,custom),profile,broken);
    require(prepareActorRatingHistory(broken,restored).sameWorld(filled),"Known saved ratings activated a changed provider or were recalculated");
    // Opening composes missing-history policy and retains saved known facts.
    const auto openingHome = root / "opening";
    fs::create_directories(openingHome);
    OnboardingProfiles profiles(openingHome);
    auto checkpoint = profile;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Cannot create rating opening checkpoint");
    SessionStorage storage(openingHome);
    auto fresh = state;
    fresh.generation = 0;
    auto opening = prepareSession(storage, custom, profile,
        [&](ScriptCancellation) { return fresh; });
    require(opening.state()->population == filled.population &&
            opening.state()->actorWorld == filled.actorWorld,
            "Normal opening omitted selected missing-history preparation");
    auto savedFilled = filled;
    savedFilled.generation = 0;
    storage.save(savedFilled, custom);
    const auto saved = storage.load(profile, custom)->record;
    auto knownOpening = prepareSession(storage, broken, profile, {});
    require(knownOpening.state()->population == filled.population &&
            knownOpening.state()->actorWorld == filled.actorWorld &&
            storage.load(profile, broken)->record == saved,
            "Restored opening reevaluated known ratings or rewrote saved facts");
    auto savedLegacy = state;
    savedLegacy.generation = savedFilled.generation;
    storage.save(savedLegacy, content);
    const auto oldSaved = storage.load(profile, content)->record;
    const auto late = selected("late");
    rejects([&] { prepareSession(storage, late, profile, {}); });
    require(storage.load(profile, content)->record == oldSaved,
            "Failed opening published earlier actor rating preparation");
    auto unknown=state;unknown.actorWorld.reset();
    require(prepareActorRatingHistory(broken,unknown).sameWorld(unknown),"Unknown cohort ran a preparation rule");
    const auto born=prepareActorWorld(content,unknown,{}, {.newMailboxes=true});
    require(born.actorWorld->mailboxes[0].ratings==person && born.actorWorld->mailboxes[0].incomingMail==SessionIncomingMail{} && born.population==unknown.population,"New-mailbox context changed old population facts or omitted constructor capture");
    rejects([&]{prepareActorWorld(content,born,{}, {.newMailboxes=true});});
    rejects([&]{prepareActorWorld(broken,unknown,{}, {.newMailboxes=true});});
    require(!unknown.actorWorld,"Failed mailbox creation published a cohort");
    auto full=state;full.financial.reset();full.npcWorld.reset();full.population->people.clear();full.actorWorld->order.clear();full.actorWorld->mailboxes.clear();
    const auto company=full.companyWorld->companies.front();full.companyWorld->companies.clear();
    const auto human=state.population->people[1];
    for(unsigned id=1;id<=256;++id) {
        auto p=human;p.id=id;p.name="Person "+std::to_string(id);p.ratings={};full.population->people.push_back(std::move(p));
        auto c=company;if(id!=1){c.name="Company "+std::to_string(id);c.publicHost.clear();}c.mailbox="mailbox "+std::to_string(id);
        full.companyWorld->companies.push_back(c);full.actorWorld->mailboxes.push_back({c.name,{},{},{}});
        full.actorWorld->order.push_back(MailboxActor{c.name});full.actorWorld->order.push_back(PersonActor{id});
    }
    full.population->nextPersonId=257;full.actorWorld->order.push_back(PlayerActor{});
    const auto maximum=prepareActorRatingHistory(custom,full);
    require(maximum.actorWorld->order.size()==513 && maximum.randomSeed==full.randomSeed,"Full-cohort preparation lost actors or changed RNG");
    for(const auto &actor:maximum.actorWorld->order)if(!std::holds_alternative<PlayerActor>(actor))
        require(complete(maximum.actorFacts(actor)->ratings),"Full-cohort preparation silently skipped an actor");
    std::cout<<"Native constructor/setter facts, selected missing history, full cohort, rollback, limits and saved reselection passed\n";
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]){try{
#else
int main(int argc,char *argv[]){try{
#endif
if(argc!=4)return 2;run(argv[1],argv[2],argv[3]);return 0;}catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}}
