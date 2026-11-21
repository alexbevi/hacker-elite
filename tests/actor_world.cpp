// SPDX-License-Identifier: GPL-3.0-or-later
#include "actor_world_fixture.h"
#include "financial_world_fixture.h"
#include "game/actor_world.h"
#include "game/game_session.h"
#include "game/npc_mission_dispatch.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "profiles/onboarding_profile.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <nlohmann/json.hpp>

using namespace HackerElite;
namespace {
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
auto files(const fs::path &home) {
    std::map<fs::path, std::vector<char>> result;
    for (const auto &entry : fs::recursive_directory_iterator(home)) if (entry.is_regular_file()) {
        std::ifstream file(entry.path(), std::ios::binary);
        result.emplace(entry.path().lexically_relative(home),
            std::vector<char>(std::istreambuf_iterator<char>(file), {}));
    }
    return result;
}
Json wire(const SessionState &state, const ContentSet &content) {
    auto saved = state;
    if (!saved.generation) saved.generation = 1;
    const auto bytes = encodeSessionRecord(saved, content);
    return Json::parse(bytes.begin() + 8, bytes.end() - 4).at("state");
}
SessionState world(const ContentSet &content) {
    OnboardingProfile profile{{"Agent", "actor-world-private-key"}, {3,true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addFinancialWorld(state); state.generation = 1;
    return state;
}
void run(const ContentSet &content, const fs::path &root) {
    Json cases; std::ifstream(root / "cases.json") >> cases;
    Json output = Json::array();
    for (const auto &test : cases) {
        auto state = world(content);
        // This opening fixture tests actor preparation without mission-generation resources.
        if (test.value("opening", false)) state.companyWorld->companies.front().type = 0;
        if (test.value("npc", false)) state = prepareNpcWorld(content, state);
        if (test.value("fixed", false)) {
            for (const auto name : {"Uplink", "Introversion Software", "OCP", "Steve Jackson Games"})
                state.companyWorld->companies.push_back({name, "internal@" + std::string(name) + ".net", "", 0, 0, 0, 0, false});
            state.companyWorld->companies.push_back({"Government", "internal@Government.net", "", 0, 0, 0, 0, false});
            state.companyWorld->computers[0].name = "OCP remote monitoring system";
            state.initializedWorld->roles[InitializedComputerRole::UplinkInternal] = Test::companyPublic;
        }
        if (test.value("known", false) || test.value("partial", false)) {
            Test::addActorWorld(state);
            if (test.value("partial", false)) state.actorWorld->mailboxes[0].status.reset();
        }
        if (test.value("no_company", false)) {
            state.companyWorld.reset(); state.financial.reset(); state.initializedWorld.reset();
        }
        if (test.value("no_population", false)) {
            state.population.reset(); state.financial.reset();
        }
        if (test.value("empty", false)) {
            state.companyWorld.emplace(); state.population.emplace(); state.financial.reset(); state.initializedWorld.reset();
        }
        if (test.value("limit", false)) {
            state.financial.reset(); state.population.emplace();
            while (state.companyWorld->companies.size() < 256) {
                const auto suffix = std::to_string(state.companyWorld->companies.size());
                state.companyWorld->companies.push_back({"Company " + suffix, "mailbox" + suffix, "", 0, 0, 0, 0, false});
            }
            for (PersonId id = 1; id <= 256; ++id)
                state.population->people.push_back({id, "Person " + std::to_string(id), Test::companyPublic,
                    Test::companyInternal, Test::companyPublic, 30, 0, 0, false, {}});
            state.population->nextPersonId = 257;
        }
        state.validate(content);
        const auto before = wire(state, content);
        auto cancellation = std::make_shared<std::atomic_bool>(test.value("cancelled", false));
        const auto home = root / "opening";
        std::optional<decltype(files(home))> originalFiles;
        Json actual;
        try {
            auto result = state;
            if (test.value("opening", false)) {
                auto fresh = state; fresh.generation = 0;
                fs::create_directories(home);
                auto profile = state.profile;
                profile.stage = OnboardingProfile::Stage::GatewaySelected;
                OnboardingProfiles profiles(home);
                require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
                    "Cannot create opening checkpoint");
                originalFiles = files(home);
                auto pending = prepareSession(SessionStorage(home), content, state.profile,
                    [&](ScriptCancellation) { return fresh; }, cancellation);
                result = *pending.state();
            } else {
                result = prepareActorWorld(content, state, cancellation);
                auto unrelated = result; unrelated.actorWorld = state.actorWorld;
                require(unrelated.sameWorld(state), "Actor preparation changed other world facts/RNG");
            }
            const auto after = wire(result, content);
            actual = after.contains("actor_world") ? after.at("actor_world") : Json(nullptr);
            auto saved = result; saved.generation = 1;
            const auto bytes = encodeSessionRecord(saved, content);
            require(decodeSessionRecord(bytes, state.profile, content).sameWorld(saved), "Actor preparation did not survive a save");
            require(prepareActorWorld(content, result).sameWorld(result), "Repeated preparation changed known facts");
        } catch (const std::exception &error) {
            require(std::string_view(error.what()).find("actor-private-error") == std::string_view::npos,
                    "Private preparation failure escaped");
            actual = {{"error", true}};
        }
        if (originalFiles) require(files(home) == *originalFiles, "Opening actor preparation changed profile files");
        require(wire(state, content) == before, "Preparation changed its borrowed input");
        output.push_back({{"before", before}, {"actual", actual}});
    }
    std::cout << output.dump() << '\n';
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        require(argc == 4 || argc == 5, "Expected DATA BASE ROOT [REPLACEMENT]");
        const IcuData data{fs::path(argv[1])}; std::vector<fs::path> packs{fs::path(argv[2])};
        if (argc == 5) packs.emplace_back(argv[4]);
        const auto content = ContentSet::load(packs, &data); run(content, fs::path(argv[3])); return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
