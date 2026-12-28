// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "npc_trace_fixture.h"
#include "app/catalog_login_options.h"
#include "app/bank_account.h"
#include "content/sha256.h"
#include "debug/log.h"
#include "game/npc_mission_attempt.h"
#include "game/mission_generation.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <bit>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
constexpr PersonId actor=7,tracer=9;
std::string phase="setup";
void require(bool value,const char *reason) {if(!value)throw std::runtime_error(reason);}
auto record(const SessionState &state,const ContentSet &content) {state.validate(content);return encodeSessionRecord(state,content);}
OnboardingProfile profile(const ContentSet &content) {
    return {{"Agent","npc-transfer-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
}
auto &queue(auto &state,PersonId who=actor) {return *std::ranges::find(state.npcWorld->people,who,&SessionNpcPerson::person);}
void editAccount(SessionState &state,std::int32_t number,auto edit) {
    auto &bank=std::ranges::find(state.financial->banks,Test::companyInternal,&SessionFinancialBank::host)->accounts;
    auto entries=bank.entries();edit(std::get<OwnedFinancialAccount>(std::ranges::find(entries,number,&FinancialAccount::number)->value));
    bank=FinancialBank::restore(std::move(entries),bank.previousNumber());
}
std::size_t extent(const SessionState &state,const FinancialAccountReference &reference) {
    const auto &value=state.findFinancialBank(reference.bank)->find(reference.number)->value;
    if(const auto *owned=std::get_if<OwnedFinancialAccount>(&value))return owned->logs.entries().size();
    if(const auto *player=std::get_if<PlayerFinancialAccount>(&value))return player->logs.entries().size();
    return state.account.logs.entries().size();
}
SessionState model(const ContentSet &content) {
    auto state=createSession(content,profile(content),{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addNpcTraceWorld(state,0);state.news.emplace();
    for(auto &computer:state.companyWorld->computers)computer.logs.emplace();
    for(auto &host:state.hosts)host.targetable=false;
    auto origin=*state.findComputer(Test::companyPublic);origin.address="npc-origin";origin.name="NPC origin";origin.logs.emplace();
    state.companyWorld->computers.push_back(origin);auto home=*state.findHost(Test::companyPublic);home.address=origin.address;state.hosts.push_back(home);
    auto *person=state.findPerson(actor);person->localHost=origin.address;person->remoteHost=origin.address;
    person->connection=SessionActorConnection{0,0,{origin.address}};person->agent=SessionAgentFacts{"TransferAgent"};person->ratings.uplink=9;
    state.findPerson(tracer)->ratings.uplink=16;
    auto relay=*state.findComputer(Test::npcTraceTarget);
    for(unsigned i=0;i<10;++i) {
        auto computer=relay;computer.address="transfer-relay-"+std::to_string(i);computer.name="Transfer relay "+std::to_string(i);computer.logs.emplace();
        state.companyWorld->computers.push_back(computer);auto host=*state.findHost(Test::npcTraceTarget);host.address=computer.address;host.targetable=true;state.hosts.push_back(host);
    }
    std::ranges::find(state.companyWorld->computers,Test::companyInternal,&SessionComputer::address)->security.action=0;
    auto mission=queue(state,tracer).missions.front();queue(state,tracer).missions.clear();mission.type=7;mission.traceHacker.reset();
    mission.target=Test::companyInternal;mission.links={Test::companyInternal};mission.data.clear();mission.displayFile.clear();
    mission.accountChange=AccountChangeObjective{{Test::companyInternal,50},{Test::companyInternal,3},500,INT32_MIN,INT32_MAX};
    queue(state).missions={mission};editAccount(state,50,[](auto &value){value.balance=2000;});editAccount(state,3,[](auto &value){value.balance=100;});
    state.worldSchedule.emplace();state.worldSchedule->missionDueEnabled=false;state.loanInterestNext=state.date+1000000;
    for(const auto kind:{WorldEventKind::MissionGeneration,WorldEventKind::SecurityReset,WorldEventKind::OfferExpiry,
            WorldEventKind::LoanInterest,WorldEventKind::NpcMissionDispatch})state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent(worldEventKindName(kind)));
    state.generation=1;state.validate(content);return state;
}
std::uint32_t admittedSeed(const ContentSet &content,const SessionState &state) {
    for(std::uint32_t seed=1;seed<100;++seed) {
        auto probe=state;probe.randomSeed=seed;
        const auto connection=prepareNpcConnection(content,probe,actor,Test::companyInternal);
        const auto draw = SessionRandom(connection.state.randomSeed).draw(0, 0x7fffffff);
        if ((std::int64_t(draw) * 100 >> 31) < 30) return seed;
    }
    throw std::runtime_error("Cannot select a native admission vector");
}
struct Fixture {
    const ContentSet &content;fs::path home;GameSession game;
    std::shared_ptr<std::atomic_bool> cancellation=std::make_shared<std::atomic_bool>(false);
    Fixture(const ContentSet &selected,const Resources::Reader &reader,fs::path path,SessionState state)
        :content(selected),home(std::move(path)) {
        fs::create_directories(home);auto p=state.profile;p.stage=OnboardingProfile::Stage::GatewaySelected;OnboardingProfiles profiles(home);
        require(profiles.create(p).succeeded()&&profiles.complete(p).succeeded(),"Cannot create NPC transfer profile");
        state.generation=0;SessionStorage storage(home);storage.save(state,content);p.stage=OnboardingProfile::Stage::GatewayConnected;
        auto opening=prepareSession(storage,content,p,{},cancellation,nullptr,reader);game.publish(opening,content);game.state()->bootComplete=true;
    }
};
void due(GameSession &game,PersonId who=actor) {
    auto &state=*game.state();state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("npc-attempt", state.findPerson(who)->name));state.worldNextUpdate=0;
}
struct Options {bool refused=false,self=false,player=false,retained=false,skip=false,forced=false,noConsequence=false;};
void live(const ContentSet &content,const Resources::Reader &reader,const fs::path &home,Options options={}) {
    auto initial=model(content);auto &objective=*queue(initial).missions.front().accountChange;
    if(options.refused||options.forced)editAccount(initial,50,[](auto &value){value.balance=10;});
    if(options.self)objective.destination=objective.source;
    if(options.player)objective.destination={initial.account.bank,std::int32_t(initial.account.number)};
    initial.randomSeed=admittedSeed(content,initial);
    Fixture f(content,reader,home,std::move(initial));auto &state=*f.game.state();due(f.game);
    const auto request=*queue(state).missions.front().accountChange;const auto before=record(state,content);
    const auto *host=state.findHost(request.source.bank);const auto *person=state.findPerson(actor);const auto *bank=state.findComputer(request.source.bank);
    const auto source=*state.financialAccount(request.source),destination=*state.financialAccount(request.destination);
    const auto sourceExtent=extent(state,request.source),destinationExtent=extent(state,request.destination);
    auto prepared=f.game.prepareWorldUpdate();const auto expected=prepared.state();
    require(record(state,content)==before,"NPC transfer published during preparation");
    require(expected.missions==state.missions&&expected.mail==state.mail&&expected.findPerson(actor)->ratings==person->ratings,
        "NPC transfer used Player claim rewards or awarded actor ratings");
    require(queue(expected).missions.size()==unsigned(options.retained),"NPC transfer ignored selected head consumption");
    const bool transferred=!options.refused&&!options.skip;
    const auto wrap=[](std::uint32_t value){return std::bit_cast<std::int32_t>(value);};
    const auto expectedSource=transferred&&!options.self?wrap(std::uint32_t(source.balance)-std::uint32_t(request.amount)):source.balance;
    const auto expectedDestination=transferred&&!options.self?wrap(std::uint32_t(destination.balance)+std::uint32_t(request.amount)):destination.balance;
    require(expected.financialAccount(request.source)->balance==expectedSource&&expected.financialAccount(request.destination)->balance==expectedDestination,
        "NPC settlement ignored current balances, repeated policy or paid a reward");
    require(extent(expected,request.source)==sourceExtent+(transferred?(options.self?2:1):0)&&
        extent(expected,request.destination)==destinationExtent+(transferred?(options.self?2:1):0),"NPC transfer lost or invented paired account evidence");
    require(expected.missionBoard->offers.size()==state.missionBoard->offers.size()+unsigned(!options.noConsequence),
        "NPC consequence was skipped or forced after a selected refusal");
    if(!options.noConsequence) {
        const auto &investigation=expected.missionBoard->offers.front().mission;
        require(investigation.type==6&&investigation.traceHacker==person->name&&investigation.traceReceiver==destination.owner&&
            investigation.target==request.source.bank&&investigation.codes.size()==1&&!investigation.npcPriority,"Money investigation lost captured NPC/receiver/source grant");
    }
    require(expected.findPerson(actor)->connection==SessionActorConnection{0,0,{person->localHost}}&&expected.findPerson(actor)->remoteHost==person->localHost,
        "NPC bank attempt omitted disconnect/reset");
    require(std::ranges::none_of(expected.worldSchedule->events, isBankRobberyEvent),"NPC settlement admitted Player robbery");
    auto stale=f.game.prepareWorldUpdate();++state.creditRating;bool rejected=false;try{f.game.commitSecurity(stale);}catch(...){rejected=true;}--state.creditRating;
    require(rejected,"Stale NPC transfer was accepted");f.game.commitSecurity(prepared);require(state.sameWorld(expected),"NPC transfer publication omitted staged effects");
    require(state.findHost(request.source.bank)==host&&state.findPerson(actor)==person&&state.findComputer(request.source.bank)==bank,"NPC transfer moved borrowed owners");
    f.game.save(SessionStorage(home),content);const auto bytes=record(state,content);std::cout<<ContentDetail::sha256(std::string(bytes.begin(),bytes.end()))<<'\n';
}
enum class GeneratedOfferOrder { UptakeOnly, ExpiryFirst, UptakeFirst };

void settleGeneratedOffer(const ContentSet &content, const Resources::Reader &reader, const fs::path &home,
                          SessionState offered, GeneratedOfferOrder order) {
    phase = "generated transfer uptake";
    constexpr auto expiry = WorldEventKind::OfferExpiry;
    constexpr auto uptake = WorldEventKind::NpcMissionDispatch;
    constexpr auto attempt = WorldEventKind::NpcMissionAttempt;
    constexpr auto day = 86400;
    const auto offer = offered.missionBoard->offers.front();
    const auto request = *offer.mission.accountChange;
    const bool tied = order != GeneratedOfferOrder::UptakeOnly;
    const auto dueDate = offer.date + (tied ? 31 : 7) * day;
    std::vector<SessionMissionOffer> survivors;
    if (tied) {
        phase = order == GeneratedOfferOrder::ExpiryFirst ? "generated transfer expiry-first" :
                                                           "generated transfer uptake-first";
        auto control = offer;
        control.mission.id = static_cast<std::uint32_t>(offered.missionBoard->nextMissionId++);
        control.minimumRating = 99;
        // Expiry skips the first board entry. Keep it beyond the investigator's rank as a control.
        offered.missionBoard->offers.insert(offered.missionBoard->offers.begin(), control);
        survivors.push_back(std::move(control));
    }
    Fixture fixture(content, reader, home, std::move(offered));
    auto &game = fixture.game;
    auto &schedule = *game.state()->worldSchedule;
    std::erase_if(schedule.events, [tied](const auto &event) {
        return Test::matchesScheduledEvent(uptake)(event) || (tied && Test::matchesScheduledEvent(expiry)(event));
    });
    const auto deferred = dueDate + 1000000;
    for (auto &event : schedule.events) event.date = deferred;
    std::ranges::sort(schedule.events, {}, &WorldEvent::sequence);
    if (!tied) schedule.insertPack(dueDate - 1, Test::basePackEvent(worldEventKindName(uptake)));
    if (order == GeneratedOfferOrder::ExpiryFirst) schedule.insertPack(dueDate, Test::basePackEvent(worldEventKindName(expiry)));
    schedule.insertPack(dueDate, Test::basePackEvent(worldEventKindName(uptake)));
    if (order == GeneratedOfferOrder::UptakeFirst) schedule.insertPack(dueDate, Test::basePackEvent(worldEventKindName(expiry)));
    game.state()->loanInterestNext = deferred;
    auto expected = schedule;
    const SessionStorage storage(home);
    const auto reopen = [&] {
        auto &live = *game.state();
        game.save(storage, content);
        auto opening = prepareSession(storage, content, live.profile, {}, {}, nullptr, reader);
        require(opening.state()->sameWorld(live) && opening.state()->generation == live.generation,
                "Generated transfer checkpoint changed on reopen");
        game.publish(opening, content);
    };
    const auto sweep = [&](std::uint32_t date) {
        auto &live = *game.state();
        live.date = date;
        live.worldNextUpdate = date - 1;
        const auto before = live;
        auto update = game.prepareWorldUpdate();
        require(live.sameWorld(before), "Generated transfer world update published during preparation");
        game.commitSecurity(update);
    };

    reopen();
    const auto beforeUptake = *game.state();
    sweep(dueDate);
    require(game.state()->missionBoard->offers == beforeUptake.missionBoard->offers && queue(*game.state()).missions.empty(),
            "The generated offer left its board at the exact deadline");
    if (tied)
        require(game.state()->worldSchedule == expected && game.state()->randomSeed == beforeUptake.randomSeed,
                "Tied expiry or dispatch ran at equality");
    else
        require(game.state()->randomSeed != beforeUptake.randomSeed,
                "The seven-day dispatch did not inspect the generated offer");

    sweep(dueDate + 1);
    const auto &assigned = *game.state();
    require(assigned.missionBoard->offers == survivors &&
                assigned.missionBoard->nextMissionId == beforeUptake.missionBoard->nextMissionId &&
                assigned.financial == beforeUptake.financial && assigned.account == beforeUptake.account,
            "Expiry or dispatch lost the cursor or changed accounts before settlement");
    const auto event = std::ranges::find_if(assigned.worldSchedule->events, isNpcAttemptEvent);
    if (order == GeneratedOfferOrder::ExpiryFirst) {
        require(queue(assigned).missions.empty() && event == assigned.worldSchedule->events.end(),
                "Expiry-first sent the retired offer to an NPC");
        (void)expected.detachDue(dueDate + 1);
        expected.insertPack(dueDate + 7 * day, Test::basePackEvent(worldEventKindName(expiry)));
        expected.insertPack(dueDate + 28800, Test::basePackEvent(worldEventKindName(uptake)));
        require(assigned.worldSchedule == expected, "Expiry-first lost a recurring successor");
        reopen();
        sweep(dueDate + 7201);
        const auto &after = *game.state();
        require(after.financial == beforeUptake.financial && after.account == beforeUptake.account &&
                    after.missionBoard->offers == survivors && queue(after).missions.empty() && after.worldSchedule == expected,
                "The expired generated offer returned or changed accounts after reopening");
        reopen();
        return;
    }
    require(queue(assigned).missions == std::vector{offer.mission} &&
                event != assigned.worldSchedule->events.end() && npcAttemptInvestigator(*event) == assigned.findPerson(actor)->name,
            "Generated transfer lost its identity, objective or named attempt");
    const auto attemptDate = event->date;
    if (tied) {
        require(attemptDate == dueDate + 3600 || attemptDate == dueDate + 7200,
                "Uptake-first scheduled the attempt at the wrong deadline");
        (void)expected.detachDue(dueDate + 1);
        expected.insertPack(attemptDate, Test::basePackEvent(worldEventKindName(attempt), std::string(npcAttemptInvestigator(*event))));
        expected.insertPack(dueDate + 28800, Test::basePackEvent(worldEventKindName(uptake)));
        expected.insertPack(dueDate + 7 * day, Test::basePackEvent(worldEventKindName(expiry)));
        require(assigned.worldSchedule == expected, "Uptake-first lost its attempt or successor order");
    }

    phase = "generated transfer settlement";
    reopen();
    sweep(attemptDate);
    require(queue(*game.state()).missions == std::vector{offer.mission} &&
                game.state()->financial == beforeUptake.financial,
            "Transfer ran at the exact attempt deadline");
    const auto before = *game.state();
    const auto source = before.financialAccount(request.source)->balance;
    const auto destination = before.financialAccount(request.destination)->balance;
    sweep(attemptDate + 1);
    const auto &after = *game.state();
    require(after.financialAccount(request.source)->balance == source - request.amount &&
                after.financialAccount(request.destination)->balance == destination + request.amount &&
                extent(after, request.source) == extent(before, request.source) + 1 &&
                extent(after, request.destination) == extent(before, request.destination) + 1 &&
                queue(after).missions.empty() && after.account == before.account && after.missions == before.missions,
            "Generated transfer lost its settlement, receipts or mission removal");
    reopen();
}

void generatedUptake(const ContentSet &content, const Resources::Reader &reader, const fs::path &home) {
    phase = "generated transfer uptake";
    auto initial = model(content);
    for (auto &owner : initial.npcWorld->people) {
        owner.missions.clear();
        owner.status = 0;
    }
    for (auto &person : initial.population->people)
        person.targetable = person.id == actor;
    initial.findPerson(actor)->ratings.uplink = 30;
    initial.missionBoard->offers.clear();
    auto &bankHost = *std::ranges::find(initial.hosts, Test::companyInternal, &SessionHost::address);
    bankHost.targetable = true;
    for (const auto number : {50, 3, 6})
        editAccount(initial, number, [](auto &value) { value.balance = 20000; });
    initial.uplinkRating = 10;
    initial.randomSeed = 20;

    auto offered = MissionGeneration(content).generate(initial);
    require(offered.missionBoard->offers.size() == 1, "Generation did not produce one account-change offer");
    const auto offer = offered.missionBoard->offers.front();
    require(offer.mission.id == initial.missionBoard->nextMissionId && offer.mission.type == 7 &&
                offer.mission.accountChange.has_value() && !offer.mission.npcPriority,
            "Generated offer lost its account-change objective, identity or ordinary priority");
    const auto request = *offer.mission.accountChange;
    require(request.source != request.destination && request.amount > 0,
            "The settlement fixture needs distinct NPC accounts and a positive amount");

    settleGeneratedOffer(content, reader, home, offered, GeneratedOfferOrder::UptakeOnly);
    settleGeneratedOffer(content, reader, home / "expiry-first", offered, GeneratedOfferOrder::ExpiryFirst);
    settleGeneratedOffer(content, reader, home / "uptake-first", std::move(offered), GeneratedOfferOrder::UptakeFirst);
}

enum class InvestigationEvidence { SuspiciousConnection, OrdinaryConnection, ReceiptsOnly };

void chain(const ContentSet &content, const Resources::Reader &reader, const fs::path &home, InvestigationEvidence evidence) {
    const bool suspicious = evidence != InvestigationEvidence::OrdinaryConnection;
    auto initial = model(content);
    auto bank = std::ranges::find(initial.companyWorld->computers, Test::companyInternal, &SessionComputer::address);
    bank->security.action = static_cast<int>(suspicious);
    initial.randomSeed = admittedSeed(content, initial);
    Fixture f(content, reader, home, std::move(initial));
    auto &state = *f.game.state();
    const auto source = queue(state).missions.front().accountChange->source;
    const auto originalExtent = extent(state, source);
    due(f.game);
    auto transfer = f.game.prepareWorldUpdate();
    f.game.commitSecurity(transfer);
    require(extent(state, source) == originalExtent + 1, "Bank-target investigation fixture lost the outgoing receipt");
    const auto mission = state.missionBoard->offers.front().mission;
    state.missionBoard->offers.erase(state.missionBoard->offers.begin());
    queue(state, tracer).missions.push_back(mission);
    const auto &logs = state.findComputer(mission.target)->logs->entries();
    const auto connection = std::ranges::find_if(logs, [&](const AccessLogPair &entry) {
        return entry.visible && entry.visible->type == 2 && entry.visible->owner == mission.traceHacker;
    });
    require(connection != logs.end() && connection->original &&
                connection->visible->suspicious == static_cast<int>(suspicious) &&
                connection->original->suspicious == static_cast<int>(suspicious),
            "Bank connection did not mark evidence according to its trace action");
    if (evidence == InvestigationEvidence::ReceiptsOnly) {
        auto target = std::ranges::find(state.companyWorld->computers, mission.target, &SessionComputer::address);
        target->logs.emplace();
    }

    due(f.game, tracer);
    SessionStorage storage(home);
    f.game.save(storage, content);
    auto reopened = prepareSession(storage, content, state.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(state), "Bank trace evidence or pending investigation changed on reopen");
    f.game.publish(reopened, content);

    const auto &saved = *f.game.state();
    const auto before = record(saved, content);
    const auto recent = saved.findHost(mission.target)->recentHacks.recent;
    const auto expectedBreaches = static_cast<int>(evidence == InvestigationEvidence::SuspiciousConnection);
    auto traced = f.game.prepareWorldUpdate();
    require(queue(traced.state(), tracer).missions.empty() && traced.state().financial == saved.financial &&
                traced.state().findHost(mission.target)->recentHacks.recent == recent + expectedBreaches &&
                record(saved, content) == before,
            "Bank-target investigation did not respect trace evidence");
    f.game.commitSecurity(traced);
    require(queue(*f.game.state(), tracer).missions.empty(), "Bank trace retained its consumed head");
}
void failures(const IcuData &icu,const fs::path &base,const fs::path &root,const Resources::Reader &reader) {
    for(const auto name:{"attempt-late","transfer-late","consequence-late","unsupported","order","double","module"}) {
        phase=name;const auto content=ContentSet::load({base,root/name},&icu);auto state=model(content);state.randomSeed=admittedSeed(content,state);
        Fixture f(content,reader,root/(std::string(name)+"-failed"),std::move(state));due(f.game);const auto before=record(*f.game.state(),content);bool failed=false;
        try{(void)f.game.prepareWorldUpdate();}catch(const std::exception &error) {
            const std::string text=error.what();require(text.find("npc-transfer-private-marker")==text.npos,"Private transfer failure escaped");
            const auto target=std::string_view(name)=="transfer-late"||std::string_view(name)=="unsupported"||std::string_view(name)=="order"?bankTransferTarget:
                std::string_view(name)=="consequence-late"?missionGenerationTarget:npcMissionAttemptTarget;
            require(text.find(content.behavior(target).provider)!=text.npos,"NPC transfer lost its failing child provider");failed=true;
        }
        require(failed&&record(*f.game.state(),content)==before,"Failed NPC transfer published money, logs, connection, offer, RNG or head removal");
    }
    const auto content=ContentSet::load({base},&icu);
    for(const auto name:{"source","capacity","cancel"}) {
        phase=name;auto state=model(content);state.randomSeed=admittedSeed(content,state);
        if(std::string_view(name)=="source")queue(state).missions.front().accountChange->source.number=-123456;
        if(std::string_view(name)=="capacity")editAccount(state,3,[&](auto &value) {
            while(value.logs.entries().size()<AccessLogBank::maxSlots)value.logs.append({state.date,"LOCAL","unrelated",1,0,{}});
        });
        Fixture f(content,reader,root/(std::string(name)+"-failed"),std::move(state));due(f.game);const auto before=record(*f.game.state(),content);bool failed=false;
        try {auto prepared=f.game.prepareWorldUpdate();if(std::string_view(name)=="cancel")f.cancellation->store(true);f.game.commitSecurity(prepared);}
        catch(...){failed=true;}
        require(failed&&record(*f.game.state(),content)==before,"Unavailable/cancelled NPC transfer published a partial transaction");
    }
}
void showBalance(SDL_Renderer &renderer,const IcuData &icu,const fs::path &root,const fs::path &font,GameSession &game,const ContentSet &content) {
    Resources resources;resources.load(root/"ui",ResourceVariant::MacOS);
    const std::vector<std::vector<std::uint8_t>> fallback{Detail::readFile(font,16*1024*1024)};LoginAssets assets(resources,fallback);
    auto connected=game.prepareConnection({"127.0.0.1",Test::companyInternal},true,content);game.commitConnection(connected);
    auto login=game.prepareAuthentication("50","private-bank-password-50");require(bool(login),"Cannot authenticate saved transfer source");game.commitAuthentication(*login);
    ButtonManager buttons;MessageBox messages(icu,buttons,assets.fonts,content.catalogs(),"en",1024,768);
    ViewSource source(icu, content, {assets.fonts, assets.theme}, resources, "en");
    auto page = prepareBankOverview(renderer, source, buttons, messages, game, 1000, FinancialAccountReference{Test::companyInternal, 50});
    page->advance(9000);require(!page->takeError(9000),"Saved NPC balance page failed");
    const auto expected=content.catalogs().format("en","hacker-elite:desktop.bank.account.balance",
        {{"balance",std::int64_t(game.state()->financialAccount({Test::companyInternal,50})->balance)}}).message.text;
    const auto balance=buttons.get("accountscreen_balance");require(balance&&balance->caption==expected,"Existing account page omitted the NPC settlement balance");
    require(SDL_SetRenderDrawColor(&renderer,255,255,255,255)&&SDL_RenderClear(&renderer),"Cannot clear transfer page");
    page->draw();require(SDL_RenderPresent(&renderer),"Cannot render transfer balance");
}
void recurring(const IcuData &icu,const fs::path &base,const fs::path &root,const fs::path &font,const Resources::Reader &reader,bool restart) {
    require(SDL_Init(SDL_INIT_VIDEO),"Cannot initialize transfer UI");struct Quit{~Quit(){SDL_Quit();}}quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("NPC transfer",1024,768,SDL_WINDOW_HIDDEN),SDL_DestroyWindow);
    require(bool(window),"Cannot create transfer UI window");std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);require(bool(renderer),"Cannot create transfer renderer");
    for(const auto name:{"default","refused"}) {
        phase=std::string(name)+(restart?"-restart":"-recurring");const auto content=std::string_view(name)=="default"?ContentSet::load({base},&icu):ContentSet::load({base,root/name},&icu);
        const auto step=[&](GameSession &game,const fs::path &home) {
            auto &state=*game.state();auto event=std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::NpcMissionDispatch));
            require(event!=state.worldSchedule->events.end(),"NPC uptake deadline missing");state.date=event->date+3;state.worldNextUpdate=0;
            auto uptake=game.prepareWorldUpdate();game.commitSecurity(uptake);event=std::ranges::find_if(state.worldSchedule->events, isNpcAttemptEvent);
            require(event!=state.worldSchedule->events.end(),"NPC uptake omitted bank attempt");state.date=event->date+3;state.worldNextUpdate=0;
            auto attempt=game.prepareWorldUpdate();game.commitSecurity(attempt);game.save(SessionStorage(home),content);
        };
        const auto expected=root/(std::string(name)+"-continuous.bin");
        if(!restart)for(const auto mode:{"continuous","restarted"}) {
            auto state=model(content);auto mission=queue(state).missions.front();queue(state).missions.clear();
            for(auto &person:state.population->people)person.targetable=person.id==actor;
            state.missionBoard->offers.clear();for(unsigned i=0;i<3;++i) {mission.id=state.missionBoard->nextMissionId++;mission.npcPriority=true;state.missionBoard->offers.push_back({mission,state.date,mission.details,0,-1});}
            std::erase_if(state.worldSchedule->events,[](const auto &event){return isStatelessPackEvent(event, "hacker-elite", "npc-dispatch");});state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("npc-dispatch"));
            Fixture f(content,reader,root/(std::string(name)+"-"+mode),std::move(state));step(f.game,f.home);
            if(std::string_view(mode)=="continuous") {
                step(f.game,f.home);step(f.game,f.home);const auto bytes=record(*f.game.state(),content);std::ofstream out(expected,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
                require(f.game.state()->financialAccount({Test::companyInternal,50})->balance==(std::string_view(name)=="default"?500:2000),"Recurring NPC transfer ignored selected settlement");
                showBalance(*renderer,icu,root,font,f.game,content);
            }
        }else {
            const auto home=root/(std::string(name)+"-restarted");OnboardingProfile p;require(OnboardingProfiles(home).load("Agent",p).succeeded(),"Saved recurring transfer profile missing");
            auto opening=prepareSession(SessionStorage(home),content,p,{}, {},nullptr,reader);GameSession game;game.publish(opening,content);step(game,home);step(game,home);
            require(record(*game.state(),content)==Detail::readFile(expected,16*1024*1024),"Restart changed NPC transfer balances, receipts, offers, RNG or schedule");
            showBalance(*renderer,icu,root,font,game,content);
        }
    }
}
}
int main(int argc,char **argv) {
    try {
        if(argc!=6&&argc!=7)return 2;const IcuData icu{fs::path(argv[1])};const fs::path base=argv[2],root=argv[3],font=argv[5];const std::string mode=argv[4];
        Resources resources;resources.load(root/"dataset",ResourceVariant::MacOS);const auto reader=resources.reader();
        if(mode=="generated-uptake") { generatedUptake(ContentSet::load({base}, &icu), reader, root/mode); return 0; }
        if(mode=="recurring"||mode=="restart") {recurring(icu,base,root,font,reader,mode=="restart");return 0;}
        if(mode=="inspect") {
            const auto content=ContentSet::load({base,root/"attempt-late"},&icu);
            std::vector<fs::path> homes;
            for(const auto run:{"on","off"})for(const auto name:{"transferred","refused","self","player","retained","skip","forced","conditional"})homes.push_back(root/run/name);
            for(const auto name:{"default-continuous","default-restarted","refused-continuous","refused-restarted"})homes.push_back(root/name);
            for(const auto &home:homes) {
                OnboardingProfile p;require(OnboardingProfiles(home).load("Agent",p).succeeded(),"Saved inspection profile missing");
                SessionStorage storage(home);const auto saved=storage.load(p,content);auto opening=prepareSession(storage,content,p,{}, {},nullptr,reader);GameSession game;game.publish(opening,content);
                require(saved&&game.state()->sameWorld(saved->state),"Changed attempt provider replayed saved transfers");
            }return 0;
        }
        if(argc==7)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        const auto content=ContentSet::load({base},&icu);const auto selected=[&](const char *name){return ContentSet::load({base,root/name},&icu);};
        phase="transferred";live(content,reader,root/mode/phase);phase="refused";live(content,reader,root/mode/phase,{.refused=true});
        phase="self";live(content,reader,root/mode/phase,{.self=true});phase="player";live(content,reader,root/mode/phase,{.player=true});
        phase="retained";live(selected("retained"),reader,root/mode/phase,{.retained=true});phase="skip";live(selected("skip"),reader,root/mode/phase,{.skip=true});
        phase="forced";live(selected("forced"),reader,root/mode/phase,{.forced=true});
        phase="conditional";live(selected("conditional"),reader,root/mode/phase,{.refused=true,.noConsequence=true});
        if (argc == 6) {
            phase = "chain-traced";
            chain(content, reader, root / phase, InvestigationEvidence::SuspiciousConnection);
            phase = "chain-untraced";
            chain(content, reader, root / phase, InvestigationEvidence::OrdinaryConnection);
            phase = "chain-receipts-only";
            chain(content, reader, root / phase, InvestigationEvidence::ReceiptsOnly);
            failures(icu, base, root, reader);
        }
        return 0;
    }catch(const std::exception &error){std::cerr<<phase<<": "<<error.what()<<'\n';return 1;}
}
