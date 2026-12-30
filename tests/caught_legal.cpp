// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "administrator_world_fixture.h"
#include "game/caught_legal.h"
#include "game/game_session.h"
#include "game/schedule_policy.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
std::string stage;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
OnboardingProfile profile(const ContentSet &content) {
    return {{"Agent","caught-legal-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
}
SessionActorReference actor(std::string_view kind) {
    if (kind == "player") return PlayerActor{};
    if (kind == "mailbox") return MailboxActor{"Fixture Company"};
    return PersonActor{7};
}
SessionState fixture(const ContentSet &content) {
    auto state = createSession(content,profile(content),{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addAdministratorWorld(state);
    for (auto &company : state.companyWorld->companies) company.administrator = "";
    for (auto &computer : state.companyWorld->computers) if (computer.address == "criminal") computer.cypherDifficulty = 300;
    state.npcWorld->playerStatus = 17; state.npcWorld->people[0].status = -29;
    state.actorWorld->mailboxes[0].status = INT32_MAX;
    state.population->people[0].ratings.uplink = 0;
    state.gateway.instanceId = INT32_MIN;
    state.news.emplace(); state.bootComplete = true; state.speed = 1; state.generation = 1;
    state.worldSchedule.emplace(); state.loanInterestNext = state.date+20000;
    state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
    state.validate(content); return state;
}
void action(SessionState &state, std::int32_t value) {
    auto found = std::ranges::find(state.companyWorld->computers,Test::companyInternal,&SessionComputer::address);
    found->security.action = value;
}
Json observe(const ContentSet &content, const SessionState &before, const SessionState &after) {
    auto isolated = after; isolated.worldSchedule = before.worldSchedule;
    require(isolated.sameWorld(before), "Legal scheduling changed status, records, mail, news, money or RNG");
    for (const auto &old : before.worldSchedule->events) {
        const auto found = std::ranges::find(after.worldSchedule->events,old.sequence,&WorldEvent::sequence);
        require(found != after.worldSchedule->events.end() && *found == old, "Legal scheduling changed an existing queue entry");
    }
    Json result = Json::array();
    for (const auto &event : after.worldSchedule->events) {
        if (event.sequence < before.worldSchedule->nextSequence) continue;
        const auto &reason = event.legal ? event.legal->reason : event.seizure->reason;
        require(reason.behavior == caughtLegalTarget && std::get<std::string>(reason.arguments.at("computer")) == "Fixture Internal",
                "Legal reason lost its producer or captured raw computer name");
        const auto wrapped = event.legal ? event.legal->wrappedDate : event.seizure->wrappedDate;
        result.push_back({{"kind",worldEventKindName(Test::legacyFixtureEventKind(event))}, {"date",event.date}, {"sequence",event.sequence},
            {"name",event.legal ? event.legal->name : event.seizure->name}, {"reason",formatSessionText(content,"en",reason)},
            {"wrapped",wrapped ? Json(*wrapped) : Json(nullptr)},
            {"address",event.legal && event.legal->address ? Json(*event.legal->address) : Json(nullptr)},
            {"gateway",event.seizure ? Json(event.seizure->gatewayId) : Json(nullptr)}});
    }
    require(after.worldSchedule->nextSequence == before.worldSchedule->nextSequence+result.size(), "Legal request sequence allocation differs");
    return result;
}
void vectors(const ContentSet &content, const fs::path &root) {
    Json cases; std::ifstream(root/"cases.json") >> cases;
    stage = "legal fixture";
    const auto seed = fixture(content); Json output = Json::array();
    for (const auto &test : cases) {
        stage = "legal vector " + std::to_string(output.size());
        auto state = seed;
        action(state,test.value("action",24)); state.date = test.value("now",seed.date);
        if (test.value("unknown_gateway",false)) state.gateway.instanceId.reset();
        if (test.value("agent",false)) state.population->people[0].agent = SessionAgentFacts{"CapturedAlias"};
        if (test.value("full",false)) {
            while (state.worldSchedule->events.size()<255)
                state.worldSchedule->insertLegal(shootingEventName,state.date,{"Saved unrelated",state.messages.front().from,{},{}});
            state.worldSchedule->selectInsertion(content, worldQueuePolicy);
        }
        if (test.value("last_sequence",false)) state.worldSchedule->nextSequence = UINT64_MAX-1;
        const auto original = state;
        const auto token = std::make_shared<std::atomic_bool>(test.value("cancelled",false));
        const auto reference = test.value("missing_person",false) ? SessionActorReference(PersonActor{999}) : actor(test.value("actor","person"));
        try {
            const auto address = test.value("missing_computer",false) ? "Unresolved" : Test::companyInternal;
            auto after = prepareCaughtLegal(content,state,caughtLegalTarget,reference,address,token);
            const auto shown = observe(content,state,after);
            require(shown == observe(content,state,prepareCaughtLegal(content,state,caughtLegalTarget,reference,address,token)), "Repeated query retained a Lua VM");
            // Warning copies are owned even if their original event is queued.
            for (auto &event : after.worldSchedule->events) if (event.legal && event.legal->wrappedDate) {
                event.legal->name = "Mutated private warning copy"; break;
            }
            require(state.sameWorld(original) && state.generation==original.generation,"Private warning copy modified its input world");
            output.push_back(shown);
        } catch (const ScriptError &error) {
            require(std::string_view(error.what()).find("caught-legal-private-marker")==std::string_view::npos,"Private legal rule error escaped");
            output.push_back({{"error",true},{"failure",int(error.reason)}});
        } catch (const std::exception &error) {
            require(std::string_view(error.what()).find("caught-legal-private-marker")==std::string_view::npos,"Private legal rule error escaped");
            output.push_back({{"error",true}});
        }
        require(state.sameWorld(original) && state.generation==original.generation,"Failed legal scheduling changed its input world");
    }
    std::ofstream(root/"observed.json") << output.dump();
}
void pending(const ContentSet &content, const fs::path &root, bool restart) {
    const auto home = root/"pending"; SessionStorage storage(home); auto p = profile(content);
    if (!restart) {
        fs::create_directory(home); auto checkpoint = p; checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
        OnboardingProfiles profiles(home);
        require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),"Checkpoint setup failed");
        auto seed = fixture(content); seed.generation = 0; action(seed,24); storage.save(seed,content);
        auto opening = prepareSession(storage,content,p,{}); GameSession game; game.publish(opening,content);
        auto &state = *game.state(); auto deadline = state.date+20000;
        for (auto &event : state.worldSchedule->events) {
            event.date = deadline++;
            if (isLoanInterestEvent(event)) state.loanInterestNext = event.date;
        }
        auto captured = prepareCaughtLegal(content,state,caughtLegalTarget,PersonActor{7},Test::companyInternal);
        storage.save(captured,content); return;
    }
    const auto saved = storage.load(p,content); require(saved.has_value(),"Missing saved legal requests");
    auto opening = prepareSession(storage,content,p,{}); GameSession game; game.publish(opening,content);
    const auto start = game.state()->date;
    const auto run = [&](std::uint32_t date) {
        game.state()->date = date; game.state()->worldNextUpdate = 0;
        auto change = game.prepareWorldUpdate(); const auto expected = change.state(); game.commitSecurity(change);
        require(game.state()->sameWorld(expected),"Saved legal execution published incomplete world effects");
    };
    run(start+4*60);
    require(game.state()->actorFacts(PersonActor{7})->status==-29,"Warning ran at its exact strict deadline");
    run(start+4*60+1);
    require(game.state()->actorFacts(PersonActor{7})->status==-29 && game.state()->news->empty(),"NPC warning changed status or news");
    run(start+5*60+1);
    require(game.state()->actorFacts(PersonActor{7})->status==2 && game.state()->news->empty(),"Saved fast request did not shoot first");
    run(start+180*60+1);
    require(game.state()->actorFacts(PersonActor{7})->status==1 && game.state()->news->size()==1 &&
        game.state()->news->front().data2==Test::companyInternal,"Saved ordinary request omitted later arrest/news");
    require(std::ranges::none_of(game.state()->worldSchedule->events,[](const auto &event){return event.legal.has_value();}),"Consumed saved legal requests remained queued");
    game.save(storage,content);
    require(storage.load(p,content)->state.sameWorld(*game.state()),"Saved legal continuation lost its accepted result");
}
}
int main(int argc,char **argv) {
    try {
        require(argc>=4 && argc<=6,"Expected DATA BASE ROOT [REPLACEMENT] [restart]");
        const IcuData data{fs::path(argv[1])}; std::vector<fs::path> packs{fs::path(argv[2])};
        if (argc>=5) packs.emplace_back(argv[4]); const auto content = ContentSet::load(packs,&data);
        stage = argc==6 ? "saved continuation" : "legal vectors";
        if (argc==6) pending(content,argv[3],true);
        else { vectors(content,argv[3]); if (argc==4) pending(content,argv[3],false); }
        return 0;
    } catch (const std::exception &error) { std::cerr << stage << ": " << error.what() << '\n'; return 1; }
}
