// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "session_record_frame.h"
#include "npc_trace_fixture.h"
#include "game/access_codes.h"
#include "game/npc_mission_attempt.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include "content/sha256.h"
#include "resources/detail.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <ranges>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
constexpr auto target="trace-target";
void require(bool value,const char *why) {if(!value)throw std::runtime_error(why);}
template<class F> void rejects(F action, std::string_view stage = {}) {
    try {action();} catch(const std::exception &error) {
        const std::string_view message = error.what();
        require(message.find("npc-attempt-private") == message.npos, "Private attempt text escaped");
        require(stage.empty() || message.find(stage) != message.npos, "NPC attempt failed before the expected stage");
        return;
    }
    throw std::runtime_error("Expected NPC attempt rejection");
}
OnboardingProfile profile(const ContentSet &content) {
    return {{"Agent","npc-attempt-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
}
SessionState fixture(const ContentSet &content,int action=31,bool mailbox=false,int status=0) {
    auto state=createSession(content,profile(content),{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addNpcTraceWorld(state,action,mailbox,status);
    state.validate(content);return state;
}
SecurityResetSource source(const Resources::Reader &reader) {return [reader](std::string_view key){return reader.read(key);};}
struct ReadyAttempt { SessionState state; NpcAttemptObservation observation; };
ReadyAttempt prepare(const ContentSet &content,const SessionState &before,std::string_view investigator,
        const SecurityResetSource &reader={}) {
    auto detached=before;auto schedule=std::move(*detached.worldSchedule);detached.worldSchedule.reset();
    auto result=prepareNpcMissionAttempt(content,detached,schedule,investigator,reader);
    result.state.worldSchedule=std::move(result.schedule);result.state.validate(content);
    return {std::move(result.state),std::move(result.observation)};
}
SessionMission traceTransferHead(SessionState &state) {
    auto traceTransfer = state.missions.front();
    traceTransfer.id = state.missionBoard->nextMissionId++;
    traceTransfer.type = 3;
    traceTransfer.difficulty = 5;
    traceTransfer.payment = 7000;
    traceTransfer.target = Test::companyInternal;
    traceTransfer.links = {traceTransfer.target};
    traceTransfer.data.clear();
    traceTransfer.displayFile.clear();
    traceTransfer.financialQuery = SessionFinancialQuery{50, FinancialQueryMode::TraceTransfer, "Other owner"};
    return traceTransfer;
}
void privateChecks(const ContentSet &content,const Resources::Reader &reader) {
    for(int action=0;action<32;++action)for(bool mailbox:{false,true}) {
        const auto before=fixture(content,action,mailbox);
        const auto original=encodeSessionRecord(before,content);
        const auto result=prepare(content,before,before.population->people[1].name,source(reader));
        const auto &after=result.state;
        require(result.observation.outcome==NpcAttemptOutcome::Caught && after.npcWorld->people[1].missions.empty(),"NPC trace did not catch before removing its head");
        require(after.account==before.account && after.population->people[1].ratings==before.population->people[1].ratings &&
            after.missions==before.missions && after.missionBoard==before.missionBoard,"Investigation used Player rewards or changed assignment identity");
        require(after.findHost(target)->recentHacks.recent==before.findHost(target)->recentHacks.recent+1,"Caught prefix did not increment recent hacks");
        require(after.worldSchedule->events.size()==before.worldSchedule->events.size()+2*std::size_t(bool(action&8)+bool(action&16)),"Independent legal request branches were lost");
        const auto actor=mailbox?SessionActorReference(MailboxActor{"Fixture Company"}):SessionActorReference(PersonActor{7});
        const auto connection=after.findActorConnection(actor);
        if(action&1)require(connection && *connection && (*connection)->trace==0 && (*connection)->cursor==0 &&
            (*connection)->route==std::vector<std::string>{std::string(*after.actorFacts(actor)->localHost)},"Caught connection did not reset");
        require(encodeSessionRecord(before,content)==original,"Attempt changed its source candidate");
        require(decodeSessionRecord(encodeSessionRecord(after,content),after.profile,content).sameWorld(after),"Attempt codec changed accepted outcomes");
    }
    auto skipped=fixture(content,31,false,1);
    const auto skip=prepare(content,skipped,skipped.population->people[1].name,source(reader));
    require(skip.observation.outcome==NpcAttemptOutcome::Skipped && skip.state.randomSeed==skipped.randomSeed &&
        skip.state.findHost(target)->recentHacks==skipped.findHost(target)->recentHacks,"Nonzero culprit status did not skip caught effects");
    auto empty=skipped;empty.npcWorld->people[1].missions.clear();empty.population->people[1].ratings.uplink.reset();empty.population->people[1].agent.reset();
    require(prepare(content,empty,empty.population->people[1].name).state.sameWorld(empty),"Empty queue required rank or invented an attempt");
    auto missing=skipped;missing.companyWorld->computers.back().logs.reset();
    rejects([&]{prepare(content,missing,missing.population->people[1].name);});
    auto unknown=fixture(content,31,true);unknown.actorWorld->mailboxes[0].status.reset();
    const auto original=encodeSessionRecord(unknown,content);
    rejects([&]{prepare(content,unknown,unknown.population->people[1].name,source(reader));});
    require(encodeSessionRecord(unknown,content)==original,"Unknown culprit status published recovery or removed the head");
    auto unsupported=skipped;const auto id=unsupported.npcWorld->people[1].missions.front().id;
    unsupported.npcWorld->people[1].missions.front()=unsupported.missions.front();
    unsupported.npcWorld->people[1].missions.front().id=id;
    unsupported.validate(content);
    const auto ignored=prepare(content,unsupported,unsupported.population->people[1].name,source(reader));
    require(ignored.observation.outcome==NpcAttemptOutcome::Ignored&&ignored.state.npcWorld->people[1].missions.empty(),
        "Named-file attempt did not preserve native no-op head removal");

    auto financial = fixture(content);
    auto &missions = financial.npcWorld->people[1].missions;
    const auto traceTransfer = traceTransferHead(financial);
    missions.insert(missions.begin(), traceTransfer);
    financial.validate(content);

    auto expected = financial;
    expected.npcWorld->people[1].missions.erase(expected.npcWorld->people[1].missions.begin());
    const auto financialAttempt = prepare(content, financial, financial.population->people[1].name, source(reader));
    require(financialAttempt.observation.outcome == NpcAttemptOutcome::Ignored &&
                financialAttempt.observation.mission == traceTransfer.id && financialAttempt.state.sameWorld(expected),
            "TraceTransfer changed the world beyond dropping the NPC queue head");
}
void staggered(const ContentSet &content, const ContentSet &rejected, const Resources::Reader &reader,
               const fs::path &home) {
    fs::create_directories(home);
    const auto p = profile(content);
    auto checkpoint = p;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(home);
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(), "Cannot create staggered profile");
    SessionStorage storage(home);
    auto initial = fixture(content);
    auto &missions = initial.npcWorld->people[1].missions;
    missions.clear();
    for (int i = 0; i < 2; ++i) {
        auto mission = initial.missions.front();
        mission.id = initial.missionBoard->nextMissionId++;
        missions.push_back(std::move(mission));
    }
    missions.push_back(traceTransferHead(initial));
    const auto heads = missions;
    initial.loanInterestNext = initial.date + 100000;
    for (auto &event : initial.worldSchedule->events) event.date = *initial.loanInterestNext;
    const auto firstDeadline = initial.date + 10;
    const auto secondDeadline = initial.date + 20;
    const auto &investigator = initial.population->people[1].name;
    initial.worldSchedule->insertPack(firstDeadline, Test::basePackEvent("npc-attempt", investigator));
    initial.worldSchedule->insertPack(secondDeadline, Test::basePackEvent("npc-attempt", investigator));
    initial.generation = 0;
    storage.save(initial, content);
    auto opening = prepareSession(storage, content, p, {}, {}, nullptr, reader);
    auto retained = opening.state()->worldSchedule->events | std::views::filter([&](const auto &event) {
        return event.sequence < initial.worldSchedule->nextSequence;
    });
    require(std::ranges::equal(retained, initial.worldSchedule->events),
            "Opening changed saved attempt identities or execution order");
    GameSession game;
    game.publish(opening, content);
    auto expectedQueue = *game.state()->worldSchedule;
    const auto run = [&](std::uint32_t now, std::size_t consumed) {
        auto &state = *game.state();
        state.date = now;
        state.worldNextUpdate = now - 1;
        auto pending = game.prepareWorldUpdate();
        require(pending.state().worldSchedule == expectedQueue &&
                    std::ranges::equal(pending.state().npcWorld->people[1].missions, heads | std::views::drop(consumed)),
                "Staggered attempt changed the queue at the wrong deadline");
        game.commitSecurity(pending);
    };
    const auto seed = game.state()->randomSeed;
    const auto account = game.state()->account;
    run(firstDeadline, 0);
    expectedQueue.events.erase(expectedQueue.events.begin());
    run(firstDeadline + 1, 1);
    game.save(storage, content);

    const auto saved = storage.load(p, content);
    require(saved.has_value(), "Missing staggered attempt fixture");
    auto legacy = nlohmann::json::parse(saved->record.begin() + 8, saved->record.end() - 4);
    Test::convertToLegacyNpcAttemptRows(legacy);
    Test::writeSessionWireFrame(home / ("Agent.state" + std::to_string(saved->slot)), legacy);

    const auto archived = storage.load(p, rejected);
    require(archived && archived->state.worldSchedule == expectedQueue, "Saved attempt is missing from the queue");
    {
        auto openingRejected = prepareSession(storage, rejected, p, {}, {}, nullptr, reader);
        GameSession failed;
        failed.publish(openingRejected, rejected);
        auto &state = *failed.state();
        state.date = secondDeadline + 1;
        state.worldNextUpdate = secondDeadline;
        const auto before = encodeSessionRecord(state, rejected);
        bool rejectedAttempt = false;
        try {
            failed.prepareWorldUpdate();
        } catch (const ScriptError &error) {
            rejectedAttempt = error.reason == ScriptFailure::Runtime &&
                              std::string_view(error.what()).find("org.example.rejected:rule") != std::string_view::npos;
        }
        require(rejectedAttempt, "Restored event did not use the selected attempt provider");
        require(encodeSessionRecord(state, rejected) == before, "Rejected attempt changed the live world");
        const auto after = storage.load(p, rejected);
        require(after && after->record == archived->record, "Rejected attempt changed the saved world");
    }

    auto restore = prepareSession(storage, content, p, {}, {}, nullptr, reader);
    require(restore.state()->sameWorld(*game.state()), "Reopening changed the remaining head or event");
    game.publish(restore, content);
    run(secondDeadline, 1);
    expectedQueue.events.erase(expectedQueue.events.begin());
    run(secondDeadline + 1, 2);
    require(game.state()->randomSeed == seed && game.state()->account == account,
            "Staggered no-op attempts changed finances or RNG");
}
void replayNamedHandlers(const IcuData &data, const ContentSet &content, const fs::path &base,
                         const Resources::Reader &reader, const fs::path &root, const fs::path &home) {
    const SessionStorage storage(home);
    const auto p = profile(content);
    const auto checkpoint = storage.load(p, content);
    require(checkpoint.has_value(), "Named attempt replay checkpoint is missing");
    const auto &queue = *checkpoint->state.worldSchedule;
    const auto savedAttempt = std::ranges::find_if(queue.events, isNpcAttemptEvent);
    require(savedAttempt != queue.events.end() &&
                isStatelessPackEvent(*savedAttempt, "hacker-elite", "npc-attempt"),
            "Named attempt replay requires a saved pack event");
    const auto openAtDeadline = [&](GameSession &game, const ContentSet &selected) -> SessionState & {
        auto opened = prepareSession(storage, selected, p, {}, {}, nullptr, reader);
        game.publish(opened, selected);
        auto &state = *game.state();
        state.date = savedAttempt->date + 1;
        state.worldNextUpdate = savedAttempt->date;
        return state;
    };
    const auto saveUnchanged = [&] {
        const auto saved = storage.load(p, content);
        return saved && saved->record == checkpoint->record;
    };
    const auto useAlternateEvent = [&](SessionState &state, std::string_view name) {
        auto &events = state.worldSchedule->events;
        const auto entry = std::ranges::find(events, savedAttempt->sequence, &WorldEvent::sequence);
        require(entry != events.end(), "Missing saved investigator event");
        entry->pack.owner = "org.example.flow";
        entry->pack.name = name;
    };
    const auto replay = [&](const ContentSet &selected, std::string_view event = {}) {
        GameSession game;
        auto &state = openAtDeadline(game, selected);
        if (!event.empty()) useAlternateEvent(state, event);
        auto update = game.prepareWorldUpdate();
        game.commitSecurity(update);
        require(saveUnchanged(), "Named attempt handler changed the checkpoint");
        return state;
    };
    const auto reference = replay(content);

    const auto defer = ContentSet::load({base, root / "attempt-handler-defer"}, &data);
    const auto deferred = replay(defer);
    auto expectedQueue = queue;
    expectedQueue.events.erase(expectedQueue.events.begin() + (savedAttempt - queue.events.begin()));
    const auto alternate = ContentSet::load({base, root / "attempt-selected-retain"}, &data);
    const auto retained = replay(alternate);
    require(retained.worldSchedule == expectedQueue && retained.npcWorld == checkpoint->state.npcWorld &&
                retained.randomSeed == checkpoint->state.randomSeed,
            "The alternate attempt rule did not retain the saved assignment");
    expectedQueue.insertPack(savedAttempt->date + 45, savedAttempt->pack);
    require(deferred.worldSchedule == expectedQueue && deferred.npcWorld == checkpoint->state.npcWorld &&
                deferred.randomSeed == checkpoint->state.randomSeed,
            "Deferring a named attempt changed its saved investigator, queue head or RNG");
    const auto script = Detail::readFile(root / "npc_attempt_dispatch.lua", maxScriptSourceBytes);
    bool worldUnchanged = false;
    using enum ScriptKind;
    const auto &savedMissions = checkpoint->state.npcWorld->people[1].missions;
    ScriptProgram failures(std::string(script.begin(), script.end()), "npc_attempt_dispatch.lua", {
        {"same_replay", {String, Boolean}, Boolean, [&](auto args) {
            const auto &provider = std::get<std::string>(args[0]);
            const auto selected = ContentSet::load({base, root / provider}, &data);
            const auto &expected = std::get<bool>(args[1]) ? retained : reference;
            return replay(selected).sameWorld(expected);
        }},
        {"same_registered_replay", {}, Boolean, [&](auto) {
            const auto selected = ContentSet::load({base, root / "attempt-handler-legacy"}, &data);
            return replay(selected, "copied-attempt").sameWorld(reference);
        }},
        {"saved_mission", {Integer}, Integer, [&](auto args) -> ScriptValue {
            const auto slot = std::get<std::int64_t>(args[0]);
            require(slot > 0 && std::uint64_t(slot) <= savedMissions.size(), "Invalid saved mission slot");
            return std::int64_t(savedMissions[slot - 1].id);
        }},
        {"remaining_mission", {String}, Integer, [&](auto args) -> ScriptValue {
            const auto &provider = std::get<std::string>(args[0]);
            const auto missionId = [](const SessionState &world) {
                const auto &missions = world.npcWorld->people[1].missions;
                return missions.size() == 1 ? std::int64_t(missions.front().id) : std::int64_t(0);
            };
            if (provider.empty()) return missionId(reference);
            require(provider == "attempt-queue-second" || provider == "attempt-authored-queue-second",
                    "Unexpected queue provider");
            const auto selected = ContentSet::load({base, root / provider}, &data);
            return missionId(replay(selected));
        }},
        {"declined", {}, Boolean, [&](auto) {
            const auto selected = ContentSet::load({base, root / "attempt-authored-queue-decline"}, &data);
            return replay(selected).sameWorld(retained);
        }},
        {"prepare", {String, Boolean}, String, [&](auto args) -> ScriptValue {
            const auto &provider = std::get<std::string>(args[0]);
            const auto selected = ContentSet::load({base, root / provider}, &data);
            GameSession game;
            auto &state = openAtDeadline(game, selected);
            if (std::get<bool>(args[1])) useAlternateEvent(state, "unregistered-attempt");
            const auto before = encodeSessionRecord(state, selected);
            std::string diagnostic;
            try {
                (void)game.prepareWorldUpdate();
            } catch (const std::exception &error) {
                diagnostic = error.what();
                require(diagnostic.find("npc-attempt-private") == diagnostic.npos, "Private attempt text escaped");
            }
            worldUnchanged = encodeSessionRecord(state, selected) == before;
            return diagnostic;
        }},
        {"contains", {String, String}, Boolean, [](auto args) {
            return std::get<std::string>(args[0]).find(std::get<std::string>(args[1])) != std::string::npos;
        }},
        {"world_unchanged", {}, Boolean, [&](auto) { return worldUnchanged; }},
        {"save_unchanged", {}, Boolean, [&](auto) { return saveUnchanged(); }},
    });
    failures.invoke("run");
}

enum class PlayerRoute { None, Connected, Tracing, Draft };
struct LiveOptions {
    int action=31;
    bool mailbox=false;
    int status=0;
    bool fail=false, exhausted=false, empty=false, player=false, batch=false, retained=false;
    bool tied=false, dialUp=false;
    PlayerRoute route=PlayerRoute::None;
    std::string_view failureStage;
};
void live(const ContentSet &content,const Resources::Reader &reader,const fs::path &home,LiveOptions options={}) {
    fs::create_directories(home);const auto p=profile(content);auto checkpoint=p;checkpoint.stage=OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(home);require(profiles.create(checkpoint).succeeded()&&profiles.complete(checkpoint).succeeded(),"Cannot create NPC profile");
    SessionStorage storage(home);auto initial=fixture(content,options.action,options.mailbox,options.status);
    if(options.player) Test::attributeNpcTraceToPlayer(initial);
    if (options.dialUp) {
        Test::addNpcTraceModem(initial);
        auto &mission = initial.npcWorld->people[1].missions.front();
        mission.target = Test::npcTraceModem;
        mission.links.front() = Test::npcTraceModem;
        initial.population->people.front().connection->route.back() = Test::npcTraceModem;
        initial.population->people.front().remoteHost = Test::npcTraceModem;
    }
    if(options.exhausted)initial.companyWorld->computers.back().logs.emplace();
    if(options.empty)initial.npcWorld->people[1].missions.clear();
    std::vector<WorldEvent> savedAttempts;
    if (options.tied) {
        auto &missions = initial.npcWorld->people[1].missions;
        missions.insert(missions.begin(), traceTransferHead(initial));
        for (int i = 0; i < 3; ++i)
            initial.worldSchedule->insertPack(initial.date, Test::basePackEvent("npc-attempt", initial.population->people[1].name));
        std::ranges::copy_if(initial.worldSchedule->events, std::back_inserter(savedAttempts),
            [](const auto &event) { return isNpcAttemptEvent(event); });
    }
    initial.generation=0;storage.save(initial,content);
    auto opening=prepareSession(storage,content,p,{}, {},nullptr,reader);GameSession game;game.publish(opening,content);
    auto &state=*game.state();state.loanInterestNext=state.date+100000;
    // Leave recurring phases present so restore does not have to add them.
    for (auto &event : state.worldSchedule->events)
        if (!isNpcAttemptEvent(event)) event.date = *state.loanInterestNext;
    std::ranges::sort(state.worldSchedule->events, {}, [](const auto &event) {
        return std::pair{event.date, event.sequence};
    });
    std::optional<std::string> password;
    if(options.route!=PlayerRoute::None) {
        password=*state.findComputer(target)->records.first("Name","admin")->field("Password");
        state.rememberCode({target,userIdAccessCode("admin",*password)});
        std::vector<std::string> route{"127.0.0.1",target};
        if(options.route==PlayerRoute::Tracing) route.insert(route.begin()+1,Test::companyPublic);
        if(options.route==PlayerRoute::Draft)state.route=route;
        else {
            auto connection=game.prepareConnection(route,true,content);game.commitConnection(connection);
            if(options.route==PlayerRoute::Tracing) {
                auto login=game.prepareAuthentication("admin",*password);require(bool(login),"Cannot prepare trace login");game.commitAuthentication(*login);
                require(game.security() && game.security()->progress.tracing,"NPC fixture did not start an active trace");
                state.date=game.security()->progress.deadline+1;
            }
        }
    }
    if (!options.tied)
        state.worldSchedule->insertPack(state.date-2, Test::basePackEvent("npc-attempt", state.population->people[1].name));
    if(options.batch) {
        std::erase_if(state.worldSchedule->events,[](const auto &event){return isLoanInterestEvent(event);});
        state.loanInterestNext=state.date-1;state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
        state.worldSchedule->missionDueEnabled=true;
        state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("mission-due-check"));
    }
    state.worldNextUpdate=0;state.validate(content);
    if (options.tied) {
        const auto waiting = game.prepareWorldUpdate();
        const auto &after = waiting.state();
        const auto schedulesAttempt = [](const auto &event) { return isNpcAttemptEvent(event); };
        require(savedAttempts.size() == 3 &&
                    std::ranges::equal(savedAttempts, after.worldSchedule->events | std::views::filter(schedulesAttempt)) &&
                    after.npcWorld->people[1].missions == state.npcWorld->people[1].missions,
                "Restored equal-date attempts reordered or ran at equality");
        ++state.date;
    }
    const auto before=encodeSessionRecord(state,content);
    const auto security=game.security() ? std::optional(game.security()->progress) : std::nullopt;
    if(options.fail) {
        rejects([&]{game.prepareWorldUpdate();}, options.tied ? "caught-legal" : options.failureStage);
        require(encodeSessionRecord(state,content)==before,"Failed NPC world update changed the queue, banks or RNG");
        require((game.security() ? std::optional(game.security()->progress) : std::nullopt)==security,"Failed NPC attempt retired accepted transient security");return;
    }
    auto pending=game.prepareWorldUpdate();const auto expected=pending.state();
    require(expected.npcWorld->people[1].missions.size()==unsigned(options.retained),"Selected NPC head consumption changed");
    if (options.tied) {
        require(std::ranges::none_of(expected.worldSchedule->events, [](const auto &event) {
                    return isNpcAttemptEvent(event);
                }) && expected.findHost(target)->recentHacks.recent == state.findHost(target)->recentHacks.recent + 1 &&
                    expected.randomSeed == state.randomSeed,
                "Tied attempts did not consume both heads and the empty attempt exactly once");
    }
    if (options.dialUp) {
        const auto &logs = expected.findComputer(target)->logs->entries();
        require(logs.front().visible->suspicious == 0 && logs.front().original->suspicious == 0 &&
                    expected.findHost(target)->recentHacks.recent == state.findHost(target)->recentHacks.recent + 1 &&
                    expected.findHost(Test::npcTraceModem)->recentHacks == state.findHost(Test::npcTraceModem)->recentHacks &&
                    expected.population->people.front().connection == state.population->people.front().connection &&
                    expected.worldSchedule->events.size() == state.worldSchedule->events.size() + 1,
                "A modem-linked attempt missed the physical bank or lost the culprit's dial-up route");
    }
    require(encodeSessionRecord(state,content)==before,"NPC preparation published before review");
    auto stale=game.prepareWorldUpdate();state.population->people[0].ratings.credit=11;
    rejects([&]{game.commitSecurity(stale);});state.population->people[0].ratings.credit=10;
    if(options.route!=PlayerRoute::None) {
        require(!pending.caught() && pending.outcome()==SecurityCaughtOutcome::Disconnect && !expected.connected &&
            expected.route==std::vector<std::string>{"127.0.0.1"},"Passive attribution did not request Player teardown");
        require(*expected.findComputer(target)->records.first("Name","admin")->field("Password")!=*password,"Disconnect did not rotate the exposed target account");
        require(pending.lostLogins()==std::vector<std::string>{target},"Disconnect did not retain the exposed-route lost login");
        if(options.action & 4)require(expected.missions.size()==state.missions.size()+1,"Matching Player catch did not assign its fine");
        if(options.route==PlayerRoute::Tracing)require(game.remotePrincipal() && game.security()->progress.cursor==0,"Preparation changed accepted login or cursor");
    }
    game.commitSecurity(pending);
    if(options.route!=PlayerRoute::None)require(!game.security() && !game.remotePrincipal(),"Passive publication retained live security or authentication");
    require(game.state()->sameWorld(expected),"World publication omitted NPC ratings, records, connections, queue or evidence");
    rejects([&]{game.commitSecurity(pending);});
    game.save(storage,content);const auto saved=storage.load(p,content);require(saved&&saved->state.sameWorld(*game.state()),"Saved NPC result changed");
    auto restore=prepareSession(storage,content,p,{}, {},nullptr,reader);game.publish(restore,content);
    require(game.state()->sameWorld(saved->state),"Opening replayed an NPC attempt");
    const auto bytes=encodeSessionRecord(*game.state(),content);std::cout<<ContentDetail::sha256(std::string(bytes.begin(),bytes.end()))<<'\n';
}
}
int main(int argc,char **argv) {
    try {
        if(argc!=5&&argc!=6)return 2;const IcuData data{fs::path(argv[1])};const fs::path base=argv[2],root=argv[3];
        const auto content=ContentSet::load({base},&data);Resources assets;assets.load(root/"dataset",ResourceVariant::MacOS);const auto reader=assets.reader();
        if(argc==6&&std::string_view(argv[5])=="--retained-only") {
            const auto retained=ContentSet::load({base,root/"retained"},&data);
            live(retained,reader,root/argv[4]/"retained-caught",{.action=2,.retained=true});return 0;
        }
        if(argc==6)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        privateChecks(content,reader);
        live(content,reader,root/argv[4]/"person");
        live(content,reader,root/argv[4]/"dial-up",{.action=9,.dialUp=true});
        live(content,reader,root/argv[4]/"mailbox",{.mailbox=true});
        live(content,reader,root/argv[4]/"skipped",{.status=1});
        live(content,reader,root/argv[4]/"exhausted",{.exhausted=true});
        live(content,reader,root/argv[4]/"empty",{.empty=true});
        live(content,reader,root/argv[4]/"player",{.player=true});
        live(content,reader,root/argv[4]/"batch",{.batch=true});
        live(content,reader,root/argv[4]/"tied",{.action=0,.tied=true});
        live(content,reader,root/argv[4]/"player-connected",{.action=9,.player=true,.route=PlayerRoute::Connected});
        live(content,reader,root/argv[4]/"player-tracing",{.action=9,.player=true,.route=PlayerRoute::Tracing});
        live(content,reader,root/argv[4]/"player-draft",{.action=9,.player=true,.route=PlayerRoute::Draft});
        live(content,reader,root/argv[4]/"player-full",{.player=true,.route=PlayerRoute::Connected});
        const auto forced=ContentSet::load({base,root/"forced"},&data);
        live(forced,reader,root/argv[4]/"forced",{.action=0,.player=true,.route=PlayerRoute::Connected});
        const auto suppressed=ContentSet::load({base,root/"suppressed"},&data);
        live(suppressed,reader,root/argv[4]/"suppressed");
        const auto player=ContentSet::load({base,root/"player"},&data);
        live(player,reader,root/argv[4]/"attributed-player");
        const auto retained=ContentSet::load({base,root/"retained"},&data);
        live(retained,reader,root/argv[4]/"retained-caught",{.action=2,.retained=true});
        const auto rejected=ContentSet::load({base,root/"rejected"},&data);
        staggered(content,rejected,reader,root/argv[4]/"staggered");
        if(argc==5) {
            const auto traceOnly = ContentSet::load({base, root / "trace-only"}, &data);
            const auto before = fixture(content);
            const auto &investigator = before.population->people[1].name;
            const auto skipped = prepare(suppressed, before, investigator, source(reader));
            const auto trace = prepare(traceOnly, before, investigator, source(reader));
            require(trace.observation.outcome == NpcAttemptOutcome::Skipped && !trace.observation.caught &&
                        trace.observation.consumed && trace.observation.culprit >= 0 && trace.state.sameWorld(skipped.state),
                    "Replacing the consequence flow did not retain attribution without caught effects");

            const auto partial = ContentSet::load({base, root / "partial-caught"}, &data);
            live(partial, reader, root / "partial-caught-run",
                 {.action=9,.fail=true,.player=true,.route=PlayerRoute::Tracing,.failureStage="trace-consequences"});
            const auto early = ContentSet::load({base, root / "early-legal"}, &data);
            rejects([&] { prepare(early, before, investigator, source(reader)); }, "trace-consequences");
            replayNamedHandlers(data, content, base, reader, root, root/argv[4]/"staggered");
            auto model=ContentSet::load({base,root/"late"},&data);
            live(model,reader,root/"late-run",{.fail=true});
            live(model,reader,root/"late-tied",{.fail=true,.tied=true});
            live(model,reader,root/"late-connected",{.action=9,.fail=true,.player=true,.route=PlayerRoute::Tracing});
        }
        return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
