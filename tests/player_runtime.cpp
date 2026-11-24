// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/player_runtime.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "seizure_state_fixture.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
std::optional<std::int32_t> optional(const Json &value) {
    return value.is_null() ? std::nullopt : std::optional(value.get<std::int32_t>());
}
Json number(std::optional<std::int32_t> value) { return value ? Json(*value) : Json(nullptr); }
Json query(const ContentSet &content, const ContentSet &storageContent, SessionState state, const Json &test) {
    if (test.value("terminal", false)) Test::addSeizureState(state);
    state.gateway.instanceId = optional(test.at("id"));
    state.gateway.proximity = optional(test.at("proximity"));
    state.gateway.definitionValue = optional(test.at("value"));
    state.progress.reset();
    if (!test.at("progress").is_null()) {
        const auto &p = test.at("progress");
        state.progress = SessionProgress{p.at(0).get<std::int32_t>(), p.at(1).get<std::int32_t>(), p.at(2).get<std::int32_t>()};
    }
    const auto before = encodeSessionRecord(state, storageContent);
    const auto token = std::make_shared<std::atomic_bool>(test.value("cancelled", false));
    unsigned reads = 0;
    GatewayValueSource source;
    if (!test.at("source").is_null()) source = [&](std::string_view key) {
        ++reads;
        require(reads == 1 && key == state.gateway.definition, "Definition source was reread or its raw key changed");
        if (test.value("source_error", false)) throw std::runtime_error("private-player-runtime-error");
        if (test.value("cancel_source", false)) token->store(true);
        return test.at("source").get<std::int32_t>();
    };
    Json result;
    try {
        const auto after = preparePlayerRuntime(content, state, test.at("new").get<bool>(), source, token);
        const auto firstReads = reads; reads = 0;
        const auto again = preparePlayerRuntime(content, state, test.at("new").get<bool>(), source, token);
        require(firstReads == reads && again.sameWorld(after), "Repeated query retained VM state or changed results");
        auto untouched = after;
        untouched.gateway.instanceId = state.gateway.instanceId;
        untouched.gateway.proximity = state.gateway.proximity;
        untouched.gateway.definitionValue = state.gateway.definitionValue;
        untouched.progress = state.progress;
        require(untouched.sameWorld(state) && after.generation == state.generation,
            "Preparation changed unrelated world, terminal, storage or RNG facts");
        result = {{"id", number(after.gateway.instanceId)}, {"proximity", number(after.gateway.proximity)},
            {"value", number(after.gateway.definitionValue)}, {"reads", reads}, {"progress", nullptr}};
        if (after.progress) result["progress"] = {after.progress->livesRuined, after.progress->systemsDestroyed, after.progress->legacySpecialMask()};
        require(!test.contains("failure"), "Expected script failure did not occur");
    } catch (const std::exception &error) {
        require(std::string_view(error.what()).find("private-player-runtime-error") == std::string_view::npos,
            "Private provider or source failure escaped");
        if (test.contains("failure")) {
            const auto *script = dynamic_cast<const ScriptError *>(&error);
            require(script && int(script->reason) == test.at("failure").get<int>(), "Lost typed script failure");
        }
        result = {{"error", true}, {"reads", reads}};
    }
    require(encodeSessionRecord(state, storageContent) == before, "Preparation or failure mutated the input");
    return result;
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
        const auto content = ContentSet::load(packs, &data);
        const auto baseline = ContentSet::load({fs::path(argv[2])}, &data);
        const OnboardingProfile profile{{"Agent", "player-runtime-private-key"}, {3, true},
            OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(baseline)};
        auto state = createSession(baseline, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
        state.generation = 1;
        Json cases; std::ifstream(fs::path(argv[3]) / "cases.json") >> cases;
        Json output = Json::array();
        for (const auto &test : cases) output.push_back(query(content, baseline, state, test));
        std::cout << output.dump() << '\n'; return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
