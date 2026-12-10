// SPDX-License-Identifier: GPL-3.0-or-later
#include "financial_world_fixture.h"
#include "game/mission_generation.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

using namespace HackerElite;
namespace {
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
Json wire(const SessionState &state, const ContentSet &content) {
    const auto bytes = encodeSessionRecord(state, content);
    return Json::parse(bytes.begin() + 8, bytes.end() - 4).at("state");
}
SessionState world(const ContentSet &content) {
    OnboardingProfile profile{{"Agent", "investigation-private-key"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addFinancialWorld(state);
    state.missionBoard = SessionMissionBoard{2, {}};
    state.generation = 1;
    return state;
}
void run(const ContentSet &content, const fs::path &root) {
    Json cases; std::ifstream(root / "cases.json") >> cases;
    Json output = Json::array();
    for (const auto &test : cases) {
        auto state = world(content);
        const bool player = test.value("player", true), initial = test.value("initial", false);
        if (test.value("alias", false)) state.population->people[0].name = "Agent";
        if (test.value("long_receiver", false)) state.population->people[1].name = std::string(64, 'x');
        if (test.value("long_hacker", false)) state.population->people[0].name = std::string(64, 'h');
        MoneyTransferInvestigation request{{Test::companyInternal, 50}, {Test::companyInternal, 3}, test.value("amount", 500)};
        if (test.value("same", false)) request.destination = request.source;
        if (test.value("current", false)) request.source = {state.account.bank, std::int32_t(state.account.number)};
        if (test.value("cross", false)) request.destination = {state.account.bank, std::int32_t(state.account.number)};
        if (test.value("renamed", false) || test.value("shadow", false)) {
            auto &computer = *std::ranges::find(state.companyWorld->computers,request.source.bank,&SessionComputer::address);
            const auto key = std::to_string(request.source.number);
            const auto *record = computer.records.first("Account Number",key);
            require(record && computer.records.setField(record->id,"Name","Stored owner"),"Cannot rename source credentials");
            if (test.value("shadow",false)) computer.records.insertSorted({{"Name","0 metadata"},{"Account Number",key}},"Name");
        }
        if (test.value("duplicate", false)) {
            auto previous = MissionGeneration(content).playerMoneyTransferred(state, request);
            state = std::move(previous.state);
        }
        if (test.value("full", false)) {
            while (state.missionBoard->offers.size() < 256) {
                auto mission = state.missions.front();
                mission.id = state.missionBoard->nextMissionId++;
                state.missionBoard->offers.push_back({mission, state.date, mission.description, 0, 0});
            }
        }
        if (test.value("exhausted", false)) state.missionBoard->nextMissionId = std::uint64_t(UINT32_MAX) + 1;
        if (test.value("missing", false)) request.source.number = -123456;
        if (test.value("missing_destination", false)) request.destination.bank = "missing";
        if (test.value("unknown_world", false)) {
            state.financial.reset(); state.companyWorld.reset(); state.initializedWorld.reset();
        }
        state.randomSeed = test.at("seed").get<std::uint32_t>();
        state.validate(content);
        const auto before = wire(state, content);
        auto cancellation = std::make_shared<std::atomic_bool>(test.value("cancelled", false));
        MissionGeneration rule(content, cancellation);
        std::optional<TraceAdmissionCandidate> generated;
        Json actual;
        try {
            generated = player ? rule.playerMoneyTransferred(state, request, initial)
                : rule.npcMoneyTransferred(state, request, test.value("unknown_hacker", false) ? 999 : 7, initial);
        } catch (const std::exception &error) {
            require(std::string_view(error.what()).find("private-factory-error") == std::string_view::npos,
                    "Private script failure escaped");
            require(!rule.checkActive(), "Failed factory retained a callable owner");
            actual = {{"error", true}};
        }
        if (generated) {
            const auto &after = generated->state;
            auto other = after;
            other.missionBoard = state.missionBoard;
            other.randomSeed = state.randomSeed;
            require(other.sameWorld(state), "Factory changed money, logs, credentials, counters, grants, queue or clock");
            require(!generated->result.reported && generated->result.randomSeed == after.randomSeed,
                    "Factory reported a computer breach or an unrelated RNG state");
            const auto afterWire = wire(after, content);
            Json offer = nullptr, rendered = nullptr;
            if (generated->result.mission) {
                const auto &offers = after.missionBoard->offers;
                const auto found = std::ranges::find(offers, generated->result.mission,
                    [](const auto &value) { return value.mission.id; });
                require(found != offers.end(), "Factory result has no pending offer");
                for (const auto &item : afterWire["mission_board"]["offers"])
                    if (item["mission"]["id"] == generated->result.mission) offer = item;
                const auto &m = found->mission;
                rendered = {{"description", formatSessionText(content, "en", m.description)},
                    {"public", formatSessionText(content, "en", found->publicDetails)},
                    {"details", formatSessionText(content, "en", m.details)},
                    {"employer", formatSessionText(content, "en", m.employer)}};
                const auto bytes = encodeSessionRecord(after, content);
                require(decodeSessionRecord(bytes, state.profile, content).sameWorld(after),
                        "Saved factory result lost captured facts");
            }
            actual = {{"outcome", int(generated->result.outcome)}, {"seed", std::get<std::uint32_t>(after.randomSeed.value())},
                {"next", after.missionBoard->nextMissionId}, {"offer", offer}, {"text", rendered}};
        }
        require(wire(state, content) == before, "Factory changed its borrowed input");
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
        const IcuData data{fs::path(argv[1])};
        std::vector<fs::path> packs{fs::path(argv[2])};
        if (argc == 5) packs.emplace_back(argv[4]);
        const auto content = ContentSet::load(packs, &data);
        run(content, fs::path(argv[3])); return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
