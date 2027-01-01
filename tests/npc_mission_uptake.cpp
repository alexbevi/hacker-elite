// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "session_record_frame.h"
#include "npc_trace_fixture.h"
#include "game/computer_activity.h"
#include "game/game_session.h"
#include "game/mission_generation.h"
#include "game/npc_mission_dispatch.h"
#include "game/session_creation.h"
#include "game/session_security.h"
#include "game/world_population.h"
#include "profiles/onboarding_identity.h"
#include "content/sha256.h"
#include "debug/log.h"
#include "resources/detail.h"
#include "app/bank_account.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <fstream>
#include <iostream>
#include <ranges>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool value,const char *why) {if(!value)throw std::runtime_error(why);}
std::uint32_t priorityDelay(SessionRandom &random) {
    const auto sample = static_cast<std::uint32_t>(random.draw(0, INT32_MAX));
    return (1 + (sample >> 30)) * 3600;
}
struct Options {
    std::int32_t payment=101,status=0,action=9;
    bool factory=false,empty=false,oldHead=false,custom=false,journey=false,noAccounts=false,generated=false;
    bool boardAccess = false;
};
std::string hash(const SessionState &state,const ContentSet &content) {
    const auto bytes=encodeSessionRecord(state,content);
    return ContentDetail::sha256(std::string(bytes.begin(),bytes.end()));
}
const SessionNpcPerson &queue(const SessionState &state,PersonId id) {
    return *std::ranges::find(state.npcWorld->people,id,&SessionNpcPerson::person);
}
void quiet(const ContentSet &content,SessionState &state,std::uint32_t dispatchDate) {
    state.worldSchedule=WorldSchedule{};state.worldSchedule->missionDueEnabled=false;
    state.loanInterestNext=state.date+100000;
    for(const auto *name : {"mission-generation","security-reset","offer-expiry","loan-interest"})
        state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent(name));
    state.worldSchedule->insertPack(dispatchDate, Test::basePackEvent("npc-dispatch"));
    state.worldSchedule=prepareWorldSchedule(content,state,false).worldSchedule;
    for(auto &event:state.worldSchedule->events)
        if(!isStatelessPackEvent(event, "hacker-elite", "npc-dispatch"))event.date=*state.loanInterestNext;
    std::ranges::sort(state.worldSchedule->events,{},[](const auto &event) {
        return std::pair{event.date,event.sequence};
    });
}
struct Fixture {
    const ContentSet &content;fs::path home;OnboardingProfile profile;
    Resources::Reader reader;GameSession game;std::shared_ptr<std::atomic_bool> cancellation;
    std::uint32_t mission=0,oldMission=0,notified=0;PersonId investigator=7;
    Fixture(const ContentSet &selected,const Resources::Reader &resources,fs::path directory,Options options={})
        :content(selected),home(std::move(directory)),
         profile{{"Agent","npc-uptake-private"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)},
         reader(resources),cancellation(std::make_shared<std::atomic_bool>(false)) {
        fs::create_directories(home);OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded()&&profiles.complete(profile).succeeded(),"Cannot create uptake profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        auto state=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
        Test::addNpcTraceWorld(state,options.action);Test::attributeNpcTraceToPlayer(state);
        if (options.boardAccess) {
            auto &computer = *std::ranges::find(state.companyWorld->computers, Test::companyPublic, &SessionComputer::address);
            computer.records.append({{"Name", profile.registration.name}, {"Password", profile.registration.password},
                                     {"Security", "5"}});
            state.initializedWorld->roles[InitializedComputerRole::UplinkInternal] = computer.address;
        }
        auto offered=state.npcWorld->people[1].missions.front();
        if(options.generated) {
            state.missionBoard->offers.clear();
            auto investigation=MissionGeneration(content).computerHacked(state,Test::npcTraceTarget,
                AccessLog{state.date,"127.0.0.1","PLAYER"},
                [&](std::string_view key){return reader.read(key);});
            require(investigation.result.mission!=0,"Generated uptake investigation was declined");
            const auto found=std::ranges::find(investigation.state.missionBoard->offers,investigation.result.mission,
                [](const auto &offer){return offer.mission.id;});
            require(found!=investigation.state.missionBoard->offers.end(),"Generated uptake offer is absent");
            offered=found->mission;
            require(offered.traceReceiver && offered.traceReceiver->empty(),
                "Generated uptake offer lost its known empty receiver");
            state=std::move(investigation.state);
        }
        for(auto &person:state.npcWorld->people) {person.status=0;person.missions.clear();}
        for(auto &person:state.population->people) {person.targetable=false;person.ratings.uplink=0;}
        state.findPerson(7)->ratings.uplink=9;state.findPerson(7)->targetable=!options.factory&&!options.custom;
        if (options.journey) {
            auto &other = *state.findPerson(9);
            other.agent.reset();
            other.ratings.uplink = -1;
            other.targetable = true;
        }
        state.uplinkRating=30;state.actorWorld->mailboxes[0].ratings.uplink=20;
        if(options.noAccounts) {
            auto &first=state.financial->people[0],&other=state.financial->people[1];
            auto &bank=state.financial->banks[0].accounts;auto accounts=bank.entries();
            for(auto &account:accounts)if(auto *owned=std::get_if<OwnedFinancialAccount>(&account.value);owned&&owned->person==7)owned->person=9;
            bank=FinancialBank::restore(std::move(accounts),bank.previousNumber());
            other.accounts.insert(other.accounts.end(),first.accounts.begin(),first.accounts.end());
            first.accounts.clear();first.currentAccount.reset();
        }
        state.missionBoard->offers.clear();offered.npcPriority=true;offered.payment=options.payment;offered.paymentStatus=options.status;
        offered.links={Test::npcTraceTarget,Test::companyPublic};
        offered.codes={{Test::npcTraceTarget,"NAME:'same', CODE:'new-npc-secret'"},
                       {Test::companyPublic,"CODE:'new-public-secret'"}};
        mission=offered.id;
        auto &owner=*std::ranges::find(state.npcWorld->people,7,&SessionNpcPerson::person);
        owner.links={Test::companyPublic};owner.codes={{Test::npcTraceTarget,"NAME:'same', CODE:'old-npc-secret'"}};
        if(options.oldHead) {
            auto previous=offered;previous.id=state.missionBoard->nextMissionId++;previous.links={Test::npcTraceTarget};
            previous.codes.clear();previous.paymentStatus=0;oldMission=previous.id;owner.missions.push_back(std::move(previous));
        }
        if(!options.empty)state.missionBoard->offers.push_back({offered,state.date,offered.details,0,-1});
        for(auto &host:state.hosts)if(host.address==Test::npcTraceTarget||host.address==Test::companyPublic)host.display=0;
        state.generation=0;quiet(content,state,state.date+100000);
        SessionStorage storage(home);storage.save(state,content);
        auto opening=prepareSession(storage,content,profile,{},cancellation,nullptr,reader);game.publish(opening,content);
        auto &live=*game.state();live.randomSeed=12345;live.bootComplete=true;live.speed=1;
        notified=live.date-1;quiet(content,live,notified);live.worldNextUpdate=0;live.validate(content);
    }
};
CompanyWorldSource source(const ContentSet &content, const Resources::Reader &reader) {
    return {[reader, &content]{return loadSessionMask(content, reader, true);},[reader](std::string_view key){return reader.read(key);}};
}
void exercise(const ContentSet &content,const Resources::Reader &reader,const fs::path &home,Options options={}) {
    Fixture f(content,reader,home,options);auto &state=*f.game.state();const auto original=hash(state,content);
    const auto population=state.population->people.size();const auto *person=&state.population->people[0];
    const auto *npc=&state.npcWorld->people[0];const auto *computer=&state.companyWorld->computers[0];const auto *host=&state.hosts[0];
    // The live scheduler runs the computer activity sweep before dispatching uptake.
    auto beforeUptake = state;
    const auto world = source(content, reader);
    applyComputerActivity(content, beforeUptake, {}, &world);
    SessionRandom random(beforeUptake.randomSeed);std::optional<PersonCreation> born;
    if(options.factory) {
        beforeUptake.worldSchedule.reset();born=preparePersonCreation(content,beforeUptake,world,PersonKind::Agent);
        random=SessionRandom(born->state.randomSeed);f.investigator=born->person;
    } else if(!options.custom)random.draw(0,0);
    std::optional<std::int32_t> advance;
    if(!options.empty) {
        if(options.custom) {random.draw(-7,-7);advance=-7;}
        else if(options.status==1&&!options.noAccounts)advance=options.payment/2;
        else if(options.status==2&&!options.noAccounts)advance=options.payment;
    }
    const auto attemptDate=options.empty?0u:options.custom?f.notified+17:f.notified+priorityDelay(random);
    const auto expectedSeed=random.state();
    auto pending=f.game.prepareWorldUpdate();const auto expected=pending.state();
    require(pending.dispatchesWorld()&&hash(state,content)==original,"Uptake preparation changed the accepted world");
    require(expected.randomSeed==expectedSeed,"Assignment and attempt-delay RNG order differs");
    require(expected.population->people.size()==population+std::size_t(options.factory),"Uptake lost or repeated its factory request");
    const auto &assigned=queue(expected,f.investigator);
    require(assigned.missions.size()==std::size_t(!options.empty)+std::size_t(options.oldHead),"Uptake did not append one queue entry");
    if(!options.empty) {
        require(assigned.missions.back().id==f.mission&&expected.missionBoard->offers.empty(),"Assigned identity remained on the board or changed");
        if(options.generated)require(assigned.missions.back().traceReceiver && assigned.missions.back().traceReceiver->empty(),
            "Uptake changed the generated receiver fact");
        require(assigned.links==(options.custom?std::vector<std::string>{Test::companyPublic}:options.factory?
            std::vector<std::string>{Test::companyPublic,Test::npcTraceTarget}:
            std::vector<std::string>{Test::npcTraceTarget,Test::companyPublic}),"Selected link grants were replaced or reordered");
        auto expectedCodes = born ? queue(born->state, f.investigator).codes : std::vector<SessionCode>{};
        const auto &grants = options.custom ? queue(state, f.investigator).codes : state.missionBoard->offers.front().mission.codes;
        expectedCodes.insert(expectedCodes.end(), grants.begin(), grants.end());
        require(assigned.codes == expectedCodes, "Uptake lost a birth code or changed the ordered mission grants");
        require(expected.findHost(Test::npcTraceTarget)->display==unsigned(!options.custom)&&
            expected.findHost(Test::companyPublic)->display==unsigned(!options.custom),"NPC grants lost shared location visibility");
        const auto event=std::ranges::find_if(expected.worldSchedule->events, isNpcAttemptEvent);
        require(event!=expected.worldSchedule->events.end()&&event->date==attemptDate&&npcAttemptInvestigator(*event)==expected.findPerson(f.investigator)->name,
            "Attempt event captured the wrong owner or notification-relative date");
    }
    const auto recurring=std::ranges::find_if(expected.worldSchedule->events, Test::matchesScheduledEvent("npc-dispatch"));
    require(recurring!=expected.worldSchedule->events.end()&&recurring->date==f.notified+(options.custom?28813:28800),
        "Uptake cadence used frame time or omitted a no-assignment successor");
    if(advance) {
        const auto initial=state.financial->banks[0].accounts.find(50);
        const auto actual=expected.financial->banks[0].accounts.find(50);
        const auto &before=std::get<OwnedFinancialAccount>(initial->value),&after=std::get<OwnedFinancialAccount>(actual->value);
        require(after.balance==std::bit_cast<std::int32_t>(std::uint32_t(before.balance)+std::uint32_t(*advance))&&
            after.logs.entries().size()==before.logs.entries().size()+1&&after.logs.entries().back().visible==after.logs.entries().back().original&&
            after.logs.entries().back().visible->data[0]=="Anonymous benefactor"&&
            expected.financial->banks[0].accounts.find(6)->value==state.financial->banks[0].accounts.find(6)->value,
            "Advance did not use the captured selected account, wrapping value and paired native log");
        if(options.payment==INT32_MIN&&options.status==2)require(after.balance==2147483448,"NPC advance lost native signed wrapping");
    }
    if(options.noAccounts)require(expected.financial==state.financial,"Known empty account history fabricated an advance");
    require(expected.account==state.account&&expected.missions==state.missions,"NPC uptake changed Player assignments or money");
    auto stale=f.game.prepareWorldUpdate();++state.creditRating;
    bool rejected=false;try{f.game.commitSecurity(stale);}catch(...){rejected=true;}--state.creditRating;
    require(rejected,"Stale uptake world was accepted");f.game.commitSecurity(pending);
    require(state.sameWorld(expected)&&&state.population->people[0]==person&&&state.npcWorld->people[0]==npc&&
        &state.companyWorld->computers[0]==computer&&&state.hosts[0]==host,"Uptake omitted effects or moved borrowed owners");
    if(options.journey) {
        constexpr int inactiveStatus = 17;
        auto &assigned = *std::ranges::find(state.npcWorld->people, f.investigator, &SessionNpcPerson::person);
        assigned.status = inactiveStatus;
        SessionStorage storage(home);f.game.save(storage,content);
        auto opening=prepareSession(storage,content,f.profile,{}, {},nullptr,reader);f.game.publish(opening,content);
        auto &live=*f.game.state();live.date=attemptDate;live.worldNextUpdate=0;
        require(queue(live, f.investigator).status == inactiveStatus, "Saved investigator status was lost");
        auto equal=f.game.prepareWorldUpdate();require(queue(equal.state(),f.investigator).missions==queue(live,f.investigator).missions,
            "Attempt ran at deadline equality");f.game.commitSecurity(equal);
        live.date=attemptDate+3;live.worldNextUpdate=0;
        auto attempted=f.game.prepareWorldUpdate();const auto &after=queue(attempted.state(),f.investigator);
        require(after.status == inactiveStatus &&
            after.missions.size()==std::size_t(options.oldHead)&&(!options.oldHead||after.missions.front().id==f.mission)&&
            attempted.state().findHost(Test::npcTraceTarget)->recentHacks.recent==1,"Named attempt did not execute the current head and apply caught effects");
        f.game.commitSecurity(attempted);
    }
    SessionStorage storage(home);f.game.save(storage,content);
    const auto saved=storage.load(f.profile,content);require(saved.has_value(),"Uptake result did not save");
    if(options.generated)require(queue(saved->state,f.investigator).missions.back().traceReceiver==std::optional<std::string>(""),
        "Saved uptake lost the generated empty receiver");
    auto opening=prepareSession(storage,content,f.profile,{}, {},nullptr,reader);f.game.publish(opening,content);
    require(f.game.state()->sameWorld(saved->state),"Opening replayed uptake, grants or payments");
    std::cout<<hash(*f.game.state(),content)<<'\n';
}
void failures(const ContentSet &content,const Resources::Reader &reader,const fs::path &home,Options options={},
        std::string_view target="hacker-elite:missions.npc-dispatch") {
    Fixture f(content,reader,home,options);const auto before=hash(*f.game.state(),content);
    bool rejected=false;try{(void)f.game.prepareWorldUpdate();}catch(const std::exception &error) {
        require(std::string_view(error.what()).find("npc-uptake-private")==std::string_view::npos,"Provider payload escaped uptake failure");rejected=true;
        if(std::string_view(error.what()).find(content.behavior(target).provider)==std::string_view::npos)
            throw std::runtime_error(home.filename().string()+": uptake failure lost the child provider: "+error.what());
    }
    require(rejected&&hash(*f.game.state(),content)==before,"Failed uptake published birth, queue, grants, money, RNG or schedule");
}
void skipUptake(const ContentSet &content, const Resources::Reader &reader, const fs::path &home) {
    Fixture fixture(content, reader, home, {.status = 1});
    auto expected = *fixture.game.state();
    const auto world = source(content, reader);
    applyComputerActivity(content, expected, {}, &world);
    auto &schedule = *expected.worldSchedule;
    const auto due = schedule.detachDue(expected.date);
    require(due.size() == 1 && isStatelessPackEvent(due.front(), "hacker-elite", "npc-dispatch"),
            "Skip-flow fixture did not admit its uptake event");
    schedule.insertPack(fixture.notified + 28800, Test::basePackEvent("npc-dispatch"));

    auto update = fixture.game.prepareWorldUpdate();
    fixture.game.commitSecurity(update);
    expected.worldNextUpdate = fixture.game.state()->worldNextUpdate;
    require(fixture.game.state()->sameWorld(expected), "Skipped uptake changed the world beyond the scheduled successor");

    SessionStorage storage(home);
    fixture.game.save(storage, content);
    auto opening = prepareSession(storage, content, fixture.profile, {}, {}, nullptr, reader);
    require(opening.state()->sameWorld(expected), "Restore replayed the skipped uptake");
}

void pairedUptake(const IcuData &data, const ContentSet &content, const fs::path &base, const Resources::Reader &reader,
                  const fs::path &root) {
    constexpr std::string_view kind = "npc-dispatch";
    constexpr std::uint32_t period = 28800;
    const auto balance = [](const SessionState &state) {
        return std::get<OwnedFinancialAccount>(state.financial->banks[0].accounts.find(50)->value).balance;
    };
    struct Case { const char *name; unsigned gap; bool secondOffer; };
    constexpr std::array advances{0, 50, 50 + 71};
    for (const auto &[name, gap, secondOffer] : {Case{"tied-uptake", 0, false},
            Case{"staggered-uptake", 1, false}, Case{"staggered-two-offers", 2, true}}) {
        Fixture f(content, reader, root / name, {.status = 1});
        auto &initial = *f.game.state();
        const auto due = initial.date + 1;
        const auto startingBalance = balance(initial);
        std::vector<std::uint32_t> offers{f.mission};
        if (secondOffer) {
            auto second = initial.missionBoard->offers.front();
            second.mission.id = initial.missionBoard->nextMissionId++;
            second.mission.payment = 143;
            offers.push_back(second.mission.id);
            initial.missionBoard->offers.push_back(std::move(second));
        }
        const std::array notifications{due, due + gap};
        const auto owner = initial.findPerson(f.investigator)->name;
        quiet(content, initial, due);
        initial.worldSchedule->insertPack(due + gap, Test::basePackEvent(kind));
        const auto original = *initial.worldSchedule;
        const auto activitySource = source(content, reader);
        const SessionStorage storage(f.home);

        const auto saveCheckpoint = [&](bool legacy) {
            f.game.save(storage, content);
            if (!legacy) return;
            const auto saved = storage.load(f.profile, content);
            require(saved.has_value(), "Paired NPC dispatch checkpoint is missing");
            Test::writeLegacyRecurringRows(f.home / ("Agent.state" + std::to_string(saved->slot)),
                                           saved->record, {kind});
        };
        const auto reopen = [&](bool legacy = false) {
            const auto expected = *f.game.state();
            saveCheckpoint(legacy);
            auto opening = prepareSession(storage, content, f.profile, {}, {}, nullptr, reader);
            require(opening.state()->sameWorld(expected), "Paired NPC uptake changed across reload");
            f.game.publish(opening, content);
        };
        std::size_t dispatched = 0;
        std::vector<std::uint32_t> attemptDates;
        const auto advance = [&](std::uint32_t now, unsigned dispatches) -> const SessionState & {
            auto &live = *f.game.state();
            live.date = now;
            live.worldNextUpdate = now - 1;
            auto beforeDispatch = live;
            applyComputerActivity(content, beforeDispatch, {}, &activitySource);
            SessionRandom expected(beforeDispatch.randomSeed);
            for (unsigned dispatch = 0; dispatch < dispatches; ++dispatch, ++dispatched) {
                expected.draw(0, 0);
                if (dispatched < offers.size())
                    attemptDates.push_back(notifications[dispatched] + priorityDelay(expected));
            }
            const bool paired = dispatches == 2;
            if (paired) saveCheckpoint(true);
            auto change = f.game.prepareWorldUpdate();
            require(change.state().randomSeed == expected.state(), "Paired NPC dispatch consumed the wrong draws");
            if (paired) {
                auto opening = prepareSession(storage, content, f.profile, {}, {}, nullptr, reader);
                require(opening.state()->sameWorld(live), "Reopening changed the due NPC dispatch queue");
                GameSession resumed;
                resumed.publish(opening, content);
                auto replayed = resumed.prepareWorldUpdate();
                require(replayed.state().sameWorld(change.state()),
                        "NPC dispatch changed the selected actors, follow-up events or RNG after reopening");

                const auto checkpoint = storage.load(f.profile, content);
                require(checkpoint.has_value(), "Paired NPC dispatch checkpoint is missing");
                for (const std::string_view provider : {"handler-legacy", "handler-cadence",
                                                         "compat-immediate", "compat-staged"}) {
                    const auto selected = ContentSet::load({base, root.parent_path() / provider}, &data);
                    auto restored = prepareSession(storage, selected, f.profile, {}, {}, nullptr, reader);
                    GameSession replacement;
                    replacement.publish(restored, selected);
                    auto expected = change.state();
                    const bool compatibility = provider.starts_with("compat-");
                    if (provider == "handler-cadence" || compatibility) {
                        auto &events = expected.worldSchedule->events;
                        for (auto &event : events) {
                            if (Test::matchesScheduledEvent(kind)(event)) event.date += compatibility ? 13 : 45;
                            if (compatibility && isNpcAttemptEvent(event))
                                event.date += 17;
                        }
                        std::ranges::sort(events, {}, [](const auto &event) {
                            return std::pair{event.date, event.sequence};
                        });
                    }
                    auto update = replacement.prepareWorldUpdate();
                    replacement.commitSecurity(update);
                    require(replacement.state()->sameWorld(expected),
                            "Replacing the uptake handler changed transfers, attempts, RNG or successor order");
                }
                const auto saved = storage.load(f.profile, content);
                require(saved && saved->record == checkpoint->record, "Replacement NPC dispatch wrote the checkpoint");

                const auto script = Detail::readFile(root.parent_path() / "npc_uptake_dispatch.lua", maxScriptSourceBytes);
                bool worldUnchanged = false;
                using enum ScriptKind;
                ScriptProgram replay(std::string(script.begin(), script.end()), "npc_uptake_dispatch.lua", {
                    {"prepare", {String}, String, [&](auto args) -> ScriptValue {
                        const auto &provider = std::get<std::string>(args[0]);
                        const auto selected = ContentSet::load({base, root.parent_path() / provider}, &data);
                        auto restored = prepareSession(storage, selected, f.profile, {}, {}, nullptr, reader);
                        GameSession replacement;
                        replacement.publish(restored, selected);
                        const auto before = hash(*replacement.state(), selected);
                        std::string failure;
                        try {
                            (void)replacement.prepareWorldUpdate();
                        } catch (const ScriptError &error) {
                            const auto expected = provider == "compat-flow-failed"
                                ? ScriptFailure::Instructions : ScriptFailure::Runtime;
                            if (error.reason == expected) failure = error.what();
                        }
                        worldUnchanged = hash(*replacement.state(), selected) == before;
                        return failure;
                    }},
                    {"world_unchanged", {}, Boolean, [&](auto) { return worldUnchanged; }},
                    {"save_unchanged", {}, Boolean, [&](auto) {
                        const auto saved = storage.load(f.profile, content);
                        return saved && saved->record == checkpoint->record;
                    }},
                    {"registered_difference", {}, String, [&](auto) -> ScriptValue {
                        const auto selected = ContentSet::load({base, root.parent_path() / "registered"}, &data);
                        const auto prepare = [&](bool rename) {
                            GameSession replay;
                            auto restored = prepareSession(storage, selected, f.profile, {}, {}, nullptr, reader);
                            replay.publish(restored, selected);
                            if (rename) {
                                for (auto &event : replay.state()->worldSchedule->events) {
                                    if (event.date >= now || !Test::matchesScheduledEvent(kind)(event)) continue;
                                    event.pack.owner = "org.example.uptake-registered";
                                    event.pack.name = "alternate-uptake";
                                }
                            }
                            return replay.prepareWorldUpdate().state();
                        };
                        const auto canonical = prepare(false);
                        const auto registered = prepare(true);
                        const auto normalize = [](SessionState &state, bool includeAttempts) {
                            for (auto &event : state.worldSchedule->events) {
                                if (event.pack.owner != "org.example.uptake-registered") continue;
                                if (event.pack.name == "alternate-uptake") event.pack.name = "npc-dispatch";
                                else if (includeAttempts && event.pack.name == "alternate-attempt")
                                    event.pack.name = "npc-attempt";
                                else continue;
                                event.pack.owner = "hacker-elite";
                            }
                        };
                        auto expected = registered;
                        normalize(expected, true);
                        const auto attempt = std::ranges::find_if(registered.worldSchedule->events, [](const auto &event) {
                            return isStatelessPackEvent(event, "org.example.uptake-registered", "alternate-attempt");
                        });
                        if (attempt == registered.worldSchedule->events.end())
                            return std::string("Uptake did not queue the registered attempt");
                        if (!expected.sameWorld(canonical)) {
                            const auto scheduleKeys = [](const WorldSchedule &schedule) {
                                std::string keys;
                                for (const auto &event : schedule.events)
                                    keys += " " + event.pack.name + "@" + std::to_string(event.date) + "#" +
                                        std::to_string(event.sequence);
                                return keys;
                            };
                            if (expected.worldSchedule != canonical.worldSchedule)
                                return "Changed queue after normalizing event names: " + scheduleKeys(*expected.worldSchedule) +
                                    " compared with " + scheduleKeys(*canonical.worldSchedule);
                            return std::string("Changing event names changed the uptake candidate outside the queue");
                        }
                        if (gap != 0) {
                            const auto restored = decodeSessionRecord(encodeSessionRecord(registered, selected),
                                                                      f.profile, selected);
                            return restored.sameWorld(registered) ? std::string{} : std::string("Attempt changed on decode");
                        }
                        const auto dispatchAttempt = [&](SessionState state, const char *directory) {
                            normalize(state, false);
                            const auto home = f.home.parent_path() / (std::string(name) + "-" + directory);
                            fs::create_directories(home);
                            auto registration = state.profile;
                            registration.stage = OnboardingProfile::Stage::GatewaySelected;
                            OnboardingProfiles profiles(home);
                            require(profiles.create(registration).succeeded() && profiles.complete(registration).succeeded(),
                                    "Cannot create attempt replay profile");
                            state.generation = 0;
                            const SessionStorage savedAttempt(home);
                            savedAttempt.save(state, selected);
                            auto restored = prepareSession(savedAttempt, selected, f.profile, {}, {}, nullptr, reader);
                            GameSession replay;
                            replay.publish(restored, selected);
                            replay.state()->date = attempt->date + 1;
                            replay.state()->worldNextUpdate = attempt->date;
                            return replay.prepareWorldUpdate().state();
                        };
                        auto resumed = dispatchAttempt(registered, "registered-attempt");
                        if (std::ranges::any_of(resumed.worldSchedule->events, [](const auto &event) {
                                return isStatelessPackEvent(event, "org.example.uptake-registered", "alternate-attempt");
                            })) return std::string("Reopened attempt did not run");
                        return resumed.sameWorld(dispatchAttempt(canonical, "canonical-attempt")) ? std::string{}
                            : std::string("Reopened NPC attempt produced a different world");
                    }},
                });
                replay.invoke("run");
            }
            f.game.commitSecurity(change);
            return *f.game.state();
        };
        const auto check = [&](const SessionState &state) {
            auto expected = original;
            expected.events.erase(expected.events.begin(), expected.events.begin() + dispatched);
            for (std::size_t i = 0; i < dispatched; ++i) {
                if (i < attemptDates.size()) expected.insertPack(attemptDates[i], Test::basePackEvent("npc-attempt", owner));
                expected.insertPack(notifications[i] + period, Test::basePackEvent(kind));
            }
            const auto assignedCount = attemptDates.size();
            const auto &assigned = queue(state, f.investigator).missions;
            require(state.worldSchedule == expected &&
                        std::ranges::equal(assigned, offers | std::views::take(assignedCount), {}, &SessionMission::id) &&
                        std::ranges::equal(state.missionBoard->offers, offers | std::views::drop(assignedCount), {},
                                           [](const auto &offer) { return offer.mission.id; }) &&
                        balance(state) == startingBalance + advances[assignedCount],
                    "Paired NPC uptake changed assignment order, advances or named deadlines");
        };

        reopen(true);
        check(advance(due, 0));
        if (gap) {
            check(advance(due + 1, 1));
            reopen();
            if (secondOffer) check(advance(due + gap, 0));
        }
        check(advance(due + gap + 1, gap ? 1 : 2));
        reopen();
    }
}
void investigatorResolutionReplay(const IcuData &data, const ContentSet &content, const fs::path &base,
                                  const Resources::Reader &reader, const fs::path &root) {
    Fixture fixture(content, reader, root / "investigator-resolution", {.status = 1});
    const SessionStorage storage(fixture.home);
    fixture.game.save(storage, content);
    const auto checkpoint = storage.load(fixture.profile, content);
    require(checkpoint.has_value(), "Missing investigator resolution checkpoint");
    const auto &initial = checkpoint->state;
    const auto sequence = initial.worldSchedule->nextSequence;
    std::optional<SessionState> result;
    bool worldUnchanged = false;
    const auto source = Detail::readFile(root / "npc_uptake_dispatch.lua", maxScriptSourceBytes);
    using enum ScriptKind;
    ScriptProgram replay(std::string(source.begin(), source.end()), "npc_uptake_dispatch.lua", {
        {"resolve_investigator", {String}, String, [&](auto args) -> ScriptValue {
            const auto &mode = std::get<std::string>(args[0]);
            std::vector<fs::path> packs{base};
            if (mode != "default")
                packs.push_back(root / mode);
            const auto selected = ContentSet::load(packs, &data);
            auto restored = prepareSession(storage, selected, fixture.profile, {}, {}, nullptr, reader);
            GameSession game;
            game.publish(restored, selected);
            require(game.state()->sameWorld(initial), "Restoring the investigator fixture modified the pending world");
            const auto before = hash(*game.state(), selected);
            try {
                auto update = game.prepareWorldUpdate();
                game.commitSecurity(update);
            } catch (const ScriptError &error) {
                worldUnchanged = hash(*game.state(), selected) == before;
                return std::string(error.what());
            }
            result = *game.state();
            return std::string{};
        }},
        {"births", {}, Integer, [&](auto) -> ScriptValue {
            return std::int64_t(result->population->people.size()) - std::int64_t(initial.population->people.size());
        }},
        {"assignment_owner", {}, Integer, [&](auto) -> ScriptValue {
            for (const auto &actor : result->npcWorld->people)
                if (std::ranges::find(actor.missions, fixture.mission, &SessionMission::id) != actor.missions.end())
                    return std::int64_t(actor.person);
            return std::int64_t(0);
        }},
        {"scheduled", {Integer}, String, [&](auto args) -> ScriptValue {
            const auto expected = sequence + std::get<std::int64_t>(args[0]);
            const auto &events = result->worldSchedule->events;
            const auto event = std::ranges::find(events, expected, &WorldEvent::sequence);
            return event == events.end() ? std::string{} : event->pack.name;
        }},
        {"world_unchanged", {}, Boolean, [&](auto) { return worldUnchanged; }},
        {"save_unchanged", {}, Boolean, [&](auto) {
            const auto saved = storage.load(fixture.profile, content);
            return saved && saved->record == checkpoint->record;
        }},
    });
    const std::array<ScriptValue, 2> args{std::int64_t(fixture.investigator), std::int64_t(initial.population->nextPersonId)};
    std::get<std::monostate>(replay.invoke("investigator_resolution", args));
}

void verifySelfTraceRefusal(GameSession &game, const ContentSet &content, const SessionMissionOffer &offer) {
    auto connection = game.prepareConnection({"127.0.0.1", Test::companyPublic}, true, content);
    game.commitConnection(connection);
    const auto &live = *game.state();
    auto authentication = game.prepareAuthentication(live.profile.registration.name, live.profile.registration.password);
    require(authentication.has_value(), "Cannot authenticate to the generated self-trace offer board");
    game.commitAuthentication(*authentication);
    const auto id = offer.mission.id;
    require(offer.acceptRating >= 0 && live.uplinkRating >= static_cast<unsigned>(offer.acceptRating) &&
                game.missionOfferVisible(id),
            "The generated self-trace must be visible and meet the automatic admission rank");

    const auto before = live;
    auto admission = game.prepareMissionAdmission(id, content);
    require(admission.outcome() == MissionAdmissionOutcome::Denied && live.sameWorld(before),
            "Accept did not deny the generated self-trace");
    game.commitMissionAdmission(admission);
    require(live.sameWorld(before), "The self-trace Accept refusal changed the saved world");

    auto contact = game.prepareMissionContact(id, content);
    require(contact.outcome() == MissionContactOutcome::Denied && live.sameWorld(before),
            "Contact did not deny the generated self-trace");
    game.commitMissionContact(contact);
    require(!game.missionContactId() && live.sameWorld(before),
            "The denied self-trace opened a conversation or changed the saved world");
    auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(disconnect);
}

enum class ContestedOffer { Authored, Generated };

void tiedExpiryAndUptake(const ContentSet &content, const Resources::Reader &reader, const fs::path &root,
                         ContestedOffer kind) {
    constexpr std::string_view expiry = "offer-expiry";
    constexpr std::string_view uptake = "npc-dispatch";
    constexpr auto attempt = npcAttemptEventName;
    constexpr std::uint32_t day = 86400;
    for (const bool expiryFirst : {true, false}) {
        const auto home = root / (expiryFirst ? "expiry-first" : "uptake-first");
        const bool generated = kind == ContestedOffer::Generated;
        Fixture fixture(content, reader, home, {.status = 1, .empty = generated,
                                               .boardAccess = generated && !expiryFirst});
        auto &initial = *fixture.game.state();
        if (generated) {
            const auto before = initial;
            auto result = MissionGeneration(content).computerHacked(
                initial, Test::npcTraceTarget, AccessLog{initial.date, "127.0.0.1", "PLAYER"},
                [&](std::string_view key) { return reader.read(key); });
            require(initial.sameWorld(before) && result.result.mission == initial.missionBoard->nextMissionId &&
                        result.state.missionBoard->offers.size() == 1,
                    "The fictional incident did not generate one trace offer");
            const auto &offer = result.state.missionBoard->offers.front();
            require(offer.mission.id == result.result.mission && offer.date == initial.date &&
                        offer.mission.type == 6 && offer.mission.npcPriority && offer.mission.paymentStatus == 0 &&
                        offer.mission.traceHacker == "PLAYER" && offer.mission.traceReceiver == "" &&
                        offer.mission.links == std::vector<std::string>{Test::npcTraceTarget} &&
                        offer.mission.codes.size() == 1 && offer.mission.codes.front().address == Test::npcTraceTarget,
                    "Generated trace offer lost its priority, captured suspect, link or code");
            const auto agedDate = offer.date + 31 * day - 1;
            initial = std::move(result.state);
            initial.findPerson(fixture.investigator)->ratings.uplink = 30;
            initial.date = agedDate;
        }
        const auto due = initial.date + 1;
        auto &board = *initial.missionBoard;
        if (!generated)
            board.offers.front().date = due - 31 * day;
        const auto contested = board.offers.front();
        auto survivor = contested;
        survivor.mission.id = static_cast<std::uint32_t>(board.nextMissionId++);
        survivor.minimumRating = 99;
        // The first offer survives expiry and is beyond the investigator's rating.
        board.offers.insert(board.offers.begin(), survivor);
        const auto investigator = initial.findPerson(fixture.investigator)->name;
        const auto balance = [](const SessionState &world) {
            return std::get<OwnedFinancialAccount>(world.financial->banks.front().accounts.find(50)->value).balance;
        };
        const auto startingBalance = balance(initial);
        const auto startingFinancial = initial.financial;
        const auto originalRecords = initial.findComputer(Test::npcTraceTarget)->records;
        quiet(content, initial, due);
        auto &schedule = *initial.worldSchedule;
        std::erase_if(schedule.events, [expiry, uptake](const auto &event) {
            return Test::matchesScheduledEvent(expiry)(event) || Test::matchesScheduledEvent(uptake)(event);
        });
        schedule.insertPack(due, Test::basePackEvent(expiryFirst ? expiry : uptake));
        schedule.insertPack(due, Test::basePackEvent(expiryFirst ? uptake : expiry));
        auto expected = schedule;
        const SessionStorage storage(home);
        const auto reopen = [&] {
            fixture.game.save(storage, content);
            auto opening = prepareSession(storage, content, fixture.profile, {}, {}, nullptr, reader);
            require(opening.state()->sameWorld(*fixture.game.state()), "Tied expiry and uptake changed across reload");
            fixture.game.publish(opening, content);
        };
        const auto advance = [&](std::uint32_t now) -> const SessionState & {
            auto &world = *fixture.game.state();
            world.date = now;
            world.worldNextUpdate = now - 1;
            auto update = fixture.game.prepareWorldUpdate();
            fixture.game.commitSecurity(update);
            return *fixture.game.state();
        };

        reopen();
        if (generated && !expiryFirst) {
            verifySelfTraceRefusal(fixture.game, content, contested);
            reopen();
        }
        const auto &atDeadline = advance(due);
        require(atDeadline.worldSchedule == expected && atDeadline.missionBoard->offers == std::vector{survivor, contested} &&
                    queue(atDeadline, fixture.investigator).missions.empty() && balance(atDeadline) == startingBalance,
                "Expiry or uptake ran at deadline equality");

        const auto beforeDispatch = atDeadline;
        const auto &after = advance(due + 1);
        require(after.missionBoard->offers == std::vector{survivor} &&
                    queue(after, fixture.investigator).missions ==
                        (expiryFirst ? std::vector<SessionMission>{} : std::vector{contested.mission}) &&
                    balance(after) == startingBalance + (expiryFirst || generated ? 0 : contested.mission.payment / 2),
                "Tied expiry and uptake did not respect their saved callback order");

        if (generated) {
            const auto &codes = queue(after, fixture.investigator).codes;
            const auto &code = contested.mission.codes.front();
            require(after.financial == startingFinancial && after.account == beforeDispatch.account &&
                        after.missions == beforeDispatch.missions && after.links == beforeDispatch.links &&
                        after.codes == beforeDispatch.codes &&
                        after.findComputer(Test::npcTraceTarget)->records == originalRecords &&
                        (std::ranges::find(codes, code) != codes.end()) == !expiryFirst,
                    "Trace expiry or dispatch changed the ledger, account or queue code");
        }
        std::optional<std::uint32_t> attemptDate;
        expected.events.erase(expected.events.begin(), expected.events.begin() + 2);
        if (expiryFirst) {
            expected.insertPack(due + 7 * day, Test::basePackEvent(expiry));
            expected.insertPack(due + 28800, Test::basePackEvent(uptake));
        } else {
            const auto event = std::ranges::find_if(after.worldSchedule->events, isNpcAttemptEvent);
            require(event != after.worldSchedule->events.end() && npcAttemptInvestigator(*event) == investigator &&
                        (event->date == due + 3600 || event->date == due + 7200),
                    "Uptake did not schedule a named attempt relative to its notification");
            attemptDate = event->date;
            expected.insertPack(*attemptDate, Test::basePackEvent(attempt, investigator));
            expected.insertPack(due + 28800, Test::basePackEvent(uptake));
            expected.insertPack(due + 7 * day, Test::basePackEvent(expiry));
        }
        require(after.worldSchedule == expected, "Tied expiry and uptake lost successor insertion order");
        reopen();
        if (generated && attemptDate) {
            const auto &waiting = advance(*attemptDate);
            const auto recent = waiting.findHost(Test::npcTraceTarget)->recentHacks.recent;
            require(queue(waiting, fixture.investigator).missions == std::vector{contested.mission} &&
                        Test::firstScheduledDeadline(*waiting.worldSchedule, attempt) == attemptDate,
                    "Saved trace attempt ran at its exact deadline");
            const auto &completed = advance(*attemptDate + 1);
            require(queue(completed, fixture.investigator).missions.empty() &&
                        !Test::firstScheduledDeadline(*completed.worldSchedule, attempt) &&
                        completed.missionBoard->offers == std::vector{survivor} &&
                        completed.findHost(Test::npcTraceTarget)->recentHacks.recent == recent + 1,
                    "Saved generated trace attempt lost its caught effect or did not retire its assignment");
            reopen();
        }
    }
}
void recordUptake(const ContentSet &content, const Resources::Reader &reader, const fs::path &home) {
    Fixture fixture(content, reader, home, {.status = 1});
    auto &state = *fixture.game.state();
    auto &mission = state.missionBoard->offers.front().mission;
    mission.type = 4;
    mission.traceHacker.reset();
    mission.traceReceiver.reset();
    mission.recordChange = SessionRecordChange{"Zoë Person", "University", "Physics", "Class 1"};
    const auto offered = mission;
    const auto playerAccount = state.account;
    const auto investigatorName = state.findPerson(fixture.investigator)->name;
    const auto npcAccount = [](const SessionState &world) -> const OwnedFinancialAccount & {
        return std::get<OwnedFinancialAccount>(world.financial->banks.front().accounts.find(50)->value);
    };
    const auto balanceBefore = npcAccount(state).balance;
    const auto logsBefore = npcAccount(state).logs.entries().size();

    auto pending = fixture.game.prepareWorldUpdate();
    require(pending.dispatchesWorld(), "Record uptake did not dispatch the due event");
    fixture.game.commitSecurity(pending);
    require(state.missionBoard->offers.empty() &&
                queue(state, fixture.investigator).missions == std::vector{offered} &&
                state.account == playerAccount && npcAccount(state).balance == balanceBefore + offered.payment / 2 &&
                npcAccount(state).logs.entries().size() == logsBefore + 1,
            "Record uptake changed the offer facts or applied the wrong advance");
    const auto &events = state.worldSchedule->events;
    const auto attempt = std::ranges::find_if(events, isNpcAttemptEvent);
    require(attempt != events.end() && npcAttemptInvestigator(*attempt) == investigatorName &&
                (attempt->date == fixture.notified + 3600 || attempt->date == fixture.notified + 7200) &&
                std::ranges::count_if(events, isNpcAttemptEvent) == 1,
            "Record uptake did not schedule one named attempt from its notification");

    const SessionStorage storage(home);
    fixture.game.save(storage, content);
    auto opening = prepareSession(storage, content, fixture.profile, {}, {}, nullptr, reader);
    require(opening.state()->sameWorld(state), "Record uptake changed queue, ledger or schedule across reload");
    fixture.game.publish(opening, content);
}
struct GeneratedRecordOfferCase {
    const char *target;
    const char *field;
    const char *original;
    const char *requested;
    std::uint32_t seed;
};

void generatedRecordUptake(const ContentSet &content, const Resources::Reader &reader, const fs::path &home,
                           const GeneratedRecordOfferCase &test) {
    constexpr std::uint32_t hour = 3600;
    constexpr std::string_view dispatch = "npc-dispatch";
    constexpr auto attempt = npcAttemptEventName;
    Fixture fixture(content, reader, home, {.empty = true});
    auto &game = fixture.game;
    auto &initial = *game.state();
    auto &target = *std::ranges::find(initial.companyWorld->computers, test.target, &SessionComputer::address);
    const auto subject = initial.findPerson(9)->name;
    target.records = {};
    target.records.append({{"Name", subject}, {test.field, test.original}});
    const auto bank = target.records;
    const auto employer = target.company;
    // Match the generation oracle's one eligible employer and its single company draw.
    std::erase_if(initial.companyWorld->companies, [&](const auto &company) { return company.name != employer; });
    initial.uplinkRating = 3;
    initial.randomSeed = test.seed;
    initial = MissionGeneration(content).generate(initial);
    const auto &offers = initial.missionBoard->offers;
    require(offers.size() == 1, "Expected one generated record offer for NPC uptake");
    const auto offer = offers.front();
    const auto &mission = offer.mission;
    require(mission.type == 4 && mission.target == test.target && mission.recordChange ==
                SessionRecordChange{subject, test.field, test.requested, test.requested} &&
                !mission.npcPriority && mission.paymentStatus == 0 && offer.date == initial.date,
            "The uptake fixture did not generate the expected ordinary record offer");

    const auto investigator = fixture.investigator;
    const auto name = initial.findPerson(investigator)->name;
    initial.date = offer.date + 7 * 24 * hour;
    const auto firstDeadline = initial.date - 1;
    const auto secondDeadline = firstDeadline + 8 * hour;
    quiet(content, initial, firstDeadline);

    const SessionStorage storage(home);
    const auto reopen = [&] {
        const auto before = *game.state();
        game.save(storage, content);
        auto opening = prepareSession(storage, content, fixture.profile, {}, {}, nullptr, reader);
        require(opening.state()->sameWorld(before), "Generated record uptake or its schedule changed on reopening");
        game.publish(opening, content);
    };
    const auto advance = [&](std::uint32_t now) -> const SessionState & {
        auto &live = *game.state();
        live.date = now;
        live.worldNextUpdate = now - 1;
        auto update = game.prepareWorldUpdate();
        require(update.dispatchesWorld(), "The record uptake checkpoint skipped the world update");
        game.commitSecurity(update);
        return live;
    };
    reopen();

    const auto &atAge = advance(firstDeadline + 1);
    require(atAge.missionBoard->offers == std::vector{offer} && queue(atAge, investigator).missions.empty() &&
                !Test::firstScheduledDeadline(*atAge.worldSchedule, attempt) &&
                Test::firstScheduledDeadline(*atAge.worldSchedule, dispatch) == secondDeadline,
            "NPC uptake did not respect the record offer's strict seven-day age gate");
    const auto before = atAge;
    const auto &assigned = advance(secondDeadline + 1);
    const auto &events = assigned.worldSchedule->events;
    const auto named = std::ranges::find_if(events, isNpcAttemptEvent);
    require(assigned.missionBoard->offers.empty() && assigned.missions == before.missions &&
                queue(assigned, investigator).missions == std::vector{mission} &&
                queue(assigned, investigator).links == std::vector<std::string>{mission.target, Test::companyPublic} &&
                assigned.financial == before.financial && assigned.account == before.account &&
                assigned.findComputer(mission.target)->records == bank &&
                Test::firstScheduledDeadline(*assigned.worldSchedule, dispatch) == secondDeadline + 8 * hour &&
                named != events.end() && npcAttemptInvestigator(*named) == name &&
                named->date >= secondDeadline + hour && named->date <= secondDeadline + 4 * hour &&
                (named->date - secondDeadline) % hour == 0 &&
                std::ranges::count_if(events, isNpcAttemptEvent) == 1,
            "Generated record uptake lost the objective, link, or named attempt, or published a payment");
    const auto attemptDate = named->date;
    reopen();

    const auto &waiting = advance(attemptDate);
    require(queue(waiting, investigator).missions == std::vector{mission} &&
                Test::firstScheduledDeadline(*waiting.worldSchedule, attempt) == attemptDate,
            "The record attempt ran at its deadline equality");
    const auto beforeAttempt = waiting;
    const auto &finished = advance(attemptDate + 1);
    require(queue(finished, investigator).missions.empty() &&
                queue(finished, investigator).links == queue(beforeAttempt, investigator).links &&
                !Test::firstScheduledDeadline(*finished.worldSchedule, attempt) &&
                Test::firstScheduledDeadline(*finished.worldSchedule, dispatch) == secondDeadline + 8 * hour &&
                finished.missionBoard == beforeAttempt.missionBoard && finished.missions == beforeAttempt.missions &&
                finished.financial == beforeAttempt.financial && finished.account == beforeAttempt.account &&
                finished.findComputer(mission.target)->records == bank,
            "The default record attempt did not consume only the queued mission and its event");
    reopen();
}

enum class AdmissionWinner { Player, Npc };
void admissionRace(const ContentSet &content, const Resources::Reader &reader, const fs::path &home,
                   AdmissionWinner winner) {
    Fixture f(content, reader, home, {.boardAccess = true});
    auto &state = *f.game.state();
    auto &offer = state.missionBoard->offers.front();
    const auto id = offer.mission.id;
    offer.mission = state.missions.front();
    offer.mission.id = id;
    offer.mission.npcPriority = true;
    constexpr auto payment = 100;
    if (winner == AdmissionWinner::Player) {
        offer.mission.payment = payment;
        offer.mission.paymentStatus = 1;
    }
    offer.minimumRating = 0;
    offer.acceptRating = 0;
    auto connection = f.game.prepareConnection({"127.0.0.1", Test::companyPublic}, true, content);
    f.game.commitConnection(connection);
    auto authentication = f.game.prepareAuthentication(f.profile.registration.name, f.profile.registration.password);
    require(authentication.has_value(), "Race fixture authentication failed");
    f.game.commitAuthentication(*authentication);
    auto admission = f.game.prepareMissionAdmission(id, content);
    require(admission.outcome() == MissionAdmissionOutcome::Accepted, "Race did not prepare Player admission");
    const auto account = state.account;
    const auto missions = state.missions;
    const auto links = state.links;
    const auto codes = state.codes;
    auto update = f.game.prepareWorldUpdate();
    require(update.dispatchesWorld(), "Race did not dispatch the due event");
    if (winner == AdmissionWinner::Player) {
        f.game.commitMissionAdmission(admission);
        require(state.account.balance == account.balance + payment / 2 &&
                    state.missionBoard->offers.empty() && state.missions.size() == missions.size() + 1 &&
                    state.missions.back().id == id,
                "Player admission did not pay the advance or transfer the offer");
        const auto accepted = encodeSessionRecord(state, content);
        const auto acceptedAccount = state.account;
        const auto acceptedMissions = state.missions;
        const auto acceptedLinks = state.links;
        const auto acceptedCodes = state.codes;
        bool rejected = false;
        try { f.game.commitSecurity(update); } catch (...) { rejected = true; }
        require(rejected && encodeSessionRecord(state, content) == accepted,
                "Stale NPC update changed the Player admission");
        auto retry = f.game.prepareWorldUpdate();
        require(retry.dispatchesWorld(), "Retry did not dispatch the due event");
        f.game.commitSecurity(retry);
        require(state.missionBoard->offers.empty() &&
                std::ranges::none_of(state.npcWorld->people, [id](const auto &person) {
                    return std::ranges::any_of(person.missions, [id](const auto &mission) { return mission.id == id; });
                }), "Retry assigned the Player mission to an NPC");
        require(state.account == acceptedAccount && state.missions == acceptedMissions &&
                state.links == acceptedLinks && state.codes == acceptedCodes,
                "Retry changed Player admission effects");
        const auto successor = std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent("npc-dispatch"));
        require(successor != state.worldSchedule->events.end() && successor->date == f.notified + 28800 &&
                    std::ranges::count_if(state.worldSchedule->events, Test::matchesScheduledEvent("npc-dispatch")) == 1 &&
                    std::ranges::none_of(state.worldSchedule->events, [](const auto &event) {
                        return isNpcAttemptEvent(event);
                    }),
                "Retry did not schedule exactly one NPC successor without an attempt");
        return;
    }
    f.game.commitSecurity(update);
    require(state.missionBoard->offers.empty() && queue(state, f.investigator).missions.size() == 1 &&
                queue(state, f.investigator).missions.front().id == id,
            "Due NPC dispatch did not take the offered mission");
    require(std::ranges::count_if(state.npcWorld->people, [id](const auto &person) {
        return std::ranges::any_of(person.missions, [id](const auto &mission) { return mission.id == id; });
    }) == 1, "NPC dispatch assigned the offer more than once");
    const auto successor = std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent("npc-dispatch"));
    require(successor != state.worldSchedule->events.end() && successor->date == f.notified + 28800,
            "NPC dispatch omitted its successor");
    require(state.account == account && state.missions == missions && state.links == links && state.codes == codes,
            "NPC dispatch changed Player admission effects");
    const auto after = encodeSessionRecord(state, content);
    bool rejected = false;
    try { f.game.commitMissionAdmission(admission); } catch (...) { rejected = true; }
    require(rejected && encodeSessionRecord(state, content) == after,
            "Stale Player admission changed the world after NPC uptake");
}
void boundaries(const ContentSet &content,const Resources::Reader &reader,const fs::path &root) {
    for(const auto kind:{"queue-full","log-full","unknown-rank","unknown-finance","unknown-cohort"}) {
        Fixture f(content,reader,root/kind,{.status=2});auto &state=*f.game.state();
        if(std::string_view(kind)=="queue-full") {
            auto &pending=*std::ranges::find(state.npcWorld->people,7,&SessionNpcPerson::person);
            while(pending.missions.size()<256) {
                auto mission=state.missionBoard->offers.front().mission;mission.id=state.missionBoard->nextMissionId++;
                pending.missions.push_back(std::move(mission));
            }
        } else if(std::string_view(kind)=="log-full") {
            auto *logs=state.financial->banks[0].accounts.ownedLogs(50);require(logs,"Missing fixture account logs");
            while(logs->entries().size()<AccessLogBank::maxSlots)logs->append({state.date,"unknown","fixture",1,0,{}});
        } else if(std::string_view(kind)=="unknown-rank")state.findPerson(7)->ratings.uplink.reset();
        else if(std::string_view(kind)=="unknown-finance")state.financial.reset();
        else state.actorWorld.reset();
        state.validate(content);const auto before=hash(state,content);bool rejected=false;
        try{(void)f.game.prepareWorldUpdate();}catch(...){rejected=true;}
        require(rejected&&hash(state,content)==before,"A capacity or required-history failure published partial uptake");
    }
}
void showAccount(const IcuData &icu,const ContentSet &content,GameSession &game,const FontSet &fonts,
        const Resources &resources, SDL_Renderer &renderer,std::int32_t expected,bool translated=false) {
    auto connection=game.prepareConnection({"127.0.0.1",Test::companyInternal},true,content);game.commitConnection(connection);
    const auto *record=game.state()->findComputer(Test::companyInternal)->records.first("Name","50");require(record,"Account credential missing");
    auto login=game.prepareAuthentication("50",*record->field("Password"));require(bool(login),"Cannot authenticate the captured current account");
    game.commitAuthentication(*login);
    ButtonManager buttons;MessageBox messages(icu,buttons,fonts,content,"en",1024,768);
    Theme theme;
    ViewSource source(icu, content, {fonts, theme}, resources, "en");
    auto page = prepareBankOverview(renderer, source, buttons, messages, game, 1000, FinancialAccountReference{Test::companyInternal, 50});
    page->advance(7000);require(!page->takeError(7000),"Existing account page rejected the saved NPC result");
    const auto value=buttons.get("accountscreen_balance"),label=buttons.get("accountscreen_balance_title");
    require(value&&value->caption==std::to_string(expected)&&label&&label->caption==(translated?"NPC balance":"Balance"),
        "Account page did not display the retained selected advance or catalog-only label");
    require(SDL_SetRenderDrawColor(&renderer,255,255,255,255)&&SDL_RenderClear(&renderer),"Cannot clear recurring UI frame");
    page->draw();require(SDL_RenderPresent(&renderer),"Cannot present recurring account page");
}
void recurring(const IcuData &icu,const fs::path &base,const fs::path &root,const Resources &resources,
        const fs::path &font,bool restart) {
    const auto reader = resources.reader();
    require(SDL_Init(SDL_INIT_VIDEO),"Cannot initialize recurring UI");
    struct Quit {~Quit(){SDL_Quit();}} quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("NPC uptake",1024,768,SDL_WINDOW_HIDDEN),SDL_DestroyWindow);
    require(bool(window),"Cannot create recurring UI window");
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
    require(bool(renderer),"Cannot create recurring UI renderer");
    FontSet fonts(Detail::readFile(font,16*1024*1024));
    for(const auto name:{"default","custom"}) {
        const bool custom=std::string_view(name)=="custom";
        const auto content=custom?ContentSet::load({base,root/"custom"},&icu):ContentSet::load({base},&icu);
        const auto step=[&](GameSession &game,const fs::path &home) {
            auto &state=*game.state();const auto notification=std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent("npc-dispatch"));
            require(notification!=state.worldSchedule->events.end(),"Saved recurring uptake phase is absent");
            state.date=notification->date+3;state.worldNextUpdate=0;
            auto prepared=game.prepareWorldUpdate();game.commitSecurity(prepared);game.save(SessionStorage(home),content);
        };
        const auto expectedBalance=custom?-221:103;
        const auto expectedFile=root/(std::string(name)+"-recurring.bin");
        if(!restart) {
            for(const auto mode:{"uninterrupted","restarted"}) {
                // Keep recurring advance acceptance on the native nonfatal action.
                Fixture f(content,reader,root/(std::string(name)+"-"+mode),{.status=2,.action=1,.custom=custom});
                auto &state=*f.game.state();
                for(unsigned i=0;i<2;++i) {
                    auto offer=state.missionBoard->offers.front();offer.mission.id=state.missionBoard->nextMissionId++;
                    state.missionBoard->offers.push_back(std::move(offer));
                }
                step(f.game,f.home);
                if(std::string_view(mode)=="uninterrupted") {
                    step(f.game,f.home);step(f.game,f.home);
                    const auto bytes=encodeSessionRecord(*f.game.state(),content);
                    std::ofstream output(expectedFile,std::ios::binary);output.write(reinterpret_cast<const char *>(bytes.data()),bytes.size());
                    require(bool(output),"Cannot retain uninterrupted comparison");
                    showAccount(icu,content,f.game,fonts,resources,*renderer,expectedBalance);
                }
            }
        } else {
            const auto home=root/(std::string(name)+"-restarted");SessionStorage storage(home);OnboardingProfile profile;
            require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"Recurring checkpoint is absent");
            auto opening=prepareSession(storage,content,profile,{}, {},nullptr,reader);GameSession game;game.publish(opening,content);
            step(game,home);step(game,home);
            require(encodeSessionRecord(*game.state(),content)==Detail::readFile(expectedFile,4*1024*1024),
                "Process restart changed recurring world, RNG, schedule or event order");
            showAccount(icu,content,game,fonts,resources,*renderer,expectedBalance);
            const auto translated=custom?ContentSet::load({base,root/"custom",root/"translation"},&icu):ContentSet::load({base,root/"translation"},&icu);
            const auto saved=storage.load(profile,translated);require(saved.has_value(),"Translated recurring save is absent");
            auto changed=prepareSession(storage,translated,profile,{}, {},nullptr,reader);GameSession translatedGame;translatedGame.publish(changed,translated);
            require(translatedGame.state()->sameWorld(saved->state),"Catalog-only selection changed captured gameplay");
            showAccount(icu,translated,translatedGame,fonts,resources,*renderer,expectedBalance,true);
        }
    }
}
void inspect(const ContentSet &changed,const fs::path &root,const Resources::Reader &reader) {
    for(const auto run:{"on","off"})for(const auto name:{"default","half","negative","wrapped","no-account","empty","birth","birth-empty","custom"}) {
        SessionStorage storage(root/run/name);OnboardingProfile profile;
        require(OnboardingProfiles(root/run/name).load("Agent",profile).succeeded(),"Saved uptake profile is absent");
        const auto saved=storage.load(profile,changed);require(saved.has_value(),"Saved uptake state is absent");
        if(std::string_view(name)=="half" || std::string_view(name)=="custom")
            require(queue(saved->state,7).missions.back().traceReceiver==std::optional<std::string>(""),
                "Fresh changed-provider inspection lost the generated empty receiver");
        auto opening=prepareSession(storage,changed,profile,{}, {},nullptr,reader);GameSession game;game.publish(opening,changed);
        require(game.state()->sameWorld(saved->state),"Fresh changed-provider opening replayed a known uptake phase");
    }
    for(const auto name:{"default-uninterrupted","default-restarted","custom-uninterrupted","custom-restarted"}) {
        SessionStorage storage(root/name);OnboardingProfile profile;
        require(OnboardingProfiles(root/name).load("Agent",profile).succeeded(),"Recurring inspection profile is absent");
        const auto saved=storage.load(profile,changed);require(saved.has_value(),"Recurring inspection save is absent");
        auto opening=prepareSession(storage,changed,profile,{}, {},nullptr,reader);GameSession game;game.publish(opening,changed);
        require(game.state()->sameWorld(saved->state),"Changed provider replayed a completed recurring effect");
    }
}
}
int main(int argc,char **argv) {
    try {
        if(argc!=6&&argc!=7)return 2;
        const IcuData icu{fs::path(argv[1])};const fs::path base=argv[2],root=argv[3];
        const auto content=ContentSet::load({base},&icu);Resources resources;resources.load(root/"dataset",ResourceVariant::MacOS);
        const auto selected=[&](const char *name){return ContentSet::load({base,root/name},&icu);};
        if(std::string_view(argv[4])=="inspect") {inspect(selected("cadence-error"),root,resources.reader());return 0;}
        if(std::string_view(argv[4]).starts_with("recurring")) {
            recurring(icu,base,root,resources,argv[5],std::string_view(argv[4])=="recurring-restart");return 0;
        }
        if(argc==7)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        const auto home=root/argv[4];
        exercise(content,resources.reader(),home/"default",{.oldHead=true,.journey=true});
        exercise(content,resources.reader(),home/"half",{.payment=101,.status=1,.generated=true});
        exercise(content,resources.reader(),home/"negative",{.payment=-101,.status=1});
        exercise(content,resources.reader(),home/"wrapped",{.payment=INT32_MIN,.status=2});
        exercise(content,resources.reader(),home/"no-account",{.status=2,.noAccounts=true});
        exercise(content,resources.reader(),home/"empty",{.empty=true});
        exercise(content,resources.reader(),home/"birth",{.factory=true});
        exercise(content,resources.reader(),home/"birth-empty",{.factory=true,.empty=true});
        exercise(selected("custom"),resources.reader(),home/"custom",{.status=2,.custom=true,.generated=true});
        if(argc==6) {
            for(const auto name:{"assignment-error","assignment-budget","assignment-double","delay-error","cadence-error"})
                failures(selected(name),resources.reader(),root/(std::string("failed-")+name),{.status=2},
                    std::string_view(name).starts_with("assignment")?"hacker-elite:missions.npc-assignment":"hacker-elite:missions.npc-dispatch");
            failures(selected("factory-error"),resources.reader(),root/"failed-factory",{.factory=true},"hacker-elite:world.person-factory");
            for (const auto *name : {"early-selection", "missing-attempt", "duplicate-attempt"})
                failures(selected(name), resources.reader(), root / name, {.status = 1},
                         "hacker-elite:missions.npc-dispatch-flow");
            skipUptake(selected("skip-flow"), resources.reader(), root / "skip-flow-profile");
            const auto failedEvent = selected("event-error");
            Fixture failed(failedEvent, resources.reader(), root / "failed-event");
            const auto eventBefore = hash(*failed.game.state(), failedEvent);
            bool eventRejected = false;
            try {
                (void)failed.game.prepareWorldUpdate();
            } catch (const ScriptError &error) {
                eventRejected = error.reason == ScriptFailure::Runtime &&
                    std::string_view(error.what()) == "Scheduled pack event evaluation failed";
            }
            require(eventRejected && hash(*failed.game.state(), failedEvent) == eventBefore,
                    "Pack event failure published partial uptake or exposed its error text");
            boundaries(content,resources.reader(),root/"boundaries");
            pairedUptake(icu, content, base, resources.reader(), root / "paired");
            investigatorResolutionReplay(icu, content, base, resources.reader(), root);
            tiedExpiryAndUptake(content, resources.reader(), root / "expiry-uptake", ContestedOffer::Authored);
            tiedExpiryAndUptake(content, resources.reader(), root / "generated-trace-expiry", ContestedOffer::Generated);
            recordUptake(content, resources.reader(), root / "record-uptake");
            generatedRecordUptake(content, resources.reader(), root / "generated-academic-uptake",
                                  {"academic", "Other", "Existing qualification", "Certified systems engineer", 2891740189u});
            generatedRecordUptake(content, resources.reader(), root / "generated-social-uptake",
                                  {"social", "Personal Status", "Employed", "Deceased", 5u});
            generatedRecordUptake(content, resources.reader(), root / "generated-criminal-uptake",
                                  {"criminal", "Convictions", "None", "Robbery", 1u});
            admissionRace(content, resources.reader(), root / "admission-npc-first", AdmissionWinner::Npc);
            admissionRace(content, resources.reader(), root / "admission-player-first", AdmissionWinner::Player);
            Fixture cancelled(content,resources.reader(),root/"cancelled");const auto before=hash(*cancelled.game.state(),content);
            auto prepared=cancelled.game.prepareWorldUpdate();cancelled.cancellation->store(true);bool rejected=false;
            try{cancelled.game.commitSecurity(prepared);}catch(...){rejected=true;}
            require(rejected&&hash(*cancelled.game.state(),content)==before,"Cancelled uptake published partial effects");
        }
        return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
