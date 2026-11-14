// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_contact_facts.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected Contact fact rejection");
}
void write(const fs::path &path, const std::vector<std::uint8_t> &bytes) {
    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    output.close(); require(!output.fail(), "Cannot write Contact expectations");
}
void run(const IcuData &data, const fs::path &base, const fs::path &root, bool resume) {
    const auto content = ContentSet::load({base}, &data);
    const OnboardingProfile profile{{"Agent", "contact-private-key"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    const auto selected = [&](const char *name) { return ContentSet::load({base, root / name}, &data); };
    const auto broken = selected("module-error");
    const SessionStorage storage(root / "profiles");
    if (resume) {
        const auto saved = storage.load(profile, broken);
        const auto expected = Detail::readFile(root / "expected", maxSessionRecordBytes);
        require(saved && saved->record == expected, "Saved Contact world changed before opening");
        auto opening = prepareSession(storage, broken, profile, {});
        require(encodeSessionRecord(*opening.state(), broken) == expected &&
                    storage.load(profile, broken)->record == expected,
                "Fresh opening reran a broken provider or rewrote known facts");
        std::cout << "Known custom Contact facts survived a fresh process/provider change without writes\n";
        return;
    }
    auto checkpoint = profile; checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(root / "profiles");
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Cannot create Contact profile");
    const Image mask{594,315,std::vector<std::uint8_t>(594*315*4,255)};
    auto initial = createSession(content, profile, mask, SessionRandom(12345));
    require(initial.playerConvictions == "None" && initial.missions.front().contactTerms &&
                *initial.missions.front().contactTerms == SessionMissionContact{},
            "New registered player/starter facts differ from native creation");
    initial.generation = 1;
    auto offered = initial.missions.front();
    offered.id = static_cast<std::uint32_t>(initial.missionBoard->nextMissionId++);
    offered.description = {"org.hackerelite.base:missions.generate", "org.hackerelite.base:missions.theft.description.rival", {}};
    offered.difficulty = 4; offered.payment = 2500; offered.contactTerms.reset();
    initial.missionBoard->offers.push_back({offered,initial.date,offered.description,1,1});
    initial.playerConvictions.reset(); initial.missions.front().contactTerms.reset();
    const auto before = encodeSessionRecord(initial, content);
    const auto prepared = prepareMissionContactFacts(content, initial);
    require(encodeSessionRecord(initial,content) == before && prepared.playerConvictions == "None" &&
                prepared.randomSeed == initial.randomSeed && prepared.date == initial.date &&
                prepared.missions.front().contactTerms->maximumPayment == 0,
            "Fact preparation changed its source, RNG, clock or starter terms");
    const auto &terms = *prepared.missionBoard->offers.front().mission.contactTerms;
    require(terms.maximumPayment == 2750 && terms.moneyReason && !terms.targetInformation && !terms.securityInformation &&
                formatSessionText(content,"en",*terms.moneyReason) == "The files contain sensitive data.",
            "Native single-file ceiling or optional information differs");
    auto restored = prepared; restored.playerConvictions.reset();
    restored.missions.front().contactTerms.reset(); restored.missionBoard->offers.front().mission.contactTerms.reset();
    require(encodeSessionRecord(restored,content) == before, "Fact production changed unrelated canonical state");
    const auto vectors = Json::parse(Detail::readFile(root / "vectors.json", 16384));
    for (const auto &row : vectors) {
        auto input = prepared;
        auto &mission = input.missionBoard->offers.front().mission;
        mission.payment = row.at("payment").get<std::int32_t>();
        mission.difficulty = row.at("difficulty").get<std::uint32_t>(); mission.contactTerms.reset();
        const auto result = prepareMissionContactFacts(content,input);
        const auto &contact = *result.missionBoard->offers.front().mission.contactTerms;
        require(contact.maximumPayment == row.at("maximum").get<std::int32_t>() &&
                    contact.moneyReason.has_value() == row.at("explanation").get<bool>() &&
                    !contact.targetInformation && !contact.securityInformation && result.randomSeed == input.randomSeed,
                "Independent signed ceiling/difficulty vector differs");
    }
    for (const auto difficulty : {4u, 5u}) {
        auto deletion = initial;
        auto &mission = deletion.missionBoard->offers.front().mission;
        mission.type = 2;
        mission.difficulty = difficulty;
        const auto facts = prepareMissionContactFacts(content, deletion);
        const auto &contact = *facts.missionBoard->offers.front().mission.contactTerms;
        require(contact.maximumPayment == 2750 && contact.moneyReason.has_value() == (difficulty > 4) &&
                    (!contact.moneyReason || formatSessionText(content, "en", *contact.moneyReason) ==
                        "The data will be well protected.") && !contact.targetInformation &&
                    !contact.securityInformation && facts.randomSeed == deletion.randomSeed,
                "Deletion Contact facts reused the theft threshold or explanation");
    }
    const auto custom = selected("custom");
    const auto changed = prepareMissionContactFacts(custom,initial);
    const auto &answer = *changed.missionBoard->offers.front().mission.contactTerms;
    require(changed.playerConvictions == "Accès\nTamper\r\n" && answer.maximumPayment == -17 &&
                formatSessionText(custom,"en",*answer.moneyReason) == "Budget 2500: original" &&
                formatSessionText(custom,"en",*answer.targetInformation) == "Target 128.185.0.8" &&
                formatSessionText(custom,"en",*answer.securityInformation).empty() &&
                changed.randomSeed == initial.randomSeed,
            "Custom terms/raw convictions/owned answers used a default or altered RNG");
    require(encodeSessionRecord(prepareMissionContactFacts(broken,changed),broken) == encodeSessionRecord(changed,broken),
            "Known facts activated a broken replacement");
    auto empty = changed; empty.playerConvictions = "";
    require(prepareMissionContactFacts(broken,empty).playerConvictions == "", "Known empty record was regenerated");
    const auto declined = prepareMissionContactFacts(selected("decline"),initial);
    require(declined.playerConvictions == "None" && !declined.missions.front().contactTerms &&
                !declined.missionBoard->offers.front().mission.contactTerms,
            "Unsupported facts silently used the default");
    for (const auto name : {"module-error","module-host","late-error","duplicate","missing","false-terms","overflow",
                           "absent-answer","duplicate-argument","foreign-text","bad-record","wrong-result","budget",
                           "stale-math","feature","signature","schema"}) {
        rejects([&] { (void)prepareMissionContactFacts(selected(name),initial); });
        require(encodeSessionRecord(initial,content) == before, "Failed fact production published partial state");
    }
    rejects([&] { (void)prepareMissionContactFacts(content,initial,std::make_shared<std::atomic_bool>(true)); });
    const auto factory = [&](ScriptCancellation) { auto value = initial; value.generation = 0; return value; };
    rejects([&] { (void)prepareSession(storage,broken,profile,factory); });
    require(!storage.load(profile,content), "Failed opening wrote partial facts");
    auto opening = prepareSession(storage,custom,profile,factory);
    GameSession session; (void)session.publish(opening,custom);
    const auto saved = storage.load(profile,custom);
    require(saved && saved->state.playerConvictions == changed.playerConvictions &&
                saved->state.missionBoard->offers.front().mission.contactTerms == answer,
            "New opening did not persist selected facts");
    write(root / "expected",saved->record);
    std::cout << "Default/custom Contact facts, numeric vectors, known/unknown, rollback and opening passed\n";
}
}
int main(int argc, char **argv) {
    if (argc != 5) return 2;
    try { const IcuData data{fs::path(argv[1])}; run(data,argv[2],argv[3],std::string_view(argv[4]) == "resume"); return 0; }
    catch (const std::exception &error) { std::cerr << "Contact facts: " << error.what() << '\n'; return 1; }
}
