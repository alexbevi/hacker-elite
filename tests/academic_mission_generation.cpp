// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "game/mission_generation.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "company_world_fixture.h"
#include "software_market_world_fixture.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation, std::string_view context = {}) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected academic generation rejection: " + std::string(context));
}
SessionState world(const ContentSet &content, const Json &records, bool role = true) {
    const OnboardingProfile profile{{"Agent", "academic-generation-key"}, {3,true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addCompanyWorld(state);
    auto &computer = state.companyWorld->computers[1];
    computer.name = "Lua Academy é";
    computer.records = {};
    computer.addAccount({"admin","code",1});
    state.population.emplace();
    if (role) state.population->academicHost = computer.address;
    for (const auto &entry : records) {
        const auto fields = entry.get<RecordFields>();
        computer.records.append(fields);
        const auto name = fields.find("Name");
        if (name == fields.end() || name->second == "Agent" || std::ranges::any_of(state.population->people,
                [&](const auto &p) { return p.name == name->second; })) continue;
        state.population->people.push_back({state.population->nextPersonId++, name->second,
            Test::companyPublic,Test::companyInternal,Test::companyPublic,30,0,0,true,{}});
    }
    state.generation = 1;
    state.validate(content);
    return state;
}
Json summary(const SessionState &state, const ContentSet &content) {
    Json offers = Json::array();
    for (const auto &offer : state.missionBoard->offers) {
        const auto &m = offer.mission;
        if (state.uplinkRating == 10 && m.type == 8) continue;
        require(m.type == 4 && m.recordChange && m.contactTerms && m.contactTerms->moneyReason &&
                m.contactTerms->targetInformation && !m.contactTerms->securityInformation &&
                m.data.empty() && m.displayFile.empty() && m.links == std::vector<std::string>{m.target} &&
                !m.details.arguments.contains("target_file"), "Academic offer lost typed terms/objective/link");
        const auto &objective = *m.recordChange;
        offers.push_back({{"id",m.id},{"payment",m.payment},{"maximum",m.contactTerms->maximumPayment},
            {"difficulty",m.difficulty},{"minimum",offer.minimumRating},{"accept",offer.acceptRating},{"date",offer.date},
            {"record",objective.record},{"field",objective.field},{"first",objective.firstFragment},{"second",objective.secondFragment},
            {"contact",m.contact},{"target",m.target},{"employer",formatSessionText(content,"en",m.employer)},
            {"description",formatSessionText(content,"en",m.description)},
            {"details",formatSessionText(content,"en",m.details)},
            {"public",formatSessionText(content,"en",offer.publicDetails)},
            {"money",formatSessionText(content,"en",*m.contactTerms->moneyReason)},
            {"target_info",formatSessionText(content,"en",*m.contactTerms->targetInformation)}});
    }
    return {{"seed",std::get<std::uint32_t>(state.randomSeed.value())},{"next",state.missionBoard->nextMissionId},{"offers",offers}};
}
void authenticateToBoard(GameSession &game, const ContentSet &content, const OnboardingProfile &profile) {
    auto connection = game.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
    game.commitConnection(connection);
    auto login = game.prepareAuthentication(profile.registration.name, profile.registration.password);
    require(login.has_value(), "Cannot authenticate to the restored academic offer board");
    game.commitAuthentication(*login);
}

void admitScheduledOffer(const ContentSet &content, SessionState checkpoint, const fs::path &root) {
    const auto offer = checkpoint.missionBoard->offers.front();
    const auto &mission = offer.mission;
    require(offer.minimumRating == 3 && offer.acceptRating == 4 && mission.recordChange,
            "Scheduled offer lacks the expected academic objective and separate rank thresholds");
    checkpoint.initializedWorld.emplace();
    Test::addUplinkInternalServices(checkpoint);
    const auto profile = checkpoint.profile;
    auto registration = profile;
    registration.stage = OnboardingProfile::Stage::GatewaySelected;
    for (const bool contact : {false, true}) {
        const auto home = root / (contact ? "scheduled-academic-contact" : "scheduled-academic-accept");
        fs::create_directory(home);
        const OnboardingProfiles profiles(home);
        require(profiles.create(registration).succeeded() && profiles.complete(registration).succeeded(),
                "Cannot create generated academic admission profile");
        const SessionStorage storage(home);
        auto input = checkpoint;
        input.generation = 0;
        input.uplinkRating = contact ? 3 : 4;
        storage.save(input, content);

        GameSession game;
        auto opening = prepareSession(storage, content, profile, {});
        game.publish(opening, content);
        authenticateToBoard(game, content, profile);

        const auto &live = *game.state();
        require(live.missionBoard == checkpoint.missionBoard && game.missionOfferVisible(mission.id),
                "The generated academic offer changed or was hidden after reopening");
        const auto before = live;
        auto admission = game.prepareMissionAdmission(mission.id, content);
        require(live.sameWorld(before) &&
                    admission.outcome() == (contact ? MissionAdmissionOutcome::InsufficientRating :
                                                       MissionAdmissionOutcome::Accepted),
                "Academic automatic admission used the wrong rank or published before commit");
        game.commitMissionAdmission(admission);
        if (contact) {
            require(live.sameWorld(before), "Refusing automatic admission changed the academic offer");
            auto conversation = game.prepareMissionContact(mission.id, content);
            require(conversation.outcome() == MissionContactOutcome::Eligible,
                    "Contact did not open at the academic viewing threshold");
            game.commitMissionContact(conversation);
            auto agreement = game.prepareMissionContactQuestion(MissionContactQuestion::Agree);
            require(agreement.outcome() == MissionContactOutcome::Agreed && live.sameWorld(before),
                    "Academic Contact changed the offer before agreement was committed");
            game.commitMissionContact(agreement);
        }

        auto assignments = before.missions;
        assignments.push_back(mission);
        require(live.missions == assignments && live.missionBoard->offers.empty() &&
                    live.missionBoard->nextMissionId == before.missionBoard->nextMissionId &&
                    live.account == before.account && live.companyWorld == before.companyWorld &&
                    live.worldSchedule == before.worldSchedule && live.randomSeed == before.randomSeed,
                "Academic admission changed terms, balance, records or the scheduled continuation");
        auto leave = game.prepareConnection({"127.0.0.1"}, false, content);
        game.commitConnection(leave);
        game.save(storage, content);
        const auto restored = prepareSession(storage, content, profile, {});
        require(restored.state()->sameWorld(live) && restored.state()->generation == live.generation,
                "The generated academic assignment changed on reopen");
    }
}

void expireScheduledOffer(GameSession &game, const ContentSet &content, const SessionStorage &storage) {
    constexpr std::uint32_t day = 86400;
    constexpr std::uint32_t week = 7 * day;
    auto &checkpoint = *game.state();
    checkpoint.initializedWorld.emplace();
    Test::addUplinkInternalServices(checkpoint);
    const auto profile = checkpoint.profile;

    auto &board = *checkpoint.missionBoard;
    const auto offer = board.offers.front();
    auto first = offer;
    first.mission.id = static_cast<std::uint32_t>(board.nextMissionId++);
    // The first row is exempt from expiry. Preserve the generated offer's date and put it second.
    board.offers.insert(board.offers.begin(), first);
    const auto cutoff = offer.date + 30 * day;
    checkpoint.uplinkRating = offer.acceptRating;
    checkpoint.date = cutoff;
    checkpoint.worldNextUpdate = cutoff - 1;
    checkpoint.loanInterestNext = cutoff + 2 * week;
    for (auto &event : checkpoint.worldSchedule->events)
        event.date = event.kind == WorldEventKind::OfferExpiry ? cutoff - 1 : *checkpoint.loanInterestNext;
    std::ranges::sort(checkpoint.worldSchedule->events, {}, [](const WorldEvent &event) {
        return std::pair{event.date, event.sequence};
    });
    game.save(storage, content);

    GameSession atCutoff;
    auto opening = prepareSession(storage, content, profile, {});
    atCutoff.publish(opening, content);
    auto sweep = atCutoff.prepareLiveWorldUpdate();
    atCutoff.commitSecurity(sweep);
    auto &afterCutoff = *atCutoff.state();
    require(afterCutoff.missionBoard->offers == std::vector{first, offer} &&
                afterCutoff.worldSchedule->firstDeadline(WorldEventKind::OfferExpiry) == cutoff - 1 + week,
            "The exact 30-day cutoff removed the academic offer or changed the expiry cadence");
    afterCutoff.date = cutoff + week;
    afterCutoff.worldNextUpdate = afterCutoff.date - 1;
    atCutoff.save(storage, content);

    GameSession later;
    auto next = prepareSession(storage, content, profile, {});
    later.publish(next, content);
    authenticateToBoard(later, content, profile);
    const auto &live = *later.state();
    const auto before = live;
    auto accept = later.prepareMissionAdmission(offer.mission.id, content);
    require(accept.outcome() == MissionAdmissionOutcome::Accepted && live.sameWorld(before),
            "The generated academic offer should remain admissible until the scheduled sweep");
    auto expiry = later.prepareLiveWorldUpdate();
    later.commitSecurity(expiry);
    require(live.missionBoard->offers == std::vector{first} &&
                live.missionBoard->nextMissionId == before.missionBoard->nextMissionId &&
                live.missions == before.missions && live.account == before.account &&
                live.companyWorld == before.companyWorld && live.randomSeed == before.randomSeed &&
                live.worldSchedule->firstDeadline(WorldEventKind::OfferExpiry) == cutoff - 1 + 2 * week,
            "The weekly sweep removed the wrong offer or changed unrelated academic state");
    const auto expired = live;
    bool stale = false;
    try {
        later.commitMissionAdmission(accept);
    } catch (const std::logic_error &) {
        stale = true;
    }
    require(stale && live.sameWorld(expired), "A prepared Accept revived the expired academic offer");

    auto leave = later.prepareConnection({"127.0.0.1"}, false, content);
    later.commitConnection(leave);
    later.save(storage, content);
    const auto reopened = prepareSession(storage, content, profile, {});
    require(reopened.state()->sameWorld(live) && reopened.state()->generation == live.generation,
            "The expired academic offer or its next sweep changed on reopen");
}

void scheduledAfterDecline(const ContentSet &content, const fs::path &root) {
    Json scenario;
    std::ifstream(root / "scheduled-case.json") >> scenario;
    auto initial = world(content, scenario.at("records"));
    initial.randomSeed = scenario.at("seed").get<std::uint32_t>();
    initial.uplinkRating = scenario.at("rank").get<std::uint32_t>();
    initial.generation = 0;
    initial.bootComplete = true;
    initial.speed = 1;
    const auto deadline = initial.date - 1;
    const auto later = initial.date + 100000;
    initial.worldNextUpdate = deadline;
    initial.loanInterestNext = later;
    initial.worldSchedule.emplace();
    initial.worldSchedule->missionDueEnabled = false;
    initial.worldSchedule->insert(WorldEventKind::MissionGeneration, deadline);
    initial.worldSchedule->insert(WorldEventKind::MissionGeneration, deadline);
    for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset})
        initial.worldSchedule->insert(kind, later);

    const auto home = root / "scheduled-academic";
    fs::create_directory(home);
    auto profile = initial.profile;
    profile.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
            "Cannot create scheduled academic profile");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    const SessionStorage storage(home);
    storage.save(initial, content);
    GameSession game;
    auto opening = prepareSession(storage, content, profile, {});
    game.publish(opening, content);
    const auto before = *game.state();
    auto expectedQueue = *before.worldSchedule;
    expectedQueue.events.erase(expectedQueue.events.begin(), expectedQueue.events.begin() + 2);
    for (int i = 0; i < 2; ++i) expectedQueue.insert(WorldEventKind::MissionGeneration, deadline + 43200);

    auto update = game.prepareLiveWorldUpdate();
    require(game.state()->sameWorld(before), "Academic batch published before commit");
    game.commitSecurity(update);
    const auto &after = *game.state();
    require(after.worldSchedule == expectedQueue && after.missionBoard->offers.size() == 1 &&
                after.companyWorld == before.companyWorld && after.missions == before.missions &&
                after.account == before.account,
            "Academic batch lost a successor or changed records, assignments or balance");
    game.save(storage, content);
    const auto reopened = prepareSession(storage, content, profile, {});
    require(reopened.state()->sameWorld(after), "Academic batch changed across reopening");
    std::cout << Json{{"scheduled", true}, {"date", after.date}, {"result", summary(*reopened.state(), content)}} << '\n';
    admitScheduledOffer(content, *reopened.state(), root);
    expireScheduledOffer(game, content, storage);
}

void run(const fs::path &dataPath, const fs::path &base, const fs::path &root) {
    IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    Json cases; std::ifstream(root / "cases.json") >> cases;
    for (const auto &test : cases) {
        auto input = world(content, test.at("records"), test.value("role",true));
        input.randomSeed = test.at("seed").get<std::uint32_t>();
        input.uplinkRating = test.at("rank").get<std::uint32_t>();
        Test::prepareHighRankRecordOfferTargets(input);
        const bool live = test.at("live").get<bool>();
        const auto before = encodeSessionRecord(input,content);
        const auto generated = live ? MissionGeneration(content).generate(input) : prepareInitialMissionOffers(content,input);
        require(encodeSessionRecord(input,content) == before && generated.companyWorld == input.companyWorld &&
                generated.population == input.population && generated.hosts.size() == input.hosts.size() &&
                generated.gateway.files == input.gateway.files && generated.account == input.account,
                "Academic generation changed records, people, banks, balance or its caller");
        for (std::size_t i=0; i<input.hosts.size(); ++i)
            require(input.hosts[i].files == generated.hosts[i].files, "Academic generation mutated a file bank");
        const auto record = encodeSessionRecord(generated,content);
        require(encodeSessionRecord(decodeSessionRecord(record,input.profile,content),content) == record,
                "Generated academic offer changed across codec round trip");
        std::cout << Json{{"date",input.date},{"result",summary(generated,content)}} << '\n';
    }
    scheduledAfterDecline(content, root);
    const auto initial = world(content, Json::array({{{"Name","Zoë Person"},{"University","None"},{"Other","None"}}}));
    const auto custom = ContentSet::load({base,root/"custom"}, &data);
    auto changed = prepareInitialMissionOffers(custom,initial);
    require(changed.missionBoard->offers.size() == 1 && changed.randomSeed != initial.randomSeed &&
            changed.companyWorld == initial.companyWorld && changed.population == initial.population,
            "Custom academic provider fell back or mutated canonical records");
    const auto &m = changed.missionBoard->offers.front().mission;
    require(m.payment == 777 && m.recordChange == SessionRecordChange{"Zoë Person","Other","Lua qualification",""} &&
            m.contactTerms->maximumPayment == 999 && formatSessionText(custom,"en",*m.contactTerms->moneyReason) == "Lua terms" &&
            formatSessionText(custom,"en",m.details) == "Zoë Person, contact internal@Fixture Company.net.",
            "C++ replaced selected academic data, terms or text");
    for (const auto name : {"module", "late", "duplicate", "foreign", "long-record", "bad-date", "bad-target",
                           "bad-index", "missing-field", "long-query", "bad-person", "overflow", "bad-catalog", "cadence-host"}) {
        const auto selected = ContentSet::load({base,root/name}, &data);
        const auto before = encodeSessionRecord(initial,selected);
        MissionGeneration owner(selected);
        if (std::string_view(name) == "cadence-host") rejects([&] { owner.nextDeadline(initial.date); },name);
        else rejects([&] { owner.generate(initial,true); },name);
        require(!owner.checkActive() && encodeSessionRecord(initial,selected) == before,
                "Failed record generation published state or retained its owner");
        rejects([&] { owner.nextDeadline(initial.date); });
    }
    rejects([&] { ContentSet::load({base,root/"old-feature"}, &data); });
    for (bool full : {false,true}) {
        auto bounded = initial;
        if (full) {
            auto offer = changed.missionBoard->offers.front();
            for (unsigned i=0; i<256; ++i) { offer.mission.id=i+2; bounded.missionBoard->offers.push_back(offer); }
            bounded.missionBoard->nextMissionId=258;
        } else bounded.missionBoard->nextMissionId=std::uint64_t(UINT32_MAX)+1;
        const auto before = encodeSessionRecord(bounded,custom);
        rejects([&] { prepareInitialMissionOffers(custom,bounded); });
        require(encodeSessionRecord(bounded,custom)==before, "Capacity failure left a partial academic offer or RNG");
    }
    const auto cancellation = std::make_shared<std::atomic_bool>(true);
    rejects([&] { prepareInitialMissionOffers(content,initial,cancellation); });
    for (const auto &records : {Json::array({{{"University","None"},{"Other","None"}}}),
                               Json::array({{{"Name","Unknown Person"},{"University","None"},{"Other","None"}}})}) {
        auto input=world(content,records);
        input.uplinkRating=3;
        input.population->people.clear();
        const auto before=encodeSessionRecord(input,content);
        rejects([&] { prepareInitialMissionOffers(content,input); },"missing Name/person");
        require(encodeSessionRecord(input,content)==before, "Missing Name/person left partial default academic work");
    }
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try { if (argc != 4) return 2; run(argv[1],argv[2],argv[3]); return 0; }
    catch (const std::exception &e) { std::cerr << "Academic generation: " << e.what() << '\n'; return 1; }
}
