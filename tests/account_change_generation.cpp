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

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) {
    if (!value) throw std::runtime_error(why);
}
SessionState world(const ContentSet &content) {
    OnboardingProfile profile{{"Agent", "generation-private-password"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
        SessionRandom(12345));
    state.account.number = 50;
    state.codes.clear();
    Test::addFinancialWorld(state);
    auto mainframe = state.companyWorld->computers[1];
    mainframe.address = "10.20.30.43";
    mainframe.name = "Captured Mainframe";
    mainframe.security.type = 4;
    mainframe.records = Test::accountRecords({{"admin", "mainframe-private", 1}});
    mainframe.highSecurity = std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, 10},
                                                                 {SecurityChallengeKind::Voice, 10}};
    auto host = *state.findHost(Test::companyInternal);
    host.address = mainframe.address;
    state.companyWorld->computers.push_back(std::move(mainframe));
    state.hosts.push_back(std::move(host));
    state.generation = 1;
    state.validate(content);
    return state;
}
Json summary(const SessionState &state, const ContentSet &content) {
    Json offers = Json::array();
    for (const auto &offer : state.missionBoard->offers) {
        const auto &m = offer.mission;
        if (m.type == 8) continue;
        require(m.type == 7 && m.accountChange && !m.financialQuery && !m.recordChange && m.contactTerms &&
            m.contactTerms->moneyReason && m.contactTerms->targetInformation && m.contactTerms->securityInformation &&
            m.data.empty() && m.displayFile.empty() && m.codes.empty() &&
            m.links == std::vector<std::string>{m.target}, "Generated account-change objective or terms lost");
        const auto &a = *m.accountChange;
        const auto text = [&](const SessionText &value) { return formatSessionText(content, "en", value); };
        offers.push_back({{"id", m.id}, {"source", a.source.bank}, {"from", a.source.number},
            {"destination", a.destination.bank}, {"to", a.destination.number}, {"amount", a.amount},
            {"source_balance", a.sourceBalance}, {"destination_balance", a.destinationBalance},
            {"difficulty", m.difficulty}, {"payment", m.payment}, {"minimum", offer.minimumRating},
            {"accept", offer.acceptRating}, {"date", offer.date}, {"maximum", m.contactTerms->maximumPayment},
            {"description", text(m.description)}, {"public", text(offer.publicDetails)}, {"details", text(m.details)},
            {"employer", text(m.employer)}, {"contact", m.contact}, {"money", text(*m.contactTerms->moneyReason)},
            {"target_info", text(*m.contactTerms->targetInformation)}, {"security", text(*m.contactTerms->securityInformation)}});
    }
    return {{"seed", state.randomSeed}, {"next", state.missionBoard->nextMissionId}, {"offers", offers}};
}
void run(const fs::path &dataPath, const fs::path &base, const fs::path &root) {
    IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    const auto original = world(content);
    Json cases;
    std::ifstream(root / "cases.json") >> cases;
    for (const auto &test : cases) {
        auto state = original;
        state.randomSeed = test.at("seed").get<std::uint32_t>();
        state.uplinkRating = 10;
        auto entries = state.financial->banks[0].accounts.entries();
        for (std::size_t i = 0; i < entries.size(); ++i)
            std::get<OwnedFinancialAccount>(entries[i].value).balance = test.at("balances")[i].get<std::int32_t>();
        if (test.value("extra_bank", false)) {
            auto &computer = state.companyWorld->computers[0];
            computer.security.type = 8;
            computer.name = "Second bank";
            computer.records = {};
            for (const auto number : {"11", "88"})
                computer.records.append({{"Name", number}, {"Password", "private-extra"},
                    {"Security", "3"}, {"Account Number", number}});
            FinancialBank bank(99);
            bank.insert({11, OwnedFinancialAccount{9, 123456, 7, {}}});
            bank.insert({88, OwnedFinancialAccount{7, 98765, -9, {}}});
            state.financial->banks.push_back({computer.address, std::move(bank)});
            state.financial->people[0].accounts.push_back({computer.address, 88});
            state.financial->people[1].accounts.push_back({computer.address, 11});
        }
        if (test.value("no_accounts", false)) {
            entries.clear();
            state.financial->people.clear();
            state.companyWorld->computers[1].records = {};
        }
        state.financial->banks[0].accounts = FinancialBank::restore(std::move(entries), 999);
        if (test.value("alias", false)) state.population->people[0].name = "Agent";
        if (test.value("lower", false)) state.population->people[0].name = "agent";
        if (test.value("player_bank", false))
            std::ranges::find(state.hosts, state.account.bank, &SessionHost::address)->targetable = true;
        if (test.value("offline", false)) state.companyWorld->computers[1].running = false;
        if (test.value("protected", false))
            std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address)->targetable = false;
        if (test.value("closed", false)) state.companyWorld->computers[1].externallyOpen = false;
        if (test.value("phase", "") == "unknown") state.financial.reset();
        if (test.value("phase", "") == "empty") state.financial.emplace();
        state.validate(content);
        const auto before = encodeSessionRecord(state, content);
        std::optional<SessionState> result;
        try {
            result = MissionGeneration(content).generate(state, !test.at("live").get<bool>());
        } catch (const std::exception &) {
            require(test.value("no_accounts", false) && encodeSessionRecord(state, content) == before,
                "Unexpected failure or partial generation publication");
            std::cout << Json{{"date", state.date}, {"result", {{"error", true}}}} << '\n';
            continue;
        }
        require(encodeSessionRecord(state, content) == before, "Generation changed its caller");
        auto normalized = *result;
        normalized.randomSeed = state.randomSeed;
        normalized.missionBoard = state.missionBoard;
        require(normalized.sameWorld(state), "Account-change generation mutated non-offer world facts");
        const auto saved = encodeSessionRecord(*result, content);
        require(encodeSessionRecord(decodeSessionRecord(saved, state.profile, content), content) == saved,
            "Generated account-change offers changed on restore");
        std::cout << Json{{"date", state.date}, {"result", summary(*result, content)}} << '\n';
    }
    const auto custom = ContentSet::load({base, root / "custom"}, &data);
    const auto changed = MissionGeneration(custom).generate(original, true);
    require(changed.missionBoard->offers.size() == 1 && changed.financial == original.financial &&
        changed.account == original.account && changed.randomSeed != original.randomSeed,
        "Custom factory changed money or failed to publish");
    const auto &m = changed.missionBoard->offers.front().mission;
    require(m.accountChange == AccountChangeObjective{{Test::companyInternal, 50}, {Test::companyInternal, 6},
        -17, -200, INT32_MIN} && m.payment == 777 && m.contactTerms->maximumPayment == 888 &&
        formatSessionText(custom, "en", *m.contactTerms->targetInformation) == "Selected source" &&
        MissionGeneration(custom).nextDeadline(original.date) == original.date + 123,
        "Custom account-change objective, terms or cadence fell back");
    const auto saved = encodeSessionRecord(changed, custom);
    require(encodeSessionRecord(decodeSessionRecord(saved, original.profile, custom), custom) == saved,
        "Custom objective did not persist");
    for (const auto name : {"module", "late", "source", "destination", "range", "bank", "date", "terms", "legacy", "cadence"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        const auto before = encodeSessionRecord(original, selected);
        MissionGeneration owner(selected);
        bool rejected = false;
        try {
            if (std::string_view(name) == "cadence") (void)owner.nextDeadline(original.date);
            else (void)owner.generate(original, true);
        } catch (const std::exception &e) {
            require(std::string_view(e.what()).find("generation-private-marker") == std::string_view::npos,
                "Generation failure disclosed script text");
            rejected = true;
        }
        require(rejected && !owner.checkActive() && encodeSessionRecord(original, selected) == before,
            "Invalid factory leaked effects or retained an active owner");
    }
}
}
int main(int argc, char **argv) {
    try {
        if (argc != 4) throw std::runtime_error("Expected data, base and fixtures");
        run(argv[1], argv[2], argv[3]);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
