// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_limits.h"
#include "game/actor_connections.h"
#include "game/actor_world.h"
#include "game/company_administrators.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "game/session_storage.h"
#include "game/game_session.h"
#include "game/world_population.h"
#include "profiles/onboarding_identity.h"
#include "financial_world_fixture.h"
#include "actor_world_fixture.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <source_location>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value,const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation,std::source_location at=std::source_location::current()) {
    try { operation(); } catch(const std::exception &error) {
        require(std::string_view(error.what()).find("actor-connection-private-marker")==std::string_view::npos,
                "Connection provider leaked private text"); return;
    }
    throw std::runtime_error("Expected connection rejection at line "+std::to_string(at.line()));
}
void run(const fs::path &data,const fs::path &base,const fs::path &root) {
    const IcuData icu(data);const auto content=ContentSet::load({base},&icu);
    const auto selected=[&](std::string_view name){return ContentSet::load({base,root/name},&icu);};
    OnboardingProfile profile{{"Agent","connection-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    auto state=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addFinancialWorld(state);Test::addActorWorld(state);state.generation=1;
    state.population->people[0].agent=SessionAgentFacts{"Captured handle"};state.population->people[0].ratings.uplink=4;
    const auto before=encodeSessionRecord(state,content);
    const auto create=[&](const ContentSet &rules,ActorConnectionKind kind,std::optional<std::string_view> local=Test::companyPublic) {
        return createActorConnection(rules,state,kind,local);
    };
    require(create(content,ActorConnectionKind::Person)==SessionActorConnection{0,0,{Test::companyPublic}},"Ordinary Person did not retain its explicit native Reset");
    require(create(content,ActorConnectionKind::Agent)==SessionActorConnection{} &&
        create(content,ActorConnectionKind::Mailbox,{})==SessionActorConnection{},"Agent/mailbox birth inferred a local-host route");
    rejects([&]{create(content,ActorConnectionKind::Person,{});});
    rejects([&]{create(content,ActorConnectionKind(99));});
    require(prepareActorConnectionHistory(content,state).sameWorld(state),"Default preparation inferred old connection history");
    {
        auto large=state;
        while(large.hosts.size()<maxWorldHosts) {
            auto host=large.hosts.front();host.address="capacity-"+std::to_string(large.hosts.size());large.hosts.push_back(std::move(host));
        }
        const auto last=large.hosts.back().address;
        require(createActorConnection(content,large,ActorConnectionKind::Person,last)==SessionActorConnection{0,0,{last}},
            "Large-world Person birth lost its last captured host");
        auto extra=large.hosts.back();extra.address="capacity-overflow";large.hosts.push_back(std::move(extra));
        rejects([&]{(void)createActorConnection(content,large,ActorConnectionKind::Person,last);});
    }
    const auto custom=selected("custom");
    for(auto kind:{ActorConnectionKind::Person,ActorConnectionKind::Agent,ActorConnectionKind::Mailbox})
        require(create(custom,kind,{})==SessionActorConnection{255,INT32_MIN,{state.hosts[0].address,state.hosts[0].address}},"Selected creation was normalized or fell back");
    const auto inventory=create(selected("inventory"),ActorConnectionKind::Person);
    std::vector<std::string> reversed;
    for(auto i=state.hosts.rbegin();i!=state.hosts.rend();++i)reversed.push_back(i->address);
    require(inventory.route==reversed && inventory.cursor==INT32_MAX,"Captured world host order changed");
    require(create(selected("limit"),ActorConnectionKind::Person).route.size()==256,"Maximum route or repeated hops rejected");
    for(const auto name:{"module","feature","signature","schema","omit","double","hop-first","trace-negative","trace-large",
        "cursor-low","cursor-high","host-low","host-high","unknown-hop","hops","error","bad-return"}) {
        rejects([&]{const auto rules=selected(name);create(rules,ActorConnectionKind::Person);});
        require(encodeSessionRecord(state,content)==before,"Failed creation changed source facts");
    }
    for(const auto &[name,reason]:std::array{
        std::pair{"budget",ScriptFailure::Instructions},std::pair{"heap",ScriptFailure::Heap},std::pair{"calls",ScriptFailure::HostCalls}}) {
        bool failed=false;
        try{create(selected(name),ActorConnectionKind::Person);}catch(const ScriptError &error){failed=error.reason==reason;}
        require(failed,"Connection limits lost their typed failure");
    }
    const auto fill=selected("fill");
    const auto filled=prepareActorConnectionHistory(fill,state);
    const auto expected=SessionActorConnection{255,INT32_MIN,{state.hosts[0].address,state.hosts[0].address}};
    require(filled.population->people[0].connection==expected && filled.population->people[1].connection==expected &&
        filled.actorWorld->mailboxes[0].connection==expected,"Selected preparation omitted a canonical actor kind");
    auto projection=filled;
    for(auto &person:projection.population->people)person.connection.reset();
    for(auto &mailbox:projection.actorWorld->mailboxes)mailbox.connection.reset();
    require(projection.sameWorld(state),"Connection preparation changed Player, identities, ratings, grants, RNG or time");
    const auto fresh=prepareActorConnectionHistory(selected("fresh"),state);
    require(fresh.population->people[0].connection==SessionActorConnection{1,1,{}} &&
        fresh.population->people[1].connection==SessionActorConnection{1,1,{}} &&
        fresh.actorWorld->mailboxes[0].connection==SessionActorConnection{1,1,{}},"Queries shared VM locals across actors");
    auto known=state;
    for(auto &person:known.population->people)person.connection.emplace();
    known.actorWorld->mailboxes[0].connection=expected;
    const auto broken=selected("module");
    require(prepareActorConnectionHistory(broken,known).sameWorld(known),"Known zero/raw history activated preparation");
    auto absent=state;absent.actorWorld.reset();
    require(prepareActorConnectionHistory(broken,absent).sameWorld(absent),"Unknown cohort activated preparation");
    rejects([&]{prepareActorConnectionHistory(selected("late"),state);});
    require(encodeSessionRecord(state,content)==before,"Later actor failure published earlier connections");
    const auto saved=encodeSessionRecord(filled,fill);
    require(prepareActorConnectionHistory(broken,decodeSessionRecord(saved,profile,broken)).sameWorld(filled),"Saved connections reran a changed rule");
    const auto cancel=std::make_shared<std::atomic_bool>(true);
    bool cancelled=false;
    try{createActorConnection(content,state,ActorConnectionKind::Person,Test::companyPublic,cancel);}catch(const ScriptError &error){cancelled=error.reason==ScriptFailure::Cancelled;}
    require(cancelled,"Connection cancellation lost its category");
    auto mailboxSource=state;mailboxSource.actorWorld.reset();
    const auto born=prepareActorWorld(content,mailboxSource,{}, {.newMailboxes=true});
    require(born.actorWorld->mailboxes[0].connection==SessionActorConnection{} &&
        !born.population->people[0].connection,"New mailbox construction inferred population history");
    require(!prepareActorWorld(content,mailboxSource).actorWorld->mailboxes[0].connection,"Legacy cohort preparation used a birth default");
    const auto mailboxCustom=prepareActorWorld(selected("mailbox"),mailboxSource,{}, {.newMailboxes=true});
    require(mailboxCustom.actorWorld->mailboxes[0].connection==SessionActorConnection{0,0,{*mailboxCustom.actorWorld->mailboxes[0].localHost}},"Mailbox query ran before its selected local host was captured");
    auto factory=state;factory.socialSecurity.emplace();factory.criminal.emplace();factory.npcWorld=SessionNpcWorld{0,{}};
    for(const auto &person:factory.population->people)factory.npcWorld->people.push_back({person.id,0,{},{},{}});
    const CompanyWorldSource source{[]{return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)};},
        [](std::string_view)->std::vector<std::uint8_t>{throw std::runtime_error("Unexpected fixture resource");}};
    const auto factoryBefore=encodeSessionRecord(factory,content);
    for(bool agent:{false,true}) {
        const auto created=preparePersonCreation(selected("factory"),factory,source,agent?PersonKind::Agent:PersonKind::Ordinary);
        const auto &person=created.state.population->people.back();
        require(person.connection==(agent?SessionActorConnection{}:SessionActorConnection{0,0,{person.localHost}}),"Factory birth lost final actor kind");
    }
    const auto single=preparePersonCreation(selected("factory-agent"),factory,source,PersonKind::Agent);
    require(single.state.population->people.back().connection==SessionActorConnection{17,23,{}},"Agent creation queried an intermediate Person birth or reapplied defaults");
    bool nested=false;
    try{preparePersonCreation(selected("factory-failure"),factory,source,PersonKind::Agent);}catch(const ScriptError &error){nested=error.reason==ScriptFailure::Instructions;}
    require(nested && encodeSessionRecord(factory,content)==factoryBefore,"Nested connection failure lost its category or published a parent candidate");
    bool administrationFailure=false;
    try{prepareCompanyAdministrators(selected("administration-failure"),factory,source);}catch(const ScriptError &error){administrationFailure=error.reason==ScriptFailure::Instructions;}
    require(administrationFailure && encodeSessionRecord(factory,content)==factoryBefore,
        "Administrator factory bridge lost the connection failure category or published partial state");
    const auto home=root/"opening";fs::create_directory(home);OnboardingProfiles profiles(home);
    auto checkpoint=profile;checkpoint.stage=OnboardingProfile::Stage::GatewaySelected;
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),"Cannot create opening fixture");
    SessionStorage storage(home);auto input=state;input.generation=0;
    const auto openingRules = ContentSet::load({base, root / "fill", root / "no-offers"}, &icu);
    const auto opening=prepareSession(storage,openingRules,profile,[&](ScriptCancellation){return input;});
    require(opening.state()->population==filled.population && opening.state()->actorWorld==filled.actorWorld,"Opening omitted selected connection preparation");
    auto stored=filled;stored.generation=0;storage.save(stored,openingRules);const auto record=storage.load(profile,openingRules)->record;
    const auto savedRules = ContentSet::load({base, root / "module", root / "no-offers"}, &icu);
    const auto reopened=prepareSession(storage,savedRules,profile,{});
    require(reopened.state()->population==filled.population && reopened.state()->actorWorld==filled.actorWorld &&
        storage.load(profile,savedRules)->record==record,"Opening normalized known connections or ran changed preparation");
    std::cout<<"Selected connection births/history, native kind distinctions, scoped rollback, nested limits, factory/cohort/opening and saved reselection passed\n";
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]) {
#else
int main(int argc,char *argv[]) {
#endif
    try{if(argc!=4)return 2;run(argv[1],argv[2],argv[3]);return 0;}
    catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
