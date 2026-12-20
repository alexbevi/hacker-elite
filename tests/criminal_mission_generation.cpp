// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "generated_record_offer_fixture.h"
#include "game/mission_generation.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected criminal-generation rejection");
}
SessionState world(const ContentSet &content, const Json &records, bool role = true, bool known = true) {
    const OnboardingProfile profile{{"Agent", "criminal-generation-key"},
                                    {3, true},
                                    OnboardingProfile::Stage::GatewayConnected,
                                    captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                               SessionRandom(12345));
    Test::addCompanyWorld(state);
    auto &computer = state.companyWorld->computers[1];
    computer.name = "Lua Criminal Store é";
    computer.records = {};
    computer.addAccount({"admin", "code", 1});
    state.population.emplace();
    if (known)
        state.criminal.emplace();
    if (known && role) {
        state.criminal->host = computer.address;
        computer.cypherDifficulty = 300;
    }
    for (const auto &entry : records) {
        const auto fields = entry.get<RecordFields>();
        computer.records.append(fields);
        const auto name = fields.find("Name");
        if (name == fields.end() || name->second == "Agent" ||
            std::ranges::any_of(state.population->people,
                                [&](const auto &p) { return p.name == name->second; }))
            continue;
        state.population->people.push_back({state.population->nextPersonId++,
                                            name->second,
                                            Test::companyPublic,
                                            Test::companyInternal,
                                            Test::companyPublic,
                                            30,
                                            0,
                                            0,
                                            true,
                                            {}});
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
                    m.data.empty() && m.displayFile.empty() &&
                    m.links == std::vector<std::string>{m.target} &&
                    !m.details.arguments.contains("target_file"),
                "Criminal offer lost typed terms/objective/link");
        const auto &objective = *m.recordChange;
        offers.push_back(
            {{"id", m.id},
             {"payment", m.payment},
             {"maximum", m.contactTerms->maximumPayment},
             {"difficulty", m.difficulty},
             {"minimum", offer.minimumRating},
             {"accept", offer.acceptRating},
             {"date", offer.date},
             {"record", objective.record},
             {"field", objective.field},
             {"first", objective.firstFragment},
             {"second", objective.secondFragment},
             {"contact", m.contact},
             {"target", m.target},
             {"employer", formatSessionText(content, "en", m.employer)},
             {"description", formatSessionText(content, "en", m.description)},
             {"details", formatSessionText(content, "en", m.details)},
             {"public", formatSessionText(content, "en", offer.publicDetails)},
             {"money", formatSessionText(content, "en", *m.contactTerms->moneyReason)},
             {"target_info", formatSessionText(content, "en", *m.contactTerms->targetInformation)},
             {"security", formatSessionText(content, "en", *m.contactTerms->securityInformation)}});
    }
    return {{"seed", std::get<std::uint32_t>(state.randomSeed.value())}, {"next", state.missionBoard->nextMissionId}, {"offers", offers}};
}
void run(const fs::path &dataPath, const fs::path &base, const fs::path &root) {
    IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    Json cases;
    std::ifstream(root / "cases.json") >> cases;
    for (const auto &test : cases) {
        auto input = world(content, test.at("records"), test.value("role", true), test.value("known", true));
        input.randomSeed = test.at("seed").get<std::uint32_t>();
        input.uplinkRating = test.at("rank").get<std::uint32_t>();
        Test::prepareHighRankRecordOfferTargets(input);
        const auto before = input;
        const auto generated = test.at("live").get<bool>() ? MissionGeneration(content).generate(input)
                                                           : prepareInitialMissionOffers(content, input);
        require(input.sameWorld(before) && generated.companyWorld == input.companyWorld &&
                    generated.population == input.population && generated.criminal == input.criminal &&
                    generated.gateway.files == input.gateway.files && generated.account == input.account,
                "Criminal generation changed records, people, role, balance or caller");
        for (std::size_t i = 0; i < input.hosts.size(); ++i)
            require(input.hosts[i].files == generated.hosts[i].files,
                    "Criminal generation changed file data");
        const auto record = encodeSessionRecord(generated, content);
        const auto reopened = decodeSessionRecord(record, input.profile, content);
        require(encodeSessionRecord(reopened, content) == record, "Criminal generation changed across save and reload");
        std::cout << Json{{"date", input.date}, {"result", summary(reopened, content)}} << '\n';
        if (test.value("verify_lifecycle", false)) {
            auto admission = reopened;
            require(admission.criminal && admission.criminal->host && !admission.playerCriminalHistory(),
                    "The admission fixture needs a canonical criminal bank without a Player record");
            const auto bank = std::ranges::find(admission.companyWorld->computers, *admission.criminal->host,
                                                &SessionComputer::address);
            require(bank != admission.companyWorld->computers.end(), "The canonical criminal bank is missing");
            bank->records.append({{"Name", admission.profile.registration.name}, {"Convictions", "None"}});
            Test::GeneratedRecordOffer::verifySavedAdmission(content, admission, root / "generated-criminal-admission");
            Test::GeneratedRecordOffer::verifySavedExpiry(content, generated, root / "generated-criminal-expiry");
        }
    }
    const auto input = world(content, Json::array({{{"Name", "Zoë Person"}, {"Convictions", "None"}}}));
    const auto custom = ContentSet::load({base, root / "custom"}, &data);
    require(MissionGeneration(custom).nextDeadline(input.date) == input.date + 300,
            "Custom cadence fell back");
    const auto changed = prepareInitialMissionOffers(custom, input);
    require(changed.missionBoard->offers.size() == 1 && changed.companyWorld == input.companyWorld &&
                changed.randomSeed != input.randomSeed,
            "Custom generator fell back or modified criminal bank");
    const auto &m = changed.missionBoard->offers.front().mission;
    require(m.payment == 777 &&
                m.recordChange == SessionRecordChange{"Zoë Person", "Convictions", "Lua charge", ""} &&
                m.contactTerms->maximumPayment == 999 &&
                formatSessionText(custom, "en", *m.contactTerms->moneyReason) == "Lua terms" &&
                formatSessionText(custom, "en", m.details) ==
                    "Zoë Person, contact internal@Fixture Company.net.",
            "C++ replaced selected criminal data/terms/text");
    const auto record = encodeSessionRecord(changed, custom);
    require(encodeSessionRecord(decodeSessionRecord(record, input.profile, custom), custom) == record,
            "Criminal offer changed in record round trip");
    for (const auto name : {"module", "late", "cadence-host"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        const auto before = encodeSessionRecord(input, selected);
        MissionGeneration owner(selected);
        if (std::string_view(name) == "cadence-host")
            rejects([&] { owner.nextDeadline(input.date); });
        else
            rejects([&] { owner.generate(input, true); });
        require(!owner.checkActive() && encodeSessionRecord(input, selected) == before,
                "Failed criminal generation leaked candidate/RNG or retained VM");
    }
    rejects([&] { ContentSet::load({base, root / "old-feature"}, &data); });
    for (const auto &records : {Json::array({{{"Convictions", "None"}}}),
                                Json::array({{{"Name", "Unknown Person"}, {"Convictions", "None"}}})}) {
        auto invalid = world(content, records);
        invalid.uplinkRating = 3;
        invalid.randomSeed = 1;
        invalid.population->people.clear();
        const auto before = invalid;
        rejects([&] { prepareInitialMissionOffers(content, invalid); });
        require(invalid.sameWorld(before), "Missing Name/person published partial criminal generation");
    }
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc != 4)
            return 2;
        run(argv[1], argv[2], argv[3]);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Criminal generation: " << e.what() << '\n';
        return 1;
    }
}
