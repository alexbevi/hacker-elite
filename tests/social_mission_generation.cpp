// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_generation.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "company_world_fixture.h"
#include "generated_record_offer_fixture.h"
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
    throw std::runtime_error("Expected social-security generation rejection: " + std::string(context));
}
SessionState world(const ContentSet &content, const Json &records, bool role = true, bool known = true) {
    const OnboardingProfile profile{{"Agent", "social-security-generation-key"}, {3,true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addCompanyWorld(state);
    auto &computer = state.companyWorld->computers[1];
    computer.name = "Lua Social Store é";
    computer.records = {};
    computer.addAccount({"admin","code",1});
    state.population.emplace();
    if (known) state.socialSecurity.emplace();
    if (known && role) state.socialSecurity->host = computer.address;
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
                m.contactTerms->targetInformation && m.contactTerms->securityInformation.has_value() &&
                m.data.empty() && m.displayFile.empty() && m.links == std::vector<std::string>{m.target} &&
                !m.details.arguments.contains("target_file"), "Social-security offer lost typed terms/objective/link");
        const auto &objective = *m.recordChange;
        offers.push_back({{"id",m.id},{"payment",m.payment},{"maximum",m.contactTerms->maximumPayment},
            {"difficulty",m.difficulty},{"minimum",offer.minimumRating},{"accept",offer.acceptRating},{"date",offer.date},
            {"record",objective.record},{"field",objective.field},{"first",objective.firstFragment},{"second",objective.secondFragment},
            {"contact",m.contact},{"target",m.target},{"employer",formatSessionText(content,"en",m.employer)},
            {"description",formatSessionText(content,"en",m.description)},
            {"details",formatSessionText(content,"en",m.details)},
            {"public",formatSessionText(content,"en",offer.publicDetails)},
            {"money",formatSessionText(content,"en",*m.contactTerms->moneyReason)},
            {"target_info",formatSessionText(content,"en",*m.contactTerms->targetInformation)},
            {"security",formatSessionText(content,"en",*m.contactTerms->securityInformation)}});
    }
    return {{"seed",std::get<std::uint32_t>(state.randomSeed.value())},{"next",state.missionBoard->nextMissionId},{"offers",offers}};
}
void verifyExpiry(const ContentSet &content, SessionState checkpoint, const fs::path &root) {
    const auto home = root / "generated-social-expiry";
    fs::create_directory(home);
    auto registration = checkpoint.profile;
    registration.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(registration).succeeded() && profiles.complete(registration).succeeded(),
            "Cannot create generated Social Security expiry profile");

    checkpoint.generation = 0;
    checkpoint.bootComplete = true;
    checkpoint.speed = 1;
    checkpoint.worldNextUpdate = checkpoint.date - 1;
    checkpoint.loanInterestNext = checkpoint.date + 100000;
    checkpoint.worldSchedule.emplace();
    checkpoint.worldSchedule->missionDueEnabled = false;
    for (const auto kind : {WorldEventKind::MissionGeneration, WorldEventKind::LoanInterest,
                           WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset})
        checkpoint.worldSchedule->insert(kind, *checkpoint.loanInterestNext);

    const SessionStorage storage(home);
    storage.save(checkpoint, content);
    GameSession game;
    auto opening = prepareSession(storage, content, checkpoint.profile, {});
    game.publish(opening, content);
    require(game.state()->missionBoard == checkpoint.missionBoard,
            "The generated Social Security offer changed after reopening");
    Test::GeneratedRecordOffer::verifyExpiry(game, content, storage);
}

void run(const fs::path &dataPath, const fs::path &base, const fs::path &root) {
    IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    Json cases; std::ifstream(root / "cases.json") >> cases;
    for (const auto &test : cases) {
        auto input = world(content, test.at("records"), test.value("role",true),test.value("known",true));
        input.randomSeed = test.at("seed").get<std::uint32_t>();
        input.uplinkRating = test.at("rank").get<std::uint32_t>();
        Test::prepareHighRankRecordOfferTargets(input);
        const bool live = test.at("live").get<bool>();
        const auto before = encodeSessionRecord(input,content);
        const auto generated = live ? MissionGeneration(content).generate(input) : prepareInitialMissionOffers(content,input);
        require(encodeSessionRecord(input,content) == before && generated.companyWorld == input.companyWorld &&
                generated.population == input.population && generated.socialSecurity == input.socialSecurity && generated.hosts.size() == input.hosts.size() &&
                generated.gateway.files == input.gateway.files && generated.account == input.account,
                "Social-security generation changed records, people, banks, balance or its caller");
        for (std::size_t i=0; i<input.hosts.size(); ++i)
            require(input.hosts[i].files == generated.hosts[i].files, "Social-security generation mutated a file bank");
        const auto record = encodeSessionRecord(generated,content);
        require(encodeSessionRecord(decodeSessionRecord(record,input.profile,content),content) == record,
                "Generated social-security offer changed across codec round trip");
        std::cout << Json{{"date",input.date},{"result",summary(generated,content)}} << '\n';
        if (test.value("verify_expiry", false))
            verifyExpiry(content, generated, root);
    }
    const auto initial = world(content, Json::array({{{"Name","Zoë Person"},{"Personal Status","Employed"}}}));
    const auto custom = ContentSet::load({base,root/"custom"}, &data);
    require(MissionGeneration(custom).nextDeadline(initial.date)==initial.date+300,
            "Custom social cadence fell back to the default");
    auto changed = prepareInitialMissionOffers(custom,initial);
    require(changed.missionBoard->offers.size() == 1 && changed.randomSeed != initial.randomSeed &&
            changed.companyWorld == initial.companyWorld && changed.population == initial.population,
            "Custom social-security provider fell back or mutated canonical records");
    const auto &m = changed.missionBoard->offers.front().mission;
    require(m.payment == 777 && m.recordChange == SessionRecordChange{"Zoë Person","Personal Status","Lua status",""} &&
            m.contactTerms->maximumPayment == 999 && formatSessionText(custom,"en",*m.contactTerms->moneyReason) == "Lua terms" &&
            formatSessionText(custom,"en",m.details) == "Zoë Person, contact internal@Fixture Company.net.",
            "C++ replaced selected social-security data, terms or text");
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
        require(encodeSessionRecord(bounded,custom)==before, "Capacity failure left a partial social-security offer or RNG");
    }
    const auto cancellation = std::make_shared<std::atomic_bool>(true);
    rejects([&] { prepareInitialMissionOffers(content,initial,cancellation); });
    for (const auto &records : {Json::array({{{"Personal Status","Employed"}}}),
                               Json::array({{{"Name","Unknown Person"},{"Personal Status","Employed"}}})}) {
        auto input=world(content,records);
        input.uplinkRating=3;
        input.population->people.clear();
        const auto before=encodeSessionRecord(input,content);
        rejects([&] { prepareInitialMissionOffers(content,input); },"missing Name/person");
        require(encodeSessionRecord(input,content)==before, "Missing Name/person left partial default social-security work");
    }
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try { if (argc != 4) return 2; run(argv[1],argv[2],argv[3]); return 0; }
    catch (const std::exception &e) { std::cerr << "Social-security generation: " << e.what() << '\n'; return 1; }
}
