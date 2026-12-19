// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "npc_trace_fixture.h"
#include "game/company_world.h"
#include "game/game_session.h"
#include "game/mission_generation.h"
#include "game/session_creation.h"
#include "game/world_limits.h"
#include "game/world_population.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "resources/resources.h"
#include <algorithm>
#include <atomic>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json=nlohmann::json;
namespace fs=std::filesystem;
std::string phase;
void require(bool ok,const char *why){if(!ok)throw std::runtime_error(phase+": "+why);}
Json wire(const SessionState &state,const ContentSet &content){
    const auto bytes=encodeSessionRecord(state,content);return Json::parse(bytes.begin()+8,bytes.end()-4).at("state");
}
SessionState world(const ContentSet &content, const OnboardingProfile &profile) {
    auto state=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addCompanyWorld(state);state.generation=1;state.uplinkRating=10;
    auto &target=state.companyWorld->computers[1];target.name="Fixture Mainframe";target.security.type=4;
    target.highSecurity=std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password,10},{SecurityChallengeKind::Voice,10}};
    target.externallyOpen=false;target.logs.emplace();
    state.companyWorld->companies[0].administrator="Unlisted";state.companyWorld->companies[0].managingDirector="Unlisted";
    state.validate(content);return state;
}
SessionState configure(SessionState state,const Json &test){
    state.randomSeed=test.at("seed").get<std::uint32_t>();state.uplinkRating=test.value("rank",10u);
    auto &target=state.companyWorld->computers[1];
    if(test.value("birth",false)){target.security.type=0;target.highSecurity.reset();}
    if(test.value("offline",false))target.running=false;
    if(test.value("protected",false))std::ranges::find(state.hosts,target.address,&SessionHost::address)->targetable=false;
    if(test.value("government",false)){
        state.companyWorld->companies.push_back({"Government",{},{},2,3,0,0,false});target.company="Government";
    }
    if (test.value("same_name", false)) {
        target.name = target.company + " Central Mainframe";
        auto computer = target;
        auto host = *state.findHost(target.address);
        computer.address = host.address = "10.20.30.42";
        computer.running = true;
        state.companyWorld->computers.push_back(std::move(computer));
        state.hosts.push_back(std::move(host));
    }
    if(test.value("extra",false)){
        auto computer=state.companyWorld->computers[1];
        auto host=*state.findHost(computer.address);
        computer.address="10.20.30.43";computer.name="Second Mainframe";
        host.address=computer.address;
        state.companyWorld->computers.push_back(std::move(computer));state.hosts.push_back(std::move(host));
    }
    if (test.value("reorder", false)) {
        state.companyWorld->computers[1].name = "North Mainframe";
        state.companyWorld->computers.back().name = "Another Mainframe";
    }
    if (state.uplinkRating < 10) {
        // File-family draws in the mixed-rank vectors resolve to the sole employer's machines.
        auto computer = Test::companyFacts().computers[1];
        computer.address = "10.20.30.44";
        auto host = *state.findHost(Test::companyInternal);
        host.address = computer.address;
        state.companyWorld->computers.push_back(std::move(computer));
        state.hosts.push_back(std::move(host));
    }
    if(test.value("excluded",false))for(const std::string name:{"Player","Government","Uplink","Sample Company","ARC","Arunmor","Darwin Research Associates","Inactive"})
        state.companyWorld->companies.push_back({name,{},{},name=="Inactive"?0:2,3,0,0,false});
    if(test.value("full",false))while(state.hosts.size()<maxWorldHosts){auto host=state.hosts[0];host.address="extra-"+std::to_string(state.hosts.size());state.hosts.push_back(std::move(host));}
    return state;
}
Json summary(const SessionState &state,const ContentSet &content){
    Json offers=Json::array();
    for(const auto &offer:state.missionBoard->offers){
        const auto &m=offer.mission;
        require(m.type==8&&m.data==m.target&&m.displayFile.empty()&&m.links==std::vector<std::string>{m.target}&&m.codes.empty()&&
            !m.accountChange&&!m.financialQuery&&!m.recordChange&&!m.traceHacker&&!m.allFileTheft&&!m.allDeletionCategory&&
            m.contactTerms&&m.contactTerms->moneyReason&&m.contactTerms->targetInformation&&!m.contactTerms->securityInformation,
            "Generated remove-computer fields or Contact terms differ");
        const auto text=[&](const SessionText &value){return formatSessionText(content,"en",value);};
        const auto *target=state.findComputer(m.target);
        offers.push_back({{"id",m.id},{"target",m.target},{"location",target->name},{"difficulty",m.difficulty},{"payment",m.payment},
            {"minimum",offer.minimumRating},{"accept",offer.acceptRating},{"date",offer.date},{"maximum",m.contactTerms->maximumPayment},
            {"owner",target->company},{"description",text(m.description)},{"public",text(offer.publicDetails)},
            {"details",text(m.details)},{"money",text(*m.contactTerms->moneyReason)},{"target_info",text(*m.contactTerms->targetInformation)}});
    }
    return {{"seed",std::get<std::uint32_t>(state.randomSeed.value())},{"next",state.missionBoard->nextMissionId},{"offers",offers}};
}
void matrix(const fs::path &data,const fs::path &base,const fs::path &root){
    IcuData icu(data);const auto normal=ContentSet::load({base},&icu);
    OnboardingProfile profile{{"Agent","remove-generation-private"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(normal)};
    const auto original=world(normal,profile);Json cases;std::ifstream(root/"cases.json")>>cases;Json outputs=Json::array();
    for(std::size_t i=0;i<cases.size();++i){
        phase="vector "+std::to_string(i);const auto &test=cases[i];
        std::vector<fs::path> packs{base};if(test.contains("provider"))packs.push_back(root/test.at("provider").get<std::string>());
        const auto content=ContentSet::load(packs,&icu);auto state=configure(original,test);state.validate(content);
        const auto before=state;auto token=std::make_shared<std::atomic_bool>(false);unsigned masks=0,reads=0;
        CompanyWorldSource source{[&]{++masks;if(test.value("cancel",false))token->store(true);
            return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)};},
            [&](std::string_view key){++reads;require(key=="data/wordlist.txt","Unexpected birth resource");
                if(test.value("source_error",false))throw std::runtime_error("remove-generation-private");
                const std::string words="alpha beta gamma";return std::vector<std::uint8_t>(words.begin(),words.end());}};
        MissionGeneration owner(content,token);Json value{{"before",wire(before,content)}};
        try{
            const auto after=owner.generate(state,test.value("initial",false),test.value("no_source",false)?nullptr:&source);
            value["after"]=wire(after,content);value["summary"]=summary(after,content);
            auto isolated=after;isolated.randomSeed=before.randomSeed;isolated.hosts=before.hosts;
            isolated.companyWorld=before.companyWorld;isolated.missionBoard=before.missionBoard;
            require(isolated.sameWorld(before),"Generation changed another game domain");
            const auto saved=encodeSessionRecord(after,content);
            require(decodeSessionRecord(saved,profile,content).sameWorld(after),"Offer/birth state failed save round trip");
            if(test.value("save",false)){
                std::ofstream stream(root/"matrix-saved.bin",std::ios::binary);stream.write(reinterpret_cast<const char*>(saved.data()),saved.size());
            }
        }catch(const ScriptError &error){require(!owner.checkActive(),"Failed provider retained authority");value["error"]=int(error.reason);}
        catch(const std::exception &error){
            require(std::string_view(error.what()).find("remove-generation-private")==std::string_view::npos,"Private error escaped");
            require(!owner.checkActive(),"Failed provider retained authority");value["error"]=-1;
        }
        require(state.sameWorld(before),"Generation changed borrowed input");value["masks"]=masks;value["reads"]=reads;outputs.push_back(std::move(value));
    }
    std::ofstream(root/"observed.json")<<outputs.dump();
}
void live(const fs::path &data,const fs::path &base,const fs::path &root,std::string_view mode){
    const bool restore = mode.starts_with("--restore");
    const bool collision = mode == "--offline-collision" || mode == "--restore-collision";
    const bool offline = collision || mode == "--offline-distinct";
    phase = mode;
    IcuData icu(data);const auto content=ContentSet::load({base,root/(restore?"poison":"live-parent")},&icu);
    Resources resources;resources.load(root/"resources",ResourceVariant::MacOS);
    const auto home = root / (collision ? "offline-collision-profiles" : offline ? "offline-distinct-profiles" : "profiles");
    fs::create_directory(home);
    OnboardingProfiles profiles(home);SessionStorage storage(home);GameSession game;
    OnboardingProfile profile{{"Agent","remove-generation-private"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)};
    if(restore){
        require(profiles.load("Agent",profile).succeeded(),"Missing saved profile");const auto saved=storage.load(profile,content);require(bool(saved),"Missing saved live birth");
        const auto opening=prepareSession(storage,content,profile,{}, {},nullptr,resources.reader());
        if (!opening.state()->sameWorld(saved->state)) {
            const auto changed = Json::diff(wire(saved->state, content), wire(*opening.state(), content));
            for (const auto &field : changed) std::cerr << field.at("path").get<std::string>() << '\n';
        }
        require(opening.state()->sameWorld(saved->state),"Restore regenerated saved mainframe or offers");return;
    }
    require(profiles.create(profile).succeeded()&&profiles.complete(profile).succeeded(),"Cannot create live profile");profile.stage=OnboardingProfile::Stage::GatewayConnected;
    auto opening=prepareSession(storage,content,profile,[&](ScriptCancellation){
        auto state=configure(world(content,profile),{{"seed",1},{"birth",!offline},{"offline",offline}});
        if (collision) {
            auto &computer = state.companyWorld->computers[1];
            computer.name = computer.company + " Central Mainframe";
        }
        state.generation=0;state.gateway.definitionValue=0;state.playerConvictions=std::string{};return state;
    }, {},nullptr,resources.reader());
    game.publish(opening,content);auto &state=*game.state();state.bootComplete=true;state.speed=1;state.uplinkRating=10;
    const auto date=state.date;state.worldSchedule.emplace();state.worldSchedule->missionDueEnabled=false;
    state.worldSchedule->insert(WorldEventKind::MissionGeneration,date);
    for(const auto kind:{WorldEventKind::SecurityReset,WorldEventKind::OfferExpiry,WorldEventKind::LoanInterest,
                         WorldEventKind::RecentHackCheck})state.worldSchedule->insert(kind,date+1000000);
    if (state.npcWorld) state.worldSchedule->insert(WorldEventKind::NpcMissionDispatch, date + 1000000);
    state.loanInterestNext=date+1000000;state.date=date+1;state.worldNextUpdate=date;
    Json config;std::ifstream(root/"live.json")>>config;state.randomSeed=config.at("seed").get<std::uint32_t>();
    const auto before=state;const auto *borrowed=&*state.findHost(Test::companyInternal)->files;
    auto pending=game.prepareWorldUpdate();require(state.sameWorld(before),"Live preparation changed world");
    require(pending.state().hosts.size()==before.hosts.size()+1&&pending.state().missionBoard->offers.size()==1,"Live kind-8 birth/offer missing");
    ++state.age;bool rejected=false;try{game.commitSecurity(pending);}catch(const std::exception &){rejected=true;}
    require(rejected,"Stale birth published");--state.age;require(state.sameWorld(before),"Stale birth leaked fields");
    auto accepted=game.prepareWorldUpdate();Json value{{"before",wire(before,content)},{"after",wire(accepted.state(),content)},{"summary",summary(accepted.state(),content)}};
    const auto address=accepted.state().missionBoard->offers.front().mission.target;game.commitSecurity(accepted);
    require(&*state.findHost(Test::companyInternal)->files==borrowed&&state.findComputer(address)&&state.findComputer(address)->highSecurity,
        "Birth publication replaced a borrowed bank or omitted requirements");
    require(state.worldSchedule->events.front().kind == WorldEventKind::MissionGeneration &&
            state.worldSchedule->events.front().date == date + 720 * 60,
            "Birth publication lost the recurring generation event");
    if (offline) {
        const auto &original = *state.findComputer(Test::companyInternal);
        require(original == *before.findComputer(Test::companyInternal) && address != original.address &&
                state.findComputer(address)->running && (state.findComputer(address)->name == original.name) == collision,
                "Offline birth replaced or renamed a computer");
    }
    require(MissionGeneration(content).nextDeadline(state.date)==state.date+720*60,"Generation cadence changed");
    std::ofstream(root/(std::string(mode.substr(2))+"-observed.json"))<<value.dump();
    game.save(storage, content);
    const auto boardCheckpoint = state;
    const auto offer = state.missionBoard->offers.front().mission;
    auto contactHome = home;
    contactHome += "-contact";
    fs::copy(home, contactHome, fs::copy_options::recursive);

    const auto admitFromSave = [&](const SessionStorage &branchStorage, bool negotiate) {
        auto reopened = prepareSession(branchStorage, content, profile, {}, {}, nullptr, resources.reader());
        require(reopened.state()->sameWorld(boardCheckpoint) && reopened.state()->generation == boardCheckpoint.generation,
                "Generated board or mainframe changed on reopen");
        GameSession branch;
        branch.publish(reopened, content);
        auto &live = *branch.state();
        auto route = branch.prepareMainframeConnection({"127.0.0.1", Test::companyPublic, address}, content);
        require(route.connected(), "Reopened mainframe lacks connection authority");
        branch.commitConnection(route);
        require(!branch.remotePrincipal(), "Reopened mainframe connection bypassed its parent");
        auto internal = branch.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
        branch.commitConnection(internal);
        auto login = branch.prepareAuthentication(profile.registration.name, profile.registration.password);
        require(login.has_value(), "Internal Services login failed");
        branch.commitAuthentication(*login);

        auto assigned = offer;
        const auto balance = live.account.balance;
        if (negotiate) {
            auto chat = branch.prepareMissionContact(offer.id, content);
            require(chat.outcome() == MissionContactOutcome::Eligible, "Type-8 Contact eligibility failed after reopen");
            branch.commitMissionContact(chat);
            auto advance = branch.prepareMissionContactQuestion(MissionContactQuestion::HalfUpfront);
            branch.commitMissionContact(advance);
            auto agree = branch.prepareMissionContactQuestion(MissionContactQuestion::Agree);
            require(agree.outcome() == MissionContactOutcome::Agreed && live.account.balance == balance,
                    "Type-8 Contact agreement failed or paid before commit");
            branch.commitMissionContact(agree);
            assigned.paymentStatus = 1;
        } else {
            const auto beforeAdmission = live;
            auto admission = branch.prepareMissionAdmission(offer.id, content);
            require(admission.outcome() == MissionAdmissionOutcome::Accepted && live.sameWorld(beforeAdmission),
                    "Type-8 automatic admission failed or published early");
            branch.commitMissionAdmission(admission);
        }
        require(live.missions.back() == assigned && live.missionBoard->offers.empty() &&
                    std::ranges::find(live.links, address) != live.links.end() &&
                    live.account.balance == balance + (negotiate ? offer.payment / 2 : 0),
                "Reopened type-8 offer lost its identity, terms, payment or grants");
        auto leave = branch.prepareConnection({"127.0.0.1"}, false, content);
        branch.commitConnection(leave);
        branch.save(branchStorage, content);
        auto saved = prepareSession(branchStorage, content, profile, {}, {}, nullptr, resources.reader());
        require(saved.state()->sameWorld(live) && saved.state()->generation == live.generation,
                "The admitted type-8 offer changed on reopen");
    };
    admitFromSave(storage, false);
    admitFromSave(SessionStorage(contactHome), true);
}

void emptyBankRecurrence(GameSession &game, const fs::path &root) {
    auto &world = *game.state();
    const auto address = world.missions.back().target;
    const auto bank = [&] { return world.findFinancialBank(address); };
    require(bank() && bank()->entries().empty(), "Financial framing bank did not reopen empty");
    const auto capturedBank = *bank();
    const auto missions = world.missions;
    Json draws;
    std::ifstream(root / "frame-empty-bank-recurrence.json") >> draws;
    world.bootComplete = true;
    world.speed = 1;
    world.randomSeed = draws.at("seed").get<std::uint32_t>();

    const auto next = [&] {
        const auto &events = world.worldSchedule->events;
        const auto event = std::ranges::find(events, WorldEventKind::MissionGeneration, &WorldEvent::kind);
        require(event != events.end(), "Missing generation successor");
        return *event;
    };
    const auto advance = [&] {
        const auto notification = next();
        world.date = notification.date + 1;
        world.worldNextUpdate = notification.date - 1;
        const auto before = world;
        auto prepared = game.prepareWorldUpdate();
        require(world.sameWorld(before), "Scheduled generation published early");
        game.commitSecurity(prepared);
        require(next().date == notification.date + 43200 &&
                    std::ranges::find(world.worldSchedule->events, notification.sequence, &WorldEvent::sequence) ==
                        world.worldSchedule->events.end(),
                "Scheduled generation did not publish its next deadline");
        require(bank() && *bank() == capturedBank && world.missions == missions,
                "Scheduled generation changed the empty bank or its assigned framing objectives");
        return before;
    };

    auto skipped = advance();
    skipped.worldSchedule = world.worldSchedule;
    skipped.worldNextUpdate = world.worldNextUpdate;
    skipped.randomSeed = draws.at("after_decline").get<std::uint32_t>();
    require(world.sameWorld(skipped), "Empty-bank draw changed more than RNG and scheduling");

    advance();
    require(world.missionBoard->offers.size() == 1 &&
                world.missionBoard->offers.front().mission.frameUserCrime == FrameUserCrime::Financial &&
                world.missionBoard->offers.front().mission.target == address &&
                world.randomSeed == draws.at("after_offer").get<std::uint32_t>(),
            "Next generation did not reuse the same bank for a financial framing offer");
}

void verifyGeneratedRemoveUserNpc(const ContentSet &content, const Resources::Reader &reader,
                                  const SessionStorage &storage, const SessionState &checkpoint) {
    constexpr PersonId investigator = 9;
    constexpr auto dispatch = WorldEventKind::NpcMissionDispatch;
    constexpr auto attempt = WorldEventKind::NpcMissionAttempt;
    const auto offer = checkpoint.missionBoard->offers.front();
    require(offer.mission.type == 10 && !offer.mission.npcPriority,
            "Remove User NPC uptake requires an ordinary generated offer");
    auto opening = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
    require(opening.state()->sameWorld(checkpoint) && opening.state()->generation == checkpoint.generation,
            "The generated Remove User board changed on NPC reopen");
    GameSession game;
    game.publish(opening, content);
    const auto queue = [investigator](auto &state) -> auto & {
        return *std::ranges::find(state.npcWorld->people, investigator, &SessionNpcPerson::person);
    };
    auto &world = *game.state();
    for (auto &person : world.population->people) person.targetable = person.id == investigator;
    for (auto &company : world.companyWorld->companies) company.mailboxTargetable = false;
    world.findPerson(investigator)->ratings.uplink = 30;
    const auto eligibleDate = offer.date + 7 * 86400;
    const auto deferred = eligibleDate + 1000000;
    auto &schedule = *world.worldSchedule;
    std::erase_if(schedule.events, [](const auto &event) { return event.kind == dispatch; });
    for (auto &event : schedule.events) event.date = deferred;
    std::ranges::sort(schedule.events, {}, &WorldEvent::sequence);
    schedule.insert(dispatch, eligibleDate - 1);
    schedule.insert(dispatch, eligibleDate);
    world.loanInterestNext = deferred;

    const auto reopen = [&] {
        const auto &live = *game.state();
        game.save(storage, content);
        auto saved = prepareSession(storage, content, live.profile, {}, {}, nullptr, reader);
        require(saved.state()->sameWorld(live) && saved.state()->generation == live.generation,
                "The Remove User NPC checkpoint changed on reopen");
        game.publish(saved, content);
    };
    const auto tick = [&](std::uint32_t date) {
        auto &live = *game.state();
        live.date = date;
        live.worldNextUpdate = date - 1;
        const auto before = live;
        auto update = game.prepareWorldUpdate();
        require(live.sameWorld(before), "Remove User NPC preparation published early");
        game.commitSecurity(update);
    };
    reopen();
    tick(eligibleDate);
    const auto &waiting = *game.state();
    require(waiting.missionBoard->offers == std::vector{offer} && queue(waiting).missions.empty() &&
                waiting.worldSchedule->firstDeadline(dispatch) == eligibleDate,
            "NPC dispatch took the Remove User offer at exactly seven days");
    tick(eligibleDate + 1);
    const auto &assigned = *game.state();
    const auto &events = assigned.worldSchedule->events;
    const auto pending = std::ranges::find(events, attempt, &WorldEvent::kind);
    require(assigned.missionBoard->offers.empty() && queue(assigned).missions == std::vector{offer.mission} &&
                assigned.missions == checkpoint.missions && pending != events.end() &&
                pending->agent == assigned.findPerson(investigator)->name && pending->date > assigned.date,
            "Generated Remove User uptake lost the assignment or its scheduled investigator");
    const auto attemptDate = pending->date;

    reopen();
    tick(attemptDate);
    const auto &before = *game.state();
    require(queue(before).missions == std::vector{offer.mission} &&
                before.worldSchedule->firstDeadline(attempt) == attemptDate,
            "The reopened Remove User attempt ran at its exact deadline");
    auto expected = before;
    expected.date = attemptDate + 1;
    expected.worldSchedule->detachDue(expected.date);
    queue(expected).missions.clear();
    tick(expected.date);
    const auto &after = *game.state();
    expected.worldNextUpdate = after.worldNextUpdate;
    require(after.sameWorld(expected), "The Remove User attempt did more than consume its generated head");
    reopen();
}

void verifyGeneratedRemoveUserRankGate(const ContentSet &content, const Resources::Reader &reader,
                                       const SessionStorage &storage, SessionState checkpoint) {
    const auto offer = checkpoint.missionBoard->offers.front();
    require(offer.minimumRating < offer.acceptRating, "Remove User fixture needs separate viewing and admission ranks");
    checkpoint.uplinkRating = offer.minimumRating;
    storage.save(checkpoint, content);
    auto opening = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
    require(opening.state()->sameWorld(checkpoint) && opening.state()->generation == checkpoint.generation,
            "The viewing-rank Remove User checkpoint changed on reopen");
    GameSession game;
    game.publish(opening, content);
    auto connection = game.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
    game.commitConnection(connection);
    const auto &profile = checkpoint.profile;
    auto login = game.prepareAuthentication(profile.registration.name, profile.registration.password);
    require(bool(login), "Cannot authenticate for Remove User rank gate");
    game.commitAuthentication(*login);

    const auto id = offer.mission.id;
    auto &live = *game.state();
    const auto before = live;
    require(game.missionOfferVisible(id), "Generated Remove User offer hidden at minimum rank");
    auto declined = game.prepareMissionAdmission(id, content);
    require(declined.outcome() == MissionAdmissionOutcome::InsufficientRating && live.sameWorld(before),
            "Remove User rank gate did not decline cleanly");
    game.commitMissionAdmission(declined);
    require(live.sameWorld(before) && game.missionOfferVisible(id), "Remove User rank denial changed the board or world");

    auto leave = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(leave);
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(live) && reopened.state()->generation == live.generation,
            "Remove User rank denial changed on reload");
}

void verifyGeneratedRemoveUserExpiry(const ContentSet &content, const Resources::Reader &reader,
                                     const SessionStorage &storage, const SessionState &checkpoint) {
    constexpr auto expiry = WorldEventKind::OfferExpiry;
    constexpr std::uint32_t day = 86400;
    auto opening = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
    require(opening.state()->sameWorld(checkpoint) && opening.state()->generation == checkpoint.generation,
            "The generated Remove User board changed on expiry reopen");
    GameSession game;
    game.publish(opening, content);
    auto &live = *game.state();
    auto &board = *live.missionBoard;
    const auto offer = board.offers.front();
    auto first = offer;
    first.date -= 60;
    first.mission.id = static_cast<std::uint32_t>(board.nextMissionId++);
    board.offers.insert(board.offers.begin(), first);
    const auto nextId = board.nextMissionId;

    const auto cutoff = offer.date + 30 * day;
    const auto deferred = cutoff + 100 * day;
    auto &schedule = *live.worldSchedule;
    std::erase_if(schedule.events, [](const auto &event) { return event.kind == expiry; });
    for (auto &event : schedule.events) event.date = deferred;
    std::ranges::sort(schedule.events, {}, &WorldEvent::sequence);
    schedule.insert(expiry, cutoff - 1);
    schedule.insert(expiry, cutoff);
    live.loanInterestNext = deferred;

    auto connection = game.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
    game.commitConnection(connection);
    auto authentication = game.prepareAuthentication(live.profile.registration.name, live.profile.registration.password);
    require(authentication.has_value(), "Cannot authenticate to the Remove User expiry board");
    game.commitAuthentication(*authentication);

    live.date = cutoff;
    live.worldNextUpdate = cutoff - 1;
    auto equal = game.prepareWorldUpdate();
    game.commitSecurity(equal);
    require(live.missionBoard->offers == std::vector{first, offer} &&
                live.worldSchedule->firstDeadline(expiry) == cutoff,
            "Remove User expiry retired the offer at exactly 30 days");

    live.date = cutoff + 1;
    live.worldNextUpdate = cutoff;
    const auto before = live;
    auto admission = game.prepareMissionAdmission(offer.mission.id, content);
    require(admission.outcome() == MissionAdmissionOutcome::Accepted && live.sameWorld(before),
            "Preparing Remove User Accept failed or published before expiry");
    auto removal = game.prepareWorldUpdate();
    require(live.sameWorld(before), "Preparing Remove User expiry changed the board");
    game.commitSecurity(removal);
    require(live.missionBoard->offers == std::vector{first} && live.missionBoard->nextMissionId == nextId &&
                live.missions == before.missions && live.npcWorld == before.npcWorld &&
                live.account == before.account && live.worldSchedule->firstDeadline(expiry) == cutoff - 1 + 7 * day &&
                game.permitsRemote(RemoteOperation::ListMissions),
            "Remove User expiry changed an unrelated offer, queue, balance or board access");

    const auto retired = live;
    bool stale = false;
    try { game.commitMissionAdmission(admission); }
    catch (const std::logic_error &) { stale = true; }
    bool missing = false;
    try { (void)game.prepareMissionAdmission(offer.mission.id, content); }
    catch (const std::invalid_argument &) { missing = true; }
    require(stale && missing && live.sameWorld(retired),
            "A stale Accept changed the board after Remove User expiry");
    auto leave = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(leave);
    game.save(storage, content);
    auto saved = prepareSession(storage, content, live.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(live) && saved.state()->generation == live.generation,
            "Reopening lost the Remove User expiry or its successor");
}

void personMission(const fs::path &data, const fs::path &base, const fs::path &root, std::string_view mode) {
    phase = mode;
    const bool framing = mode.starts_with("--frame-");
    const bool restore = mode.ends_with("-restore");
    const bool recurrence = mode.ends_with("-recurrence");
    const bool customBank = mode == "--frame-bank-custom" || mode == "--frame-bank-custom-recurrence";
    const bool customPerson = mode == "--user-custom" || mode == "--frame-person";
    const bool badFactory = mode == "--frame-bad";
    const bool missingResidence = mode == "--frame-missing-residence";
    const auto caseName = std::string(mode.substr(2));
    Json config;
    if (!restore && !recurrence) std::ifstream(root / ((framing ? caseName : std::string("user")) + ".json")) >> config;
    const bool defaultPersonBirth = mode == "--frame-person-birth" || mode == "--user-birth";
    const bool birth = defaultPersonBirth || customPerson;
    const auto emptyMask = config.is_object() ? config.value("empty_mask", 0) : 0;
    IcuData icu(data);
    std::vector<fs::path> packs{base};
    if (restore) packs.push_back(root / "poison");
    if (customPerson) packs.push_back(root / "user-factory");
    if (customBank || badFactory)
        packs.push_back(root / (badFactory ? "frame-bad-factory" : "frame-bank-factory"));
    const auto content = ContentSet::load(packs, &icu);
    const bool restorePersonBirth = mode == "--frame-person-birth-restore" || mode == "--user-birth-restore";
    auto savedCase = caseName;
    if (restorePersonBirth) savedCase.resize(savedCase.size() - std::string_view("-restore").size());
    else if (restore) savedCase = framing ? "frame-bank-birth" : "user";
    if (recurrence) savedCase = customBank ? "frame-bank-custom" : "frame-bank-birth";
    const auto home = root / (savedCase + "-profiles");
    OnboardingProfiles profiles(home);
    SessionStorage storage(home);
    OnboardingProfile profile{{"Agent", "remove-generation-private"}, {3, true},
        OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)};
    Resources resources;
    resources.load(root / "resources", ResourceVariant::MacOS);
    if (restore || recurrence) {
        require(profiles.load("Agent", profile).succeeded(), "Missing saved person mission profile");
        const auto saved = storage.load(profile, content);
        require(bool(saved), "Missing saved Remove User assignments");
        auto opening = prepareSession(storage, content, profile, {}, {}, nullptr, resources.reader());
        require(opening.state()->sameWorld(saved->state) && opening.state()->missions.back().type == (framing ? 5u : 10u),
                "Reopening changed the person assignment or its schedule");
        if (restorePersonBirth) {
            Json observed;
            std::ifstream(root / (savedCase + "-observed.json")) >> observed;
            const auto reopened = wire(*opening.state(), content);
            const auto &expected = observed.at("after").at("mission_board").at("offers").front().at("mission");
            const auto &assignments = reopened.at("missions");
            require(std::ranges::find(assignments, expected) != assignments.end() &&
                        reopened.at("population") == observed.at("after").at("population"),
                    "Reopening lost the person assignment or its newborn");
        }
        if (recurrence) {
            GameSession game;
            game.publish(opening, content);
            emptyBankRecurrence(game, root);
        }
        return;
    }
    fs::create_directory(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create Remove User profile");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    auto captured = createSession(content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345));
    Test::addNpcTraceWorld(captured, 9);
    captured.missionBoard->offers.clear();
    for (auto &npc : captured.npcWorld->people) { npc.missions.clear(); npc.status = birth ? 1 : 0; }
    for (auto &person : captured.population->people) person.targetable = person.name != "Ada";
    if (missingResidence) {
        for (auto &person : captured.population->people) person.targetable = false;
        auto owner = std::ranges::find(captured.companyWorld->companies, "Fixture Company", &SessionCompany::name);
        require(owner != captured.companyWorld->companies.end(), "The framing fixture has no company");
        owner->mailboxTargetable = true;
        owner->publicHost.clear();
        auto mailbox = std::ranges::find(captured.actorWorld->mailboxes, owner->name, &SessionMailboxPerson::company);
        require(mailbox != captured.actorWorld->mailboxes.end(), "The framing fixture has no mailbox actor");
        mailbox->localHost.reset();
    }
    if (emptyMask != 0) for (auto &computer : captured.companyWorld->computers)
        if (computer.security.type & emptyMask) computer.running = false;
    if (mode == "--frame-shared-site") {
        const auto home = Test::npcTraceTarget;
        for (auto &person : captured.population->people) person.localHost = home;
        for (auto &computer : captured.companyWorld->computers)
            if ((computer.security.type & 2) && computer.address != home) computer.running = false;
    }
    captured.generation = 0;
    captured.gateway.definitionValue = 0;
    SessionComputer market{"128.185.0.8", "Fixture market", "Fixture Company", {0, 5, 9, {}}, 300, true, true, {}};
    market.records.append({{"Name", profile.registration.name}, {"Password", profile.registration.password}, {"Security", "5"}});
    captured.companyWorld->computers.push_back(std::move(market));
    captured.initializedWorld->roles.emplace(InitializedComputerRole::UplinkInternal, "128.185.0.8");
    std::ranges::find(captured.hosts, "128.185.0.8", &SessionHost::address)->targetable = false;
    const auto criminal = std::ranges::find(captured.companyWorld->computers, "criminal", &SessionComputer::address);
    criminal->records.append({{"Name", profile.registration.name}, {"Convictions", "None"}});
    captured.uplinkRating = 10;
    storage.save(captured, content);
    auto opening = prepareSession(storage, content, profile, {}, {}, nullptr, resources.reader());
    GameSession game;
    game.publish(opening, content);
    auto &state = *game.state();
    state.bootComplete = true;
    state.speed = 1;
    const auto due = state.date;
    const auto calendar = std::move(state.worldSchedule->events);
    state.worldSchedule = WorldSchedule{};
    state.worldSchedule->missionDueEnabled = false;
    state.worldSchedule->insert(WorldEventKind::MissionGeneration, due);
    state.loanInterestNext = due + 1000000;
    for (const auto kind : {WorldEventKind::SecurityReset, WorldEventKind::OfferExpiry, WorldEventKind::LoanInterest,
                            WorldEventKind::NpcMissionDispatch})
        state.worldSchedule->insert(kind, *state.loanInterestNext);
    for (const auto &event : calendar)
        if (event.kind == WorldEventKind::RecentHackCheck || event.kind == WorldEventKind::MembershipFee)
            state.worldSchedule->insert(event.kind, event.date);
    state.date = due + 1;
    state.worldNextUpdate = due - 1;
    state.randomSeed = config.at("seed").get<std::uint32_t>();

    if (missingResidence) {
        const auto owner = std::ranges::find(state.companyWorld->companies, "Fixture Company", &SessionCompany::name);
        const auto targetName = owner->mailbox;
        auto mailbox = std::ranges::find(state.actorWorld->mailboxes, owner->name, &SessionMailboxPerson::company);
        require(mailbox != state.actorWorld->mailboxes.end() && !mailbox->localHost,
                "The framing fixture needs a mailbox actor with unknown residence");
        phase = "framing residence control";
        mailbox->localHost = Test::npcTraceTarget;
        const auto known = game.prepareWorldUpdate();
        auto expected = known.state();
        require(expected.missionBoard->offers.size() == 1 &&
                    expected.missionBoard->offers.front().mission.frameUserCrime == FrameUserCrime::Financial &&
                    expected.missionBoard->offers.front().mission.data == targetName &&
                    expected.financial->banks.size() == state.financial->banks.size() + 1,
                "The control did not frame the mailbox and create a bank");

        auto expectedMailbox = std::ranges::find(expected.actorWorld->mailboxes, owner->name, &SessionMailboxPerson::company);
        expectedMailbox->localHost.reset();
        expected.missionBoard = state.missionBoard;
        mailbox->localHost.reset();
        phase = "framing without a residence";
        auto declined = game.prepareWorldUpdate();
        require(declined.state().sameWorld(expected), "Missing residence lost the framing draws, bank or recurrence");
        game.commitSecurity(declined);
        require(state.sameWorld(expected), "Declined framing attempt published the wrong world state");
        game.save(storage, content);
        auto reopened = prepareSession(storage, content, profile, {}, {}, nullptr, resources.reader());
        require(reopened.state()->sameWorld(expected), "Declined framing attempt changed on reopen");

        phase = "Remove User after the framing decline";
        game.publish(reopened, content);
        auto &resumed = *game.state();
        const auto next = resumed.worldSchedule->firstDeadline(WorldEventKind::MissionGeneration);
        require(next == due + 720 * 60, "The restored framing deadline changed");
        resumed.date = *next + 1;
        resumed.worldNextUpdate = *next - 1;
        const auto beforeRemoval = resumed;
        auto removal = game.prepareWorldUpdate();
        require(resumed.sameWorld(beforeRemoval), "The next mission published before commit");
        game.commitSecurity(removal);
        require(resumed.missionBoard->offers.size() == 1, "The restored deadline did not publish an offer");
        const auto &offer = resumed.missionBoard->offers.front();
        require(offer.mission.type == 10 && offer.mission.data == targetName &&
                    offer.mission.id == beforeRemoval.missionBoard->nextMissionId &&
                    offer.mission.links.empty() && offer.mission.codes.empty() &&
                    resumed.financial == beforeRemoval.financial && resumed.actorWorld == beforeRemoval.actorWorld &&
                    resumed.worldSchedule->firstDeadline(WorldEventKind::MissionGeneration) == *next + 720 * 60,
                "Remove User lost its target, changed the retained world or failed to recur");
        game.save(storage, content);
        auto outcome = prepareSession(storage, content, profile, {}, {}, nullptr, resources.reader());
        require(outcome.state()->sameWorld(resumed), "The Remove User offer changed on reopen");
        const Json observed{{"before", wire(beforeRemoval, content)}, {"after", wire(*outcome.state(), content)}};
        std::ofstream(root / (caseName + "-observed.json")) << observed.dump();
        return;
    }

    const auto before = state;
    if (badFactory) {
        bool failed = false;
        try { (void)game.prepareWorldUpdate(); }
        catch (const std::exception &error) {
            failed = std::string_view(error.what()).find("frame-factory-private") == std::string_view::npos;
        }
        require(failed && state.sameWorld(before), "Failed framing factory published a partial candidate");
        return;
    }
    auto prepared = game.prepareWorldUpdate();
    require(state.sameWorld(before), "Remove User preparation changed the live world");
    require(prepared.state().missionBoard->offers.size() == 1, "Remove User offer was not generated");
    const auto offer = prepared.state().missionBoard->offers.front();
    const auto &mission = offer.mission;
    require(mission.codes.empty() && mission.contactTerms.has_value(), "Person offer lost Contact terms or invented codes");
    if (framing) {
        require(mission.type == 5 && mission.frameUserCrime && !mission.links.empty() && mission.contactTerms->targetInformation,
                "Framing objective or Contact facts differ");
    } else {
        require(mission.type == 10 && mission.target.empty() && mission.links.empty() &&
                mission.contactTerms->securityInformation && !mission.contactTerms->targetInformation,
                "Removal objective or Contact facts differ");
    }
    const auto expected = prepared.state();
    ++state.age;
    bool rejected = false;
    try { game.commitSecurity(prepared); }
    catch (const std::exception &) { rejected = true; }
    --state.age;
    require(rejected && state.sameWorld(before), "Stale Remove User preparation published world facts");
    prepared = game.prepareWorldUpdate();
    game.commitSecurity(prepared);
    require(state.sameWorld(expected), "Remove User publication lost world facts");
    require(state.population->people.size() == before.population->people.size() + (birth ? 1 : 0),
            "Remove User birth did not follow the eligible pool");
    require(state.worldSchedule->events.front().date == due + 720 * 60, "Remove User recurrence changed");
    Json actors = Json::array();
    for (const auto &reference : before.actorWorld->order) {
        const auto facts = *before.actorFacts(reference);
        const auto *person = std::get_if<PersonActor>(&reference);
        actors.push_back({{"name", facts.name}, {"local", facts.localHost.value_or("")},
                          {"eligible", person && before.findPerson(person->person)->targetable && facts.status == 0}});
    }
    Json observed{{"before", wire(before,content)}, {"after", wire(state,content)}, {"actors", std::move(actors)}};
    if (defaultPersonBirth) {
        auto input = before;
        input.randomSeed = config.at("birth_seed").get<std::uint32_t>();
        const auto reader = resources.reader();
        const CompanyWorldSource source{[&] { return loadSessionMask(reader, profile.gateway.defcon); },
                                        [&](std::string_view path) { return reader.read(path); }};
        const auto isolated = preparePersonCreation(content, input, source, PersonKind::Ordinary);
        observed["birth"] = wire(isolated.state, content);
    }
    std::ofstream(root / (caseName + "-observed.json")) << observed.dump();
    const auto runNpcAttempt = [&](GameSession &session) {
        if (birth) return;
        auto &world = *session.state();
        auto npcMission = mission;
        npcMission.id = world.missionBoard->nextMissionId++;
        world.npcWorld->people.front().missions.push_back(npcMission);
        const auto person = world.population->people.front().name;
        world.worldSchedule->insert(WorldEventKind::NpcMissionAttempt, world.date, person);
        world.date += 1;
        world.worldNextUpdate = world.date - 2;
        const auto beforeAttempt = world;
        auto attempt = session.prepareWorldUpdate();
        session.commitSecurity(attempt);
        auto expectedAttempt = beforeAttempt;
        expectedAttempt.npcWorld->people.front().missions.clear();
        expectedAttempt.worldSchedule->detachDue(world.date);
        expectedAttempt.worldNextUpdate = world.worldNextUpdate;
        require(world.sameWorld(expectedAttempt), "The NPC attempt did more than consume the Remove User head");
    };
    if (!framing) {
        game.save(storage, content);
        const auto checkpoint = state;
        if (mode == "--user") {
            const auto deniedHome = root / (caseName + "-denied-profiles");
            fs::copy(home, deniedHome, fs::copy_options::recursive);
            verifyGeneratedRemoveUserRankGate(content, resources.reader(), SessionStorage(deniedHome), checkpoint);
            const auto npcHome = root / (caseName + "-npc-profiles");
            fs::copy(home, npcHome, fs::copy_options::recursive);
            verifyGeneratedRemoveUserNpc(content, resources.reader(), SessionStorage(npcHome), checkpoint);
            const auto expiryHome = root / (caseName + "-expiry-profiles");
            fs::copy(home, expiryHome, fs::copy_options::recursive);
            verifyGeneratedRemoveUserExpiry(content, resources.reader(), SessionStorage(expiryHome), checkpoint);
        }
        auto contactHome = home;
        contactHome += "-saved-contact";
        fs::copy(home, contactHome, fs::copy_options::recursive);
        const auto admitSaved = [&](const SessionStorage &branchStorage, bool negotiate) {
            auto reopened = prepareSession(branchStorage, content, profile, {}, {}, nullptr, resources.reader());
            require(reopened.state()->sameWorld(checkpoint) && reopened.state()->generation == checkpoint.generation,
                    "Remove User board changed on reopen");
            GameSession branch;
            branch.publish(reopened, content);
            auto &live = *branch.state();
            auto connection = branch.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
            branch.commitConnection(connection);
            auto authentication = branch.prepareAuthentication(profile.registration.name, profile.registration.password);
            require(bool(authentication), "Cannot authenticate to reopened Internal Services");
            branch.commitAuthentication(*authentication);
            const auto beforeAdmission = live;
            if (negotiate) {
                auto chat = branch.prepareMissionContact(mission.id, content);
                require(chat.outcome() == MissionContactOutcome::Eligible && live.sameWorld(beforeAdmission),
                        "Saved Remove User Contact eligibility changed the world");
                branch.commitMissionContact(chat);
                const auto beforeAgreement = live;
                auto agreement = branch.prepareMissionContactQuestion(MissionContactQuestion::Agree);
                require(agreement.outcome() == MissionContactOutcome::Agreed && live.sameWorld(beforeAgreement),
                        "Saved Remove User agreement published early");
                branch.commitMissionContact(agreement);
            } else {
                auto admission = branch.prepareMissionAdmission(mission.id, content);
                require(admission.outcome() == MissionAdmissionOutcome::Accepted && live.sameWorld(beforeAdmission),
                        "Saved Remove User admission published early");
                branch.commitMissionAdmission(admission);
            }
            require(live.missions.size() == beforeAdmission.missions.size() + 1 &&
                    live.missions.back() == mission && live.missionBoard->offers.empty() &&
                    live.links == beforeAdmission.links && live.codes == beforeAdmission.codes &&
                    live.account.balance == beforeAdmission.account.balance,
                    "Saved Remove User assignment changed its identity, terms or grants");
            auto leaveBranch = branch.prepareConnection({"127.0.0.1"}, false, content);
            branch.commitConnection(leaveBranch);
            branch.save(branchStorage, content);
            auto restored = prepareSession(branchStorage, content, profile, {}, {}, nullptr, resources.reader());
            require(restored.state()->sameWorld(live) && restored.state()->generation == live.generation &&
                    restored.state()->missions.back() == mission,
                    "Saved Remove User assignment changed on reload");
        };
        admitSaved(storage, false);
        admitSaved(SessionStorage(contactHome), true);
        return;
    }
    auto route = game.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
    game.commitConnection(route);
    auto login = game.prepareAuthentication(profile.registration.name, profile.registration.password);
    require(bool(login), "Cannot authenticate to Internal Services");
    game.commitAuthentication(*login);
    const auto links = state.links;
    const auto codes = state.codes;
    auto admission = game.prepareMissionAdmission(mission.id, content);
    require(admission.outcome() == MissionAdmissionOutcome::Accepted, "Automatic Remove User admission failed");
    game.commitMissionAdmission(admission);
    auto expectedLinks = links;
    for (const auto &address : mission.links)
        if (std::ranges::find(expectedLinks, address) == expectedLinks.end()) expectedLinks.insert(expectedLinks.begin(), address);
    require(state.missions.back() == mission && state.links == expectedLinks && state.codes == codes,
            "Person offer admission lost the captured grants or changed the objective");
    auto contact = offer;
    contact.mission.id = state.missionBoard->nextMissionId++;
    contact.acceptRating = -1;
    state.missionBoard->offers.push_back(contact);
    auto chat = game.prepareMissionContact(contact.mission.id, content);
    require(chat.outcome() == MissionContactOutcome::Eligible, "Remove User Contact eligibility failed");
    game.commitMissionContact(chat);
    auto agreement = game.prepareMissionContactQuestion(MissionContactQuestion::Agree);
    require(agreement.outcome() == MissionContactOutcome::Agreed, "Remove User Contact agreement failed");
    game.commitMissionContact(agreement);
    require(state.missions.back() == contact.mission && state.missionBoard->offers.empty() &&
            state.links == expectedLinks && state.codes == codes, "Contact lost the captured person or grants");
    auto leave = game.prepareConnection({"127.0.0.1"},false,content);
    game.commitConnection(leave);
    runNpcAttempt(game);
    game.save(storage, content);
}
} // namespace
int main(int argc,char **argv){
    try{if(argc<4||argc>5)return 2;if(argc==4)matrix(argv[1],argv[2],argv[3]);
        else if(std::string_view(argv[4]).starts_with("--user") || std::string_view(argv[4]).starts_with("--frame-"))
            personMission(argv[1],argv[2],argv[3],argv[4]);
        else live(argv[1],argv[2],argv[3],argv[4]);return 0;}
    catch(const std::exception &error){std::cerr<<phase<<": "<<error.what()<<'\n';return 1;}
}
