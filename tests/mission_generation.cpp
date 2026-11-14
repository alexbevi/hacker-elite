// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_generation.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "company_world_fixture.h"
#include <algorithm>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected generation rejection");
}
SessionState world(const ContentSet &content, const OnboardingProfile &profile) {
    const Image mask{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)};
    auto state = createSession(content, profile, mask, SessionRandom(12345));
    Test::addCompanyWorld(state);
    auto company = state.companyWorld->companies[0];
    company.name = "Another Company"; company.mailbox = "jobs@Another"; company.publicHost = "10.20.30.42";
    state.companyWorld->companies.push_back(company);
    for (unsigned i = 0; i < 2; ++i) {
        auto computer = state.companyWorld->computers[i];
        computer.address = i ? "10.20.30.43" : "10.20.30.42";
        computer.name = i ? "Another Internal" : "Another Public";
        computer.company = company.name;
        auto host = *state.findHost(i ? Test::companyInternal : Test::companyPublic);
        host.address = computer.address;
        host.name.arguments["company"] = company.name;
        host.owner.arguments["company"] = company.name;
        state.hosts.push_back(std::move(host));
        state.companyWorld->computers.push_back(std::move(computer));
    }
    for (auto &host : state.hosts) if (host.files && state.findComputer(host.address)) host.files = FileBank(0);
    state.generation = 1;
    state.validate(content);
    return state;
}
Json summary(const SessionState &state, const ContentSet &content) {
    Json offers = Json::array(), banks = Json::array();
    for (const auto &offer : state.missionBoard->offers) {
        const auto &m = offer.mission;
        offers.push_back({{"id", m.id}, {"target", m.target}, {"title", m.data}, {"contact", m.contact},
            {"payment", m.payment}, {"difficulty", m.difficulty}, {"minimum", offer.minimumRating},
            {"accept", offer.acceptRating}, {"date", offer.date},
            {"description", formatSessionText(content, "en", m.description)}});
        require(formatSessionText(content, "en", m.details).find(m.data) != std::string::npos,
                "Assigned details lost generated filename");
        require(formatSessionText(content, "en", offer.publicDetails).find(std::to_string(m.payment)) != std::string::npos,
                "Public terms lost generated payment");
    }
    for (const auto &computer : state.companyWorld->computers) if (computer.security.type == 2) {
        const auto &bank = *state.findHost(computer.address)->files;
        Json files = Json::array();
        for (std::size_t i = 0; i < bank.entries().size(); ++i) {
            const auto *file = bank.at(static_cast<std::int32_t>(i));
            require(file && file->data.type == 1 && file->data.encrypted == 0 &&
                        file->data.compressed == 0 && file->data.version == 1 && file->data.softwareType == 0,
                    "Generated Data is missing or not executable by delivered copier/mail");
            files.push_back({{"id", file->id}, {"title", file->data.title}, {"size", file->data.size},
                {"start", bank.memoryIndex(static_cast<std::int32_t>(i))}});
        }
        banks.push_back({{"address", computer.address}, {"capacity", bank.memory().size()}, {"files", files}});
    }
    return {{"seed", state.randomSeed}, {"next", state.missionBoard->nextMissionId},
        {"offers", offers}, {"banks", banks}};
}
void run(const fs::path &dataFile, const fs::path &base, const fs::path &root) {
    IcuData data(dataFile);
    const auto content = ContentSet::load({base}, &data);
    OnboardingProfile profile{{"Agent", "generation-private-key"}, {3, true},
        OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)};
    const auto home = root / "profiles";
    fs::create_directory(home);
    const OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create profile");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    const auto initial = world(content, profile);
    for (const auto seed : {1u, 12345u, UINT32_MAX, 0xabcdef01u, 314159u}) {
        auto input = initial; input.randomSeed = seed;
        const auto before = encodeSessionRecord(input, content);
        const auto generated = prepareInitialMissionOffers(content, input);
        require(encodeSessionRecord(input, content) == before, "Generation mutated its input");
        auto saved = generated;
        const auto bytes = encodeSessionRecord(saved, content);
        require(encodeSessionRecord(decodeSessionRecord(bytes, profile, content), content) == bytes,
                "Generated file/offer facts changed on record reload");
        std::cout << Json{{"input", seed}, {"date", input.date}, {"result", summary(generated, content)}} << '\n';
    }
    auto unknown = initial; unknown.companyWorld.reset();
    // Hosts may remain known independently of canonical company facts.
    const auto unchanged = prepareInitialMissionOffers(content, unknown);
    require(encodeSessionRecord(unchanged, content) == encodeSessionRecord(unknown, content),
            "Unknown world generated guessed targets or consumed RNG");
    auto unavailable = initial;
    for (auto &computer : unavailable.companyWorld->computers) computer.running = false;
    require(prepareInitialMissionOffers(content, unavailable).missionBoard->offers.empty(),
            "Unavailable population manufactured a job");
    auto open = initial;
    open.randomSeed = 12345;
    const auto openJobs = prepareInitialMissionOffers(content, open);
    auto privateWorld = open;
    for (auto &computer : privateWorld.companyWorld->computers)
        if (computer.security.type == 2) computer.externallyOpen = false;
    const auto privateJobs = prepareInitialMissionOffers(content, privateWorld);
    require(!openJobs.missionBoard->offers.empty() && privateJobs.missionBoard == openJobs.missionBoard &&
                privateJobs.randomSeed == openJobs.randomSeed,
            "Generator filtered private targets despite supported company relay admission");
    const auto custom = ContentSet::load({base, root / "custom"}, &data);
    const auto altered = prepareInitialMissionOffers(custom, initial);
    require(altered.missionBoard->offers.size() == 1 && altered.missionBoard->offers[0].mission.payment == 777 &&
                altered.missionBoard->offers[0].minimumRating == 0 &&
                altered.missionBoard->offers[0].mission.data == "Lua-owned-brief" &&
                altered.findHost("10.20.30.43")->files->at(0)->data.size == 3 &&
                altered.findHost("10.20.30.43")->files->memory().size() == 8,
            "Custom generation fell back or separated the file from its offer");
    auto exhausted = initial;
    exhausted.missionBoard->nextMissionId = std::uint64_t(UINT32_MAX) + 1;
    const auto exhaustedBefore = encodeSessionRecord(exhausted, custom);
    rejects([&] { (void)prepareInitialMissionOffers(custom, exhausted); });
    require(encodeSessionRecord(exhausted, custom) == exhaustedBefore,
            "Exhausted mission IDs left file/capacity/RNG changes");
    auto full = initial;
    auto &fullBank = *std::ranges::find(full.hosts, std::string("10.20.30.43"), &SessionHost::address)->files;
    fullBank = FileBank(8);
    for (unsigned i = 0; i < FileBank::maxFiles; ++i)
        require(fullBank.insert(FileData{"background-" + std::to_string(i), 1, 0}).has_value(),
                "Cannot fill target entry capacity");
    const auto fullBefore = encodeSessionRecord(full, custom);
    rejects([&] { (void)prepareInitialMissionOffers(custom, full); });
    require(encodeSessionRecord(full, custom) == fullBefore, "Full target left an orphan offer or consumed RNG");
    for (const auto name : {"late-error", "budget", "module-host", "bad-title", "bad-bank", "bad-target",
                           "bad-date", "bad-catalog", "bad-signature", "no-feature", "bad-move"}) {
        if (std::string_view(name) == "bad-signature") {
            rejects([&] { (void)ContentSet::load({base, root / name}, &data); });
            continue;
        }
        const auto changed = ContentSet::load({base, root / name}, &data);
        const auto before = encodeSessionRecord(initial, changed);
        rejects([&] { (void)prepareInitialMissionOffers(changed, initial); });
        require(encodeSessionRecord(initial, changed) == before, "Failed generation published files, IDs or RNG");
    }
    auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { (void)prepareInitialMissionOffers(content, initial, cancelled); });
    auto connected = initial;
    connected.connected = true; connected.route.push_back("10.20.30.41");
    rejects([&] { (void)prepareInitialMissionOffers(content, connected); });
    const SessionStorage storage(home);
    const auto factory = [&](ScriptCancellation) { auto created = initial; created.generation = 0; return created; };
    const auto failing = ContentSet::load({base, root / "late-error"}, &data);
    rejects([&] { (void)prepareSession(storage, failing, profile, factory); });
    require(!storage.load(profile, custom), "Failed new-world generation wrote a record");
    auto opening = prepareSession(storage, custom, profile, factory);
    require(opening.state()->missionBoard->offers.size() == 1 &&
                opening.state()->findHost("10.20.30.43")->files->at(0)->data.title == "Lua-owned-brief",
            "New-session preparation omitted generation");
    GameSession session;
    session.publish(opening, custom);
    auto restored = prepareSession(storage, failing, profile, {});
    require(restored.state()->missionBoard == session.state()->missionBoard &&
                restored.state()->randomSeed == session.state()->randomSeed &&
                *restored.state()->findHost("10.20.30.43")->files == *session.state()->findHost("10.20.30.43")->files,
            "Restore activated failing generation or changed generated state");
    auto empty = *session.state(); empty.missionBoard->offers.clear(); storage.save(empty, custom);
    auto emptyRestore = prepareSession(storage, failing, profile, {});
    require(emptyRestore.state()->missionBoard->offers.empty(), "Known-empty saved board was refilled");
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc != 4) return 2;
        run(argv[1], argv[2], argv[3]); return 0;
    } catch (const std::exception &error) { std::cerr << "Mission generation: " << error.what() << '\n'; return 1; }
}
