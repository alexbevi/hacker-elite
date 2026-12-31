// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "player_financial_fixture.h"
#include "game/bank_robbery_admission.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void run(const ContentSet &content, const fs::path &root) {
    OnboardingProfile profile{{"Agent", "admission-private-marker"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto base = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addFinancialWorld(base); base.generation = 1;
    base.loanInterestNext = base.date + 1000; base.worldSchedule = WorldSchedule{};
    base.worldSchedule->insertPack(*base.loanInterestNext, Test::basePackEvent("loan-interest"));
    base.financial->playerAccounts = std::vector{FinancialAccountReference{base.account.bank, std::int32_t(base.account.number)}};
    Json cases; std::ifstream(root / "cases.json") >> cases; Json output = Json::array();
    for (const auto &test : cases) {
        auto state = base;
        if (test.value("extra_player", false)) Test::addPlayerFinancialAccounts(state);
        const BankTransferAccountKey current{state.account.bank, std::to_string(state.account.number)};
        BankTransferSubmission request{test.value("source_player", false) ? current : BankTransferAccountKey{Test::companyInternal, "50"},
            test.value("destination_player", true) ? current : BankTransferAccountKey{Test::companyInternal, "3"}, test.value("amount", 1000)};
        if (test.value("extra_player", false)) request.destination = {Test::companyInternal, "-17"};
        if (test.value("padded_source", false)) request.source.account.insert(0, "0");
        if (test.value("padded_destination", false)) request.destination.account.insert(0, "0");
        if (test.contains("source_bank")) request.source.bank = test.at("source_bank").get<std::string>();
        if (test.contains("source_account")) request.source.account = test.at("source_account").get<std::string>();
        if (test.contains("destination_bank")) request.destination.bank = test.at("destination_bank").get<std::string>();
        if (test.contains("destination_account")) request.destination.account = test.at("destination_account").get<std::string>();
        SessionActorReference actor = test.value("player", true) ? SessionActorReference(PlayerActor{}) : SessionActorReference(PersonActor{7});
        if (test.value("same_name", false)) state.population->people[0].name = profile.registration.name;
        if (test.value("invalid_actor", false)) actor = PersonActor{1234};
        if (test.value("unknown_links", false)) state.financial->playerAccounts.reset();
        if (test.value("unknown_world", false)) state.financial.reset();
        if (test.value("unknown_queue", false)) state.worldSchedule.reset();
        if (test.value("full_queue", false)) {
            auto &schedule = *state.worldSchedule;
            schedule.selectInsertion(content);
            while (schedule.events.size() < 256)
                queueBankRobberyAttempt(schedule, state.date + 100, {request, state.date});
        }
        if (test.contains("now")) state.date = test.at("now").get<std::uint32_t>();
        state.validate(content);
        const auto before = encodeSessionRecord(state, content); const auto beforeRequest = request;
        Json links = nullptr;
        if (state.financial && state.financial->playerAccounts) {
            links = Json::array();
            for (const auto &link : *state.financial->playerAccounts)
                links.push_back(link.bank + " " + std::to_string(link.number));
        }
        Json facts{{"source", {request.source.bank, request.source.account}},
            {"destination", {request.destination.bank, request.destination.account}}, {"links", links},
            {"player", std::holds_alternative<PlayerActor>(actor)}, {"now", state.date},
            {"queue", state.worldSchedule.has_value()}};
        const auto token = std::make_shared<std::atomic_bool>(test.value("cancelled", false));
        Json result;
        try {
            auto value = prepareBankRobberyAdmission(content, state, actor, request, token);
            auto after = state; if (value) after.worldSchedule = *value;
            auto unrelated = after; unrelated.worldSchedule = state.worldSchedule;
            require(unrelated.sameWorld(state), "Admission changed money, logs, ratings, actors, clock or RNG");
            result = {{"outcome", value.has_value() ? "scheduled" : "declined"}};
            if (value.has_value()) {
                const auto sequence = state.worldSchedule->nextSequence;
                const auto event = std::ranges::find(after.worldSchedule->events, sequence, &WorldEvent::sequence);
                require(event != after.worldSchedule->events.end(), "Admission lost its event identity");
                const auto captured = bankRobberyEventData(*event);
                require(captured && captured->transfer == request && captured->attemptDate == state.date,
                    "Admission lost captured keys, signed amount or attempt date");
                auto expected = state; queueBankRobberyAttempt(*expected.worldSchedule, event->date, {request, state.date});
                require(expected.sameWorld(after), "Admission changed another queue entry or its identity");
                result["date"] = event->date;
            } else require(after.sameWorld(state), "Declined admission changed state");
            const auto wire = encodeSessionRecord(after, content);
            require(decodeSessionRecord(wire, state.profile, content).sameWorld(after), "Admission did not survive its codec");
        } catch (const ScriptError &error) {
            require(std::string_view(error.what()).find("admission-private") == std::string_view::npos, "Private failure escaped");
            result = {{"outcome", "error"}, {"failure", int(error.reason)}};
        } catch (const std::exception &error) {
            require(std::string_view(error.what()).find("admission-private") == std::string_view::npos, "Private failure escaped");
            result = {{"outcome", "error"}};
        }
        require(encodeSessionRecord(state, content) == before && request == beforeRequest, "Admission mutated its captured input");
        output.push_back({{"facts", facts}, {"result", result}});
    }
    std::ofstream(root / "observed.json") << output;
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
        run(ContentSet::load(packs, &data), fs::path(argv[3])); return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
