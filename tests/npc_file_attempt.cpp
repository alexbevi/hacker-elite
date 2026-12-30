// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "npc_trace_fixture.h"
#include "app/remote_view.h"
#include "content/sha256.h"
#include "debug/log.h"
#include "game/game_date.h"
#include "game/npc_mission_attempt.h"
#include "game/mission_generation.h"
#include "game/world_limits.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
using Json=nlohmann::json;
constexpr PersonId investigator=9;
std::string phase="setup";
void require(bool value,const char *reason) {if(!value)throw std::runtime_error(reason);}
OnboardingProfile profile(const ContentSet &content) {
    return {{"Agent","npc-files-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
}
std::string hash(const SessionState &state,const ContentSet &content) {
    const auto bytes=encodeSessionRecord(state,content);return ContentDetail::sha256(std::string(bytes.begin(),bytes.end()));
}
SessionNpcPerson &queue(SessionState &state) {return *std::ranges::find(state.npcWorld->people,investigator,&SessionNpcPerson::person);}
void quiet(SessionState &state) {
    state.worldSchedule.emplace();state.worldSchedule->missionDueEnabled=false;state.loanInterestNext=state.date+1000000;
    for(const auto kind:{WorldEventKind::MissionGeneration,WorldEventKind::SecurityReset,WorldEventKind::OfferExpiry,
            WorldEventKind::LoanInterest,WorldEventKind::NpcMissionDispatch,WorldEventKind::RecentHackCheck})
        state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent(worldEventKindName(kind)));
}
SessionState fixture(const ContentSet &content,int kind=2,bool background=false,unsigned relays=10) {
    auto state=createSession(content,profile(content),{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addNpcTraceWorld(state,0);state.news.emplace();
    for(auto &host:state.hosts)host.targetable=false;
    auto model=*state.findComputer(Test::npcTraceTarget);model.security={2,10,0,{}};model.logs.emplace();
    for(auto &computer:state.companyWorld->computers)computer.logs.emplace();
    *std::ranges::find(state.companyWorld->computers,Test::npcTraceTarget,&SessionComputer::address)=model;
    std::ranges::find(state.hosts,Test::npcTraceTarget,&SessionHost::address)->targetable=true;
    for(unsigned i=0;i<relays;++i) {
        auto computer=model;computer.address="relay-"+std::to_string(i);computer.name="Relay "+std::to_string(i);
        state.companyWorld->computers.push_back(std::move(computer));
        auto host=*state.findHost(Test::npcTraceTarget);host.address="relay-"+std::to_string(i);state.hosts.push_back(std::move(host));
    }
    for(auto &computer:state.companyWorld->computers) {
        if(background) {
            computer.logs->append({state.date-80,"background","unrelated owner",1,3,{"private data",std::string{},"third field"}});
            auto entries=computer.logs->entries();entries.push_back({{},AccessLog{state.date-90,"hidden","original owner",4,0,{}}});
            computer.logs=AccessLogBank::restore(std::move(entries));
            for(const auto &host:state.hosts)
                computer.logs->append({state.date-60,host.address,state.findPerson(investigator)->name,5,0,{"old private evidence",{},{}}});
        }
    }
    auto &mission=queue(state).missions.front();mission.type=kind;mission.data="ALL";mission.displayFile="ALL";
    mission.details.arguments["target_file"]=std::string("ALL");
    mission.traceHacker.reset();mission.target=Test::npcTraceTarget;mission.links={Test::npcTraceTarget};
    if(kind==1)mission.allFileTheft=AllFileTheftObjective{Test::companyPublic,2,17,"CORPORATE"};
    if(kind==2)mission.allDeletionCategory="CORPORATE";
    auto &files=std::ranges::find(state.hosts,Test::npcTraceTarget,&SessionHost::address)->files;files.emplace(20);
    require(files->insert({"NPC data",1,4,2}).has_value()&&files->insert({"NPC notes",1,3}).has_value(),"Cannot prepare NPC files");
    quiet(state);state.generation=1;state.randomSeed=12345;state.validate(content);return state;
}
CompanyWorldSource worldSource(const ContentSet &content, const Resources::Reader &reader) {
    return {[reader, &content]{return loadSessionMask(content, reader, true);},[reader](std::string_view key){return reader.read(key);}};
}
Json log(const std::optional<AccessLog> &value) {
    if(!value)return nullptr;Json fields=Json::array();for(const auto &field:value->data)fields.push_back(field?Json(*field):Json(nullptr));
    return Json{{"date",value->date},{"source",value->source},{"owner",value->owner},{"type",value->type},{"suspicious",value->suspicious},{"data",fields}};
}
Json banks(const SessionState &state) {
    Json result=Json::object();for(const auto &computer:state.companyWorld->computers) {
        Json entries=Json::array();if(computer.logs)for(const auto &entry:computer.logs->entries())entries.push_back({log(entry.visible),log(entry.original)});
        result[computer.address]=std::move(entries);
    }return result;
}
void vectors(const ContentSet &content,const Resources::Reader &reader,const fs::path &root) {
    Json output=Json::array();
    const auto record = [&](const SessionState &state, bool background) {
        const auto skill = *state.findPerson(investigator)->ratings.uplink;
        const auto before=hash(state,content);auto result=prepareNpcConnection(content,state,investigator,Test::npcTraceTarget,worldSource(content, reader));
        require(hash(state,content)==before,"Connection preparation changed its source");
        const auto &person=*result.state.findPerson(investigator);
        require(person.remoteHost==person.localHost&&person.connection==SessionActorConnection{0,0,{person.localHost}},"Connection did not disconnect and reset");
        require(result.state.account==state.account&&result.state.route==state.route&&result.state.connected==state.connected,"NPC connection changed Player routing or money");
        Json computers=Json::array(),locations=Json::array();
        for(const auto &computer:state.companyWorld->computers)computers.push_back({{"name",computer.name},{"address",computer.address},
            {"company",computer.company},{"type",computer.security.type},{"speed",computer.security.speed},{"action",computer.security.action},
            {"running",computer.running},{"targetable",*state.findHost(computer.address)->targetable}});
        for(const auto &host:state.hosts)locations.push_back(host.address);
        output.push_back({{"input",{{"skill",skill},{"seed",std::get<std::uint32_t>(state.randomSeed.value())},{"date",state.date},{"owner",person.name},{"local",person.localHost},
            {"target",Test::npcTraceTarget},{"computers",computers},{"locations",locations},{"banks",banks(state)}}},
            {"actual",{{"seed",std::get<std::uint32_t>(result.state.randomSeed.value())},{"route",result.observation.route},{"cleanup",result.observation.cleanupHop},{"banks",banks(result.state)}}}});
        if(!background) {
            const auto &route=result.observation.route;LogTraceRule rule(content);
            const auto traced=rule.trace(*result.state.companyWorld,route[route.size()-2],route.back(),state.date,16);
            require(traced.stop==LogTraceStop::Origin&&traced.endpoint==person.localHost,"Original evidence did not recover the edited NPC bounce chain");
        }
    };
    for(const auto skill:{-4,-3,-2,0,1,2,3,4,5,9,16})for(const auto seed:{1u,12345u,0x923abcu})for(bool background:{false,true})for(const auto speed:{-1,10}) {
        phase="vector-"+std::to_string(skill)+"-"+std::to_string(seed)+(background?"-copy":"-fallback")+"-"+std::to_string(speed);
        auto state=fixture(content,2,background);state.findPerson(investigator)->ratings.uplink=skill;state.randomSeed=seed;
        if (skill < 0) state.findPerson(investigator)->agent.reset();
        auto &security=std::ranges::find(state.companyWorld->computers,Test::npcTraceTarget,&SessionComputer::address)->security;
        security.speed=speed;
        security.action=speed>0?1:0;
        record(state, background);
    }
    for (bool running : {true, false}) for (const auto seed : {1u, 12345u, 0x923abcu}) {
        phase = "same-name-relays";
        auto state = fixture(content);
        state.findPerson(investigator)->ratings.uplink = 9;
        state.randomSeed = seed;
        auto &computers = state.companyWorld->computers;
        std::ranges::find(computers, Test::npcTraceTarget, &SessionComputer::address)->security.action = 1;
        auto first = std::ranges::find(computers, "relay-0", &SessionComputer::address);
        first->running = running;
        for (const auto address : {"relay-2", "relay-4", "relay-6"}) {
            auto duplicate = std::ranges::find(computers, address, &SessionComputer::address);
            duplicate->name = first->name;
            duplicate->running = !running;
        }
        record(state, false);
    }
    for (const auto speed : {0, 10}) for (const auto action : {0, 1}) {
        phase = "trace-action";
        auto state = fixture(content);
        auto &security = std::ranges::find(state.companyWorld->computers, Test::npcTraceTarget, &SessionComputer::address)->security;
        security.speed = speed;
        security.action = action;
        record(state, false);
    }
    std::ofstream(root/"connection-vectors.json")<<output;
}
struct Fixture {
    const ContentSet &content;fs::path home;Resources::Reader reader;GameSession game;
    std::shared_ptr<std::atomic_bool> cancellation=std::make_shared<std::atomic_bool>(false);
    Fixture(const ContentSet &selected,const Resources::Reader &resources,fs::path directory,SessionState state)
        :content(selected),home(std::move(directory)),reader(resources) {
        fs::create_directories(home);auto p=state.profile;p.stage=OnboardingProfile::Stage::GatewaySelected;OnboardingProfiles profiles(home);
        require(profiles.create(p).succeeded()&&profiles.complete(p).succeeded(),"Cannot create file-attempt profile");p.stage=OnboardingProfile::Stage::GatewayConnected;
        state.generation=0;SessionStorage storage(home);storage.save(state,content);
        auto opening=prepareSession(storage,content,p,{},cancellation,nullptr,reader);game.publish(opening,content);
        game.state()->bootComplete=true;game.state()->speed=1;
    }
};
struct OneOptions {int kind=2;bool skipFormat=false,retain=false,named=false,birth=false,modem=false;int skill=9;};

void generatedFileUptake(const ContentSet &content, const Resources::Reader &reader, const fs::path &home,
                         bool theft) {
    constexpr auto dispatch = WorldEventKind::NpcMissionDispatch;
    constexpr auto attempt = WorldEventKind::NpcMissionAttempt;
    auto initial = fixture(content);
    for (auto &npc : initial.npcWorld->people) {
        npc.status = 0;
        npc.missions.clear();
    }
    for (auto &person : initial.population->people)
        person.targetable = person.id == investigator;
    initial.findPerson(investigator)->ratings.uplink = 9;
    initial.missionBoard->offers.clear();
    initial.companyWorld->companies.resize(1);
    auto owner = initial.companyWorld->companies.front();
    owner.name = "Another Company";
    owner.mailbox.clear();
    owner.publicHost.clear();
    initial.companyWorld->companies.push_back(std::move(owner));
    auto &target = *std::ranges::find(initial.companyWorld->computers, Test::npcTraceTarget, &SessionComputer::address);
    target.company = "Another Company";
    for (auto &host : initial.hosts)
        host.targetable = host.address == Test::npcTraceTarget;
    initial.uplinkRating = 1;
    initial.randomSeed = theft ? 8 : 4;

    const auto source = worldSource(content, reader);
    auto generated = MissionGeneration(content).generate(initial, false, &source);
    require(generated.missionBoard->offers.size() == 1, "Expected one generated ALL-file offer");
    const auto offer = generated.missionBoard->offers.front();
    require(offer.mission.id == initial.missionBoard->nextMissionId && offer.mission.type == (theft ? 1 : 2) &&
                offer.mission.target == Test::npcTraceTarget && offer.mission.data == "ALL" &&
                (theft ? offer.mission.allFileTheft.has_value() : offer.mission.allDeletionCategory.has_value()) && !offer.mission.npcPriority && offer.date == initial.date,
            "Generated ALL-file offer lost its objective, identity or age gate");
    for (auto &host : generated.hosts)
        if (host.address.starts_with("relay-"))
            host.targetable = true;

    const auto cutoff = offer.date + 7 * 86400;
    generated.date = cutoff;
    quiet(generated);
    auto &schedule = *generated.worldSchedule;
    std::erase_if(schedule.events, [](const auto &event) { return Test::matchesScheduledEvent(dispatch)(event); });
    schedule.insertPack(cutoff - 1, Test::basePackEvent(worldEventKindName(dispatch)));
    schedule.insertPack(cutoff, Test::basePackEvent(worldEventKindName(dispatch)));

    Fixture saved(content, reader, home, std::move(generated));
    const SessionStorage storage(home);
    const auto reopen = [&] {
        const auto before = *saved.game.state();
        saved.game.save(storage, content);
        auto opening = prepareSession(storage, content, before.profile, {}, {}, nullptr, reader);
        require(opening.state()->sameWorld(before), "Generated ALL-file state changed on reopen");
        saved.game.publish(opening, content);
    };
    const auto tick = [&](std::uint32_t date) -> SessionState & {
        auto &live = *saved.game.state();
        live.date = date;
        live.worldNextUpdate = date - 1;
        auto update = saved.game.prepareWorldUpdate();
        require(update.dispatchesWorld(), "Generated ALL-file checkpoint did not dispatch");
        saved.game.commitSecurity(update);
        return live;
    };
    auto &waiting = tick(cutoff);
    require(waiting.missionBoard->offers == std::vector{offer} && queue(waiting).missions.empty() &&
                Test::firstScheduledDeadline(*waiting.worldSchedule, dispatch) == cutoff && !Test::firstScheduledDeadline(*waiting.worldSchedule, attempt),
            "NPC took the generated ALL-file offer at exactly seven days");

    const auto before = waiting;
    const std::vector expectedLinks(offer.mission.links.rbegin(), offer.mission.links.rend());
    auto expectedCodes = queue(waiting).codes;
    expectedCodes.insert(expectedCodes.end(), offer.mission.codes.begin(), offer.mission.codes.end());
    auto &assigned = tick(cutoff + 1);
    const auto &events = assigned.worldSchedule->events;
    const auto named = std::ranges::find_if(events, isNpcAttemptEvent);
    require(assigned.missionBoard->offers.empty() && queue(assigned).missions == std::vector{offer.mission} &&
                queue(assigned).links == expectedLinks && queue(assigned).codes == expectedCodes &&
                assigned.missions == before.missions &&
                assigned.financial == before.financial && assigned.account == before.account &&
                named != events.end() && npcAttemptInvestigator(*named) == assigned.findPerson(investigator)->name &&
                named->date > assigned.date && std::ranges::count_if(events, isNpcAttemptEvent) == 1,
            "ALL-file uptake lost the objective, access grant or named attempt, or paid an advance");
    const auto attemptDate = named->date;
    const auto files = *assigned.findHost(offer.mission.target)->files;
    require(!files.entries().empty() && !files.formatted(), "Generated ALL-file source must have files before the attempt");
    reopen();

    auto &atDeadline = tick(attemptDate);
    require(queue(atDeadline).missions == std::vector{offer.mission} &&
                *atDeadline.findHost(offer.mission.target)->files == files &&
                Test::firstScheduledDeadline(*atDeadline.worldSchedule, attempt) == attemptDate,
            "The reopened ALL-file attempt ran at its exact deadline");
    const auto beforeAttempt = atDeadline;
    auto &after = tick(attemptDate + 1);
    require(queue(after).missions.empty() && !Test::firstScheduledDeadline(*after.worldSchedule, attempt) &&
                after.account == beforeAttempt.account && after.financial == beforeAttempt.financial &&
                after.missions == beforeAttempt.missions,
            "Saved ALL-file attempt did not consume its objective or changed player assignments or finances");
    const auto &sourceFiles = *after.findHost(offer.mission.target)->files;
    if (theft) {
        const auto &objective = *offer.mission.allFileTheft;
        require(sourceFiles == files &&
                    after.findHost(objective.delivery)->files == beforeAttempt.findHost(objective.delivery)->files &&
                    after.findComputer(objective.delivery)->records == beforeAttempt.findComputer(objective.delivery)->records,
                "Theft attempt changed the source files, delivery files or delivery accounts");
        require(after.news->size() == beforeAttempt.news->size() + 1,
                "Theft attempt did not publish one news item");
        const auto &news = after.news->front();
        require(news.type == 4 && news.date == attemptDate + 1 && news.data1 == offer.mission.target &&
                    news.data2 == " " && news.details,
                "Theft news lost the source or the processing date");
        const auto &details = std::get<SessionText>(*news.details);
        require(std::get<std::string>(details.arguments.at("category")) == objective.category &&
                    std::get<std::string>(details.arguments.at("company")) == beforeAttempt.findComputer(offer.mission.target)->company &&
                    std::get<std::string>(details.arguments.at("size")) == std::to_string(objective.totalSize / 10 * 10),
                "Theft news lost the saved category, owner or rounded size");
    } else {
        require(sourceFiles.formatted() && sourceFiles.entries().empty() && sourceFiles.memory().size() == files.memory().size(),
                "Deletion attempt did not format the captured source");
    }
    reopen();
}

void reopenPendingDeletion(const ContentSet &content, const Resources::Reader &reader, const fs::path &home) {
    auto initial = fixture(content);
    initial.date = GameDate::fromFields({2010, 3, 25, 5, 27, 25})->seconds();
    const auto due = GameDate::fromFields({2010, 3, 7, 4, 0, 0})->seconds();
    quiet(initial);
    initial.randomSeed = 764;
    initial.findPerson(investigator)->ratings.uplink = 5;
    queue(initial).status = 0;
    queue(initial).missions.front().allDeletionCategory = "SCIENTIFIC";
    const auto name = initial.findPerson(investigator)->name;
    initial.worldSchedule->insertPack(due, Test::basePackEvent("npc-attempt", name));
    initial.worldNextUpdate = 0;

    auto target = std::ranges::find(initial.hosts, Test::npcTraceTarget, &SessionHost::address);
    target->files.emplace(150);
    auto targetComputer = std::ranges::find(initial.companyWorld->computers, Test::npcTraceTarget, &SessionComputer::address);
    targetComputer->security.action = 1;
    for (int i = 0; i < 20; ++i)
        require(target->files->insert({"Evidence " + std::to_string(i), 1, i < 15 ? 7 : 8}).has_value(),
            "Could not populate the saved deletion target");

    Fixture saved(content, reader, home, initial);
    auto &reopened = *saved.game.state();
    require(reopened.worldSchedule == initial.worldSchedule && queue(reopened).missions == queue(initial).missions &&
                reopened.findHost(Test::npcTraceTarget)->files == target->files &&
                reopened.randomSeed == initial.randomSeed,
            "The saved attempt or its inputs changed at reopen");
    ++reopened.date;
    auto update = saved.game.prepareWorldUpdate();
    saved.game.commitSecurity(update);

    require(queue(reopened).missions.empty() && reopened.worldSchedule->events.size() + 1 == initial.worldSchedule->events.size(),
            "The admitted sweep did not consume the saved attempt and its queue head");
    const auto &files = *reopened.findHost(Test::npcTraceTarget)->files;
    require(files.formatted() && files.entries().empty() && files.memory().size() == 150,
            "The resumed deletion did not clear the target and retain its file capacity");
    require(reopened.randomSeed == 362101007 && reopened.missionBoard == initial.missionBoard && reopened.news == initial.news,
            "The resumed deletion consumed unexpected draws or opened an investigation");

    std::array<unsigned, 6> originalRows{};
    unsigned cleanedRelays = 0;
    for (const auto &computer : reopened.companyWorld->computers) {
        for (const auto &entry : computer.logs->entries()) {
            require(entry.visible && entry.original && entry.original->date == reopened.date &&
                        entry.original->owner == name && std::size_t(entry.original->type) < originalRows.size(),
                    "The resumed deletion omitted a log copy or attributed it to a different attempt");
            ++originalRows[entry.original->type];
            if (entry.visible != entry.original) {
                require(entry.original->type == 5 && entry.visible->type == 1 && entry.visible->owner == " ",
                        "The resumed attempt changed evidence outside the cleanup relay");
                ++cleanedRelays;
            }
            if (entry.original->type == 2)
                require(entry.original->suspicious == 1 && entry.visible == entry.original,
                        "The target connection lost its paired suspicion flag");
        }
    }
    require(cleanedRelays == 1 && originalRows == std::array<unsigned, 6>{0, 0, 1, 1, 1, 2},
            "The resumed deletion lost a log pair or cleaned a different number of relays");
}

void one(const ContentSet &content,const Resources::Reader &reader,const fs::path &home,OneOptions options={}) {
    const auto kind=options.kind;const bool custom=options.skipFormat,retained=options.retain,named=options.named;
    auto initial=fixture(content,kind);if(named) {auto &mission=queue(initial).missions.front();mission.allDeletionCategory.reset();mission.data="named file";mission.displayFile="named file";mission.details.arguments["target_file"]=std::string("named file");}
    constexpr auto investigationSite = "investigation-lan";
    constexpr auto investigationModem = "0123-456790";
    if (options.modem) {
        Test::addNpcTraceModem(initial);
        auto computer = *initial.findComputer(Test::npcTraceTarget);
        computer.address = investigationSite;
        computer.name = "Investigation LAN";
        initial.companyWorld->computers.push_back(std::move(computer));
        auto host = *initial.findHost(Test::npcTraceTarget);
        host.address = investigationSite;
        initial.hosts.push_back(std::move(host));
        Test::addNpcTraceModem(initial, investigationSite, investigationModem);
        auto &mission = queue(initial).missions.front();
        mission.target = Test::npcTraceModem;
        mission.links = {investigationModem, Test::npcTraceModem};
    }
    initial.findPerson(investigator)->ratings.uplink=options.skill;
    Fixture f(content,reader,home,std::move(initial));auto &state=*f.game.state();quiet(state);
    state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("npc-attempt", state.findPerson(investigator)->name));state.worldNextUpdate=0;
    if (options.modem) {
        auto probe = state;
        std::uint32_t seed = 1;
        for (; seed < 100; ++seed) {
            probe.randomSeed = seed;
            const auto route = prepareNpcConnection(content, probe, investigator, Test::npcTraceModem);
            const auto draw = SessionRandom(route.state.randomSeed).draw(0, 0x7fffffff);
            if ((std::int64_t(draw) * 100 >> 31) < 30) break;
        }
        require(seed < 100, "No admitted modem investigation vector");
        state.randomSeed = seed;
    }
    const auto before=hash(state,content);const auto oldComputers=state.companyWorld->computers.size();const auto *person=state.findPerson(investigator);const auto *host=state.findHost(Test::npcTraceTarget);
    const auto *computer=state.findComputer(Test::npcTraceTarget);const auto *npc=&queue(state);
    auto prepared=f.game.prepareWorldUpdate();const auto after=prepared.state();require(hash(state,content)==before,"NPC files published during preparation");
    require(after.account==state.account&&after.financial==state.financial&&after.missions==state.missions&&after.mail==state.mail&&after.findPerson(investigator)->ratings==person->ratings,
        "NPC file attempt used Player claim rewards or changed investigator ratings");
    require(after.companyWorld->computers.size()==oldComputers+unsigned(options.birth),"Nested relay birth was omitted or repeated");
    require(after.npcWorld->people[1].missions.size()==unsigned(retained),"Selected head consumption was ignored");
    const auto &files=*after.findHost(Test::npcTraceTarget)->files;
    require(files.entries().empty()==(kind==2&&!custom&&!retained&&!named),"Selected formatting was omitted or forced");
    if(!retained&&!named)require(after.findPerson(investigator)->connection==SessionActorConnection{0,0,{person->localHost}},"File attempt omitted its connection reset");
    if(kind==1&&!named)require(after.news->size()==state.news->size()+1&&files==*host->files,"Native theft changed source files or omitted its news");
    if (options.modem) {
        const auto &savedMission = queue(state).missions.front();
        require(savedMission.target == Test::npcTraceModem && savedMission.links.front() == investigationModem,
            "Opening lost the distinct file source and investigation locations");
        require(after.findHost(investigationSite)->files == state.findHost(investigationSite)->files,
            "NPC file effects changed the investigation computer's files");
        const auto &sourceLogs = computer->logs->entries();
        const auto &newLogs = after.findComputer(Test::npcTraceTarget)->logs->entries();
        require(newLogs.size() == sourceLogs.size() + 2 && newLogs[newLogs.size() - 2].original &&
            newLogs[newLogs.size() - 2].original->type == 2 && newLogs.back().original &&
            newLogs.back().original->type == 3, "NPC bounce evidence missed the file source's owning computer");
        const auto *relay = after.findComputer(newLogs.back().original->source);
        require(relay && std::ranges::any_of(relay->logs->entries(), [&](const auto &entry) {
            return entry.original && entry.original->type == 5 && entry.original->data[0] == Test::npcTraceModem;
        }), "Relay evidence lost the dialled file source address");
        if (kind == 1) {
            require(after.news->front().type == 4 && after.news->front().data1 == Test::npcTraceTarget,
                "Stolen-files news did not name the source computer");
        } else {
            require(files.formatted() && after.news == state.news, "Deletion omitted formatting or issued early news");
        }
        const auto id = state.missionBoard->nextMissionId;
        const auto offer = std::ranges::find(after.missionBoard->offers, id, [](const auto &value) { return value.mission.id; });
        require(offer != after.missionBoard->offers.end() && offer->mission.type == 6 &&
            offer->mission.traceHacker == person->name && offer->mission.links == std::vector<std::string>{investigationSite},
            "File consequence did not open an investigation at the computer on the first link");
    }
    auto stale=f.game.prepareWorldUpdate();++state.creditRating;bool rejected=false;try{f.game.commitSecurity(stale);}catch(...){rejected=true;}--state.creditRating;
    require(rejected,"Stale file attempt was accepted");f.game.commitSecurity(prepared);
    require(state.sameWorld(after),"NPC files omitted a staged world effect");
    require(state.findPerson(investigator)==person&&state.findHost(Test::npcTraceTarget)==host&&
        state.findComputer(Test::npcTraceTarget)==computer&&&queue(state)==npc,"NPC files moved borrowed owners");
    const auto p=state.profile;SessionStorage storage(home);
    try {f.game.save(storage,content);}catch(const std::exception &error){throw std::runtime_error(std::string("NPC file save: ")+error.what());}
    const auto saved=[&] {try{return storage.load(p,content);}catch(const std::exception &error){throw std::runtime_error(std::string("NPC file load: ")+error.what());}}();require(saved.has_value(),"NPC files did not save");
    auto opening=[&] {try{return prepareSession(storage,content,p,{}, {},nullptr,reader);}catch(const std::exception &error){throw std::runtime_error(std::string("NPC file opening: ")+error.what());}}();f.game.publish(opening,content);
    require(f.game.state()->sameWorld(saved->state),"Opening replayed the NPC file attempt");
    std::cout<<hash(*f.game.state(),content)<<'\n';
}
void failures(const IcuData &icu,const fs::path &base,const Resources::Reader &reader,const fs::path &root) {
    for(const auto name:{"attempt-late","connection-late","logs-late","completion-late","connection-module","connection-budget",
            "connection-phase","connection-bank","connection-incomplete","attempt-budget","attempt-result","attempt-double"}) {
        phase=name;
        const auto content=ContentSet::load({base,root/name},&icu);Fixture f(content,reader,root/(std::string(name)+"-profiles"),fixture(content));
        auto &state=*f.game.state();quiet(state);state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("npc-attempt", state.findPerson(investigator)->name));
        const auto before=hash(state,content);bool rejected=false;
        try{(void)f.game.prepareWorldUpdate();}catch(const std::exception &error) {
            const std::string text=error.what();require(text.find("npc-files-private")==text.npos,"Private child error escaped");rejected=true;
            const std::string_view which=name;
            const auto target=which.starts_with("attempt")?npcMissionAttemptTarget:which.starts_with("connection")?npcConnectionTarget:
                which=="logs-late"?std::string_view("hacker-elite:world.access-logs"):missionGenerationTarget;
            require(text.find(content.behavior(target).provider)!=text.npos,"NPC attempt lost its failing child provider");
        }
        require(rejected&&hash(state,content)==before,"Late child error published NPC files, logs, news, offers, RNG or queue removal");
    }
    const auto content=ContentSet::load({base},&icu);
    phase="cancelled-candidate";
    {
        Fixture f(content,reader,root/"cancelled-profiles",fixture(content));auto &state=*f.game.state();quiet(state);
        state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("npc-attempt", state.findPerson(investigator)->name));
        const auto before=hash(state,content);auto prepared=f.game.prepareWorldUpdate();f.cancellation->store(true);bool rejected=false;
        try{f.game.commitSecurity(prepared);}catch(...){rejected=true;}
        require(rejected&&hash(state,content)==before,"Cancelled file candidate published effects");
    }
    phase="cancelled-child";
    {
        const auto changed=ContentSet::load({base,root/"birth"},&icu);const auto state=fixture(changed);
        auto cancellation=std::make_shared<std::atomic_bool>(false);auto resources=worldSource(changed, reader);
        resources.mask=[&] {auto image=loadSessionMask(changed, reader, true);cancellation->store(true);return image;};
        bool rejected=false;try{(void)prepareNpcConnection(changed,state,investigator,Test::npcTraceTarget,resources,cancellation);}
        catch(const ScriptError &error){rejected=error.reason==ScriptFailure::Cancelled;}
        require(rejected,"Nested relay cancellation lost its safe VM category");
    }
    phase="full-cohort";
    {
        auto state=fixture(content);auto model=*state.findComputer(Test::npcTraceTarget);
        for(const auto &host:state.hosts)if(!state.findComputer(host.address)) {
            auto computer=model;computer.address=host.address;computer.name="Extra "+host.address;computer.security.type=16;
            state.companyWorld->computers.push_back(std::move(computer));
            if(host.address=="127.0.0.1")state.initializedWorld->roles[InitializedComputerRole::Gateway]=host.address;
        }
        while(state.hosts.size()<maxWorldHosts) {
            const auto suffix=std::to_string(1000+state.hosts.size());auto computer=model;
            computer.address="max-"+suffix;computer.name="ZZZ max "+suffix;
            state.companyWorld->computers.push_back(computer);auto host=*state.findHost(Test::npcTraceTarget);
            host.address=computer.address;host.files=FileBank(20);state.hosts.push_back(std::move(host));
        }
        state.validate(content);const auto before=state;const auto connected=prepareNpcConnection(content,state,investigator,Test::npcTraceTarget);
        require(state.sameWorld(before)&&connected.state.companyWorld->computers.size()==maxWorldHosts&&connected.observation.route.size()>=4,
            "Full computer/location cohorts exceeded the selected route budget or changed the source");
    }
    phase="full-cleanup";
    {
        auto state=fixture(content);const auto probe=prepareNpcConnection(content,state,investigator,Test::npcTraceTarget);
        const auto &route=probe.observation.route;const auto hop=std::size_t(probe.observation.cleanupHop);require(hop>0,"Default cleanup omitted its segment");
        auto &computer=*std::ranges::find(state.companyWorld->computers,route[hop],&SessionComputer::address);
        while(computer.logs->entries().size()+1<AccessLogBank::maxSlots)
            computer.logs->append({state.date-60,route[hop-1],state.findPerson(investigator)->name,5,0,{}});
        const auto original=computer.logs->entries();const auto connected=prepareNpcConnection(content,state,investigator,Test::npcTraceTarget);
        const auto &after=connected.state.findComputer(computer.address)->logs->entries();require(after.size()==AccessLogBank::maxSlots,"Full cleanup changed physical extent");
        for(std::size_t i=0;i<original.size();++i)require(after[i].original==original[i].original,"Full cleanup changed original evidence");
    }
    for(const auto kind:{3,4}) {
        phase="ignored-kind-"+std::to_string(kind);
        auto state=fixture(content);auto &mission=queue(state).missions.front();mission.type=kind;mission.allDeletionCategory.reset();mission.data.clear();mission.displayFile.clear();
        if(kind==3) {mission.target=Test::companyInternal;mission.financialQuery=SessionFinancialQuery{50,FinancialQueryMode::Balance,{}};}
        else {mission.target="academic";mission.recordChange=SessionRecordChange{"Nobody","Degree","",""};}
        state.findPerson(investigator)->agent.reset();state.findPerson(investigator)->ratings.uplink.reset();state.findPerson(investigator)->connection.reset();
        for(auto &computer:state.companyWorld->computers)computer.logs.reset();
        state.validate(content);auto schedule=*state.worldSchedule;state.worldSchedule.reset();auto expected=state;queue(expected).missions.clear();
        const auto ignored=prepareNpcMissionAttempt(content,state,schedule,state.findPerson(investigator)->name);
        require(ignored.state.sameWorld(expected)&&ignored.observation.outcome==NpcAttemptOutcome::Ignored,
            "Native no-op kinds queried unknown rank/evidence or retained their head");
    }
    for(const auto name:{"unknown-rank","unknown-targetable","unknown-logs","empty-pool","full-bank","unknown-local-logs"}) {
        phase=name;
        auto state=fixture(content);const std::string which=name;
        if(which=="unknown-rank") {state.findPerson(investigator)->agent.reset();state.findPerson(investigator)->ratings.uplink.reset();}
        else if(which=="unknown-targetable")for(auto &host:state.hosts)host.targetable.reset();
        else if(which=="unknown-logs")for(auto &computer:state.companyWorld->computers)computer.logs.reset();
        else if(which=="empty-pool")for(auto &host:state.hosts)host.targetable=false;
        else if(which=="unknown-local-logs") {
            auto &person = *state.findPerson(investigator);
            person.ratings.uplink = 1;
            auto &computers = state.companyWorld->computers;
            const auto local = std::ranges::find(computers, person.localHost, &SessionComputer::address);
            require(local != computers.end(), "NPC fixture has no local computer");
            local->logs.reset();
        }
        else for(auto &computer:state.companyWorld->computers)while(computer.logs->entries().size()<AccessLogBank::maxSlots)
            computer.logs->append({state.date,"LOCAL","owner",1,0,{}});
        if(which!="unknown-targetable")state.validate(content);const auto before=state;bool rejected=false;
        try{(void)prepareNpcConnection(content,state,investigator,Test::npcTraceTarget,worldSource(content, reader));}catch(...){rejected=true;}
        require(rejected&&state.sameWorld(before),"Unknown/limited connection fabricated success or published a prefix");
    }
}
struct FilePageOptions {bool custom=false,translated=false;};
void showFiles(SDL_Renderer &renderer,const IcuData &icu,const fs::path &root,const fs::path &base,const fs::path &font,
        GameSession &game,FilePageOptions options={}) {
    const bool custom=options.custom,translated=options.translated;
    std::vector<fs::path> packs{base};if(custom)packs.push_back(root/"custom");if(translated)packs.push_back(root/"translation");
    auto resources=std::make_unique<Resources>();resources->load(root/"ui",ResourceVariant::MacOS);
    const std::vector<std::vector<std::uint8_t>> fallbacks{Detail::readFile(font,16*1024*1024)};
    auto assets=std::make_unique<LoginAssets>(*resources,fallbacks);
    auto shared=std::make_unique<CatalogLoginData>(CatalogLoginData{.data=icu,
        .content=std::make_unique<const ContentSet>(ContentSet::load(packs,&icu)),.assets=std::move(assets),
        .locale="en",.localized=false,.resources=std::move(resources),.resourceVariant=ResourceVariant::MacOS});
    auto connected=game.prepareConnection({"127.0.0.1",Test::npcTraceTarget},true,*shared->content);game.commitConnection(connected);
    const auto *record=game.state()->findComputer(Test::npcTraceTarget)->records.first("Name","admin");require(record,"Target administrator missing");
    auto login=game.prepareAuthentication("admin",*record->field("Password"));require(bool(login),"Cannot authenticate saved NPC target");game.commitAuthentication(*login);
    ButtonManager buttons;MessageBox messages(shared->data,buttons,shared->assets->fonts,*shared->content,"en",1024,768);
    const auto operation = RemoteOperation::ListFiles;
    RemoteView page(renderer, ViewSource(*shared, *shared->content), buttons, messages, game, 1000,
                    operation, RemoteView::lookup(*shared->content, operation));
    page.start();
    page.update(9000);
    require(!page.takeError(), "Existing file page rejected saved NPC effects");
    bool found=false;for(const auto &button:page.registrations())if(button->caption.find("NPC data")!=std::string::npos)found=true;
    require(found==custom,"Existing file page did not show selected retained/deleted files");
    const auto title=buttons.get("fileserverscreen_filenametitle");require(title&&title->caption==(translated?"NPC files":"Filename"),"Catalog-only file header was ignored");
    require(SDL_SetRenderDrawColor(&renderer,255,255,255,255)&&SDL_RenderClear(&renderer),"Cannot clear NPC file page");page.draw();require(SDL_RenderPresent(&renderer),"Cannot present NPC file page");
}
void recurring(const IcuData &icu,const fs::path &base,const fs::path &root,const fs::path &font,
        const Resources::Reader &reader,bool restart) {
    require(SDL_Init(SDL_INIT_VIDEO),"Cannot initialize NPC file UI");struct Quit{~Quit(){SDL_Quit();}}quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("NPC files",1024,768,SDL_WINDOW_HIDDEN),SDL_DestroyWindow);
    require(bool(window),"Cannot create NPC file window");
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);require(bool(renderer),"Cannot create NPC renderer");
    for(const auto name:{"default","custom"}) {
        phase=std::string(name)+(restart?"-recurring-restart":"-recurring");
        const bool custom=std::string_view(name)=="custom";const auto content=custom?ContentSet::load({base,root/"custom"},&icu):ContentSet::load({base},&icu);
        const auto step=[&](GameSession &game,const fs::path &home) {
            auto &state=*game.state();auto due=std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::NpcMissionDispatch));
            require(due!=state.worldSchedule->events.end(),"Uptake phase missing");state.date=due->date+3;state.worldNextUpdate=0;
            auto uptake=game.prepareWorldUpdate();game.commitSecurity(uptake);
            due=std::ranges::find_if(state.worldSchedule->events, isNpcAttemptEvent);require(due!=state.worldSchedule->events.end(),"Uptake omitted its file attempt");
            state.date=due->date+3;state.worldNextUpdate=0;auto attempt=game.prepareWorldUpdate();game.commitSecurity(attempt);game.save(SessionStorage(home),content);
        };
        const auto expected=root/(std::string(name)+"-continuous.bin");
        if(!restart)for(const auto mode:{"continuous","restarted"}) {
            auto initial=fixture(content);auto mission=queue(initial).missions.front();queue(initial).missions.clear();
            for(auto &person:initial.population->people)person.targetable=false;initial.findPerson(investigator)->targetable=true;queue(initial).status=0;
            initial.missionBoard->offers.clear();for(unsigned i=0;i<3;++i) {mission.id=initial.missionBoard->nextMissionId++;mission.npcPriority=true;initial.missionBoard->offers.push_back({mission,initial.date,mission.details,0,-1});}
            Fixture f(content,reader,root/(std::string(name)+"-"+mode),std::move(initial));auto &state=*f.game.state();quiet(state);
            std::erase_if(state.worldSchedule->events,[](const auto &event){return isStatelessPackEvent(event, "hacker-elite", "npc-dispatch");});state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("npc-dispatch"));
            step(f.game,f.home);
            if(std::string_view(mode)=="continuous") {step(f.game,f.home);step(f.game,f.home);const auto bytes=encodeSessionRecord(*f.game.state(),content);std::ofstream out(expected,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());require(bool(out),"Cannot save recurring comparison");showFiles(*renderer,icu,root,base,font,f.game,{.custom=custom});}
        } else {
            const auto home=root/(std::string(name)+"-restarted");OnboardingProfile p;require(OnboardingProfiles(home).load("Agent",p).succeeded(),"Recurring NPC profile missing");
            SessionStorage storage(home);auto opening=prepareSession(storage,content,p,{}, {},nullptr,reader);GameSession game;game.publish(opening,content);
            step(game,home);step(game,home);require(encodeSessionRecord(*game.state(),content)==Detail::readFile(expected,16*1024*1024),"Restart changed recurring NPC files, evidence, RNG or event order");showFiles(*renderer,icu,root,base,font,game,{.custom=custom});
            const auto translated=custom?ContentSet::load({base,root/"custom",root/"translation"},&icu):ContentSet::load({base,root/"translation"},&icu);
            const auto saved=storage.load(p,translated);auto changed=prepareSession(storage,translated,p,{}, {},nullptr,reader);GameSession translatedGame;translatedGame.publish(changed,translated);
            require(saved&&translatedGame.state()->sameWorld(saved->state),"Catalog-only selection changed NPC files");showFiles(*renderer,icu,root,base,font,translatedGame,{.custom=custom,.translated=true});
        }
    }
}
void inspect(const ContentSet &content,const fs::path &root,const Resources::Reader &reader) {
    std::vector<fs::path> homes;
    for(const auto mode:{"on","off"})for(const auto name:{"theft","deletion","custom","retained","named","birth"})homes.push_back(root/mode/name);
    for(const auto name:{"default-continuous","default-restarted","custom-continuous","custom-restarted"})homes.push_back(root/name);
    for(const auto &home:homes) {
        phase="inspect-"+home.filename().string();OnboardingProfile p;require(OnboardingProfiles(home).load("Agent",p).succeeded(),"Inspection profile missing");
        SessionStorage storage(home);const auto saved=storage.load(p,content);require(saved.has_value(),"Inspection state missing");
        auto opening=prepareSession(storage,content,p,{}, {},nullptr,reader);GameSession game;game.publish(opening,content);
        require(game.state()->sameWorld(saved->state),"Changed provider replayed saved NPC file effects");
    }
}
}
int main(int argc,char **argv) {
    try {
        if(argc!=6&&argc!=7)return 2;const fs::path data=argv[1],base=argv[2],root=argv[3],font=argv[5];const IcuData icu{data};
        const auto content=ContentSet::load({base},&icu);Resources assets;assets.load(root/"dataset",ResourceVariant::MacOS);const auto reader=assets.reader();
        const auto selected=[&](const char *name){return ContentSet::load({base,root/name},&icu);};
        const std::string mode=argv[4];
        if (mode == "generated-deletion" || mode == "generated-theft") {
            phase = mode;
            generatedFileUptake(content, reader, root / mode, mode == "generated-theft");
            return 0;
        }
        if (mode == "pending-reopen") {
            phase = "pending-reopen";
            reopenPendingDeletion(content, reader, root / "pending-reopen");
            return 0;
        }
        if (mode == "modem") {
            phase = "modem theft";
            one(content, reader, root / "modem-theft", {.kind = 1, .modem = true});
            phase = "modem deletion";
            one(content, reader, root / "modem-deletion", {.modem = true});
            return 0;
        }
        if(mode=="inspect") {inspect(selected("connection-late"),root,reader);return 0;}
        if(mode.starts_with("recurring")) {recurring(icu,base,root,font,reader,mode=="recurring-restart");return 0;}
        if(argc==7)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        phase="theft";one(content,reader,root/mode/"theft",{.kind=1});phase="deletion";one(content,reader,root/mode/"deletion");
        phase="custom";one(selected("custom"),reader,root/mode/"custom",{.skipFormat=true});phase="retained";one(selected("retained"),reader,root/mode/"retained",{.retain=true});
        phase="named";one(content,reader,root/mode/"named",{.named=true});phase="birth";one(selected("birth"),reader,root/mode/"birth",{.birth=true});
        phase="low-rank";one(content,reader,root/mode/"low-rank",{.skill=2});
        if(argc==6) {vectors(content,reader,root);failures(icu,base,reader,root);}
        return 0;
    }catch(const std::exception &error){std::cerr<<phase<<": "<<error.what()<<'\n';return 1;}
}
