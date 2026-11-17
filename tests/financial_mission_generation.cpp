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
namespace fs = std::filesystem;
using Json = nlohmann::json;
std::string stage;
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("financial-generation-private-marker") ==
                    std::string_view::npos,
                "Financial generator disclosed private diagnostics");
        return;
    }
    throw std::runtime_error("Expected financial generation rejection");
}
SessionState world(const ContentSet &content) {
    OnboardingProfile profile{{"Agent", "financial-generation-private-key"},
                              {3, true},
                              OnboardingProfile::Stage::GatewayConnected,
                              captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                               SessionRandom(12345));
    state.account.number = 50;
    state.codes.clear();
    Test::addFinancialWorld(state);
    state.companyWorld->computers[1].name = "Lua Financial Store é";
    state.generation = 1;
    state.validate(content);
    return state;
}
SessionState configure(SessionState state, const Json &test) {
    state.randomSeed = test.at("seed").get<std::uint32_t>();
    state.uplinkRating = test.at("rank").get<std::uint32_t>();
    auto &npc = state.companyWorld->computers[1];
    if (test.value("offline", false))
        npc.running = false;
    if (test.value("protected", false) || test.value("player_only", false))
        std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address)->targetable = false;
    if (test.value("closed", false))
        npc.externallyOpen = false;
    if (test.value("government", false)) {
        state.companyWorld->companies.push_back({"Government", "", {}, 0, 0, 0, 0, false});
        npc.company = "Government";
    }
    if (test.value("player_only", false) || test.value("two_banks", false))
        std::ranges::find(state.hosts, state.account.bank, &SessionHost::address)->targetable = true;
    if (test.value("lower_owner", false))
        state.population->people[0].name = "agent";
    if (test.value("no_accounts", false)) {
        state.financial->banks[0].accounts = FinancialBank(999);
        npc.records = {};
        state.financial->people.clear();
    }
    if (test.value("phase", "") == "unknown")
        state.financial.reset();
    if (test.value("phase", "") == "empty")
        state.financial.emplace();
    return state;
}
Json summary(const SessionState &state, const ContentSet &content) {
    Json offers = Json::array();
    for (const auto &offer : state.missionBoard->offers) {
        const auto &m = offer.mission;
        require(m.type == 3 && m.financialQuery && !m.recordChange && m.contactTerms &&
                    m.contactTerms->moneyReason && m.contactTerms->targetInformation &&
                    !m.contactTerms->securityInformation && m.data.empty() && m.displayFile.empty() &&
                    m.links == std::vector<std::string>{m.target} &&
                    !m.details.arguments.contains("target_file"),
                "Financial offer lost its typed objective, Contact terms or link");
        const auto &query = *m.financialQuery;
        const auto account = state.financialAccount({m.target, query.account});
        require(account.has_value(), "Financial offer account missing");
        offers.push_back(
            {{"id", m.id},
             {"account", query.account},
             {"owner", account->owner},
             {"mode", query.mode == FinancialQueryMode::Balance ? "Balance" : "Loan"},
             {"difficulty", m.difficulty},
             {"payment", m.payment},
             {"minimum", offer.minimumRating},
             {"accept", offer.acceptRating},
             {"date", offer.date},
             {"maximum", m.contactTerms->maximumPayment},
             {"description", formatSessionText(content, "en", m.description)},
             {"public", formatSessionText(content, "en", offer.publicDetails)},
             {"details", formatSessionText(content, "en", m.details)},
             {"employer", formatSessionText(content, "en", m.employer)},
             {"target", m.target},
             {"contact", m.contact},
             {"money", formatSessionText(content, "en", *m.contactTerms->moneyReason)},
             {"target_info", formatSessionText(content, "en", *m.contactTerms->targetInformation)}});
    }
    return {{"seed", state.randomSeed}, {"next", state.missionBoard->nextMissionId}, {"offers", offers}};
}
void run(const fs::path &dataPath, const fs::path &base, const fs::path &root) {
    IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    const auto original = world(content);
    Json cases;
    std::ifstream(root / "cases.json") >> cases;
    for (std::size_t index = 0; index < cases.size(); ++index) {
        stage = "vector " + std::to_string(index);
        const auto &test = cases[index];
        auto state = configure(original, test);
        state.validate(content);
        const auto before = encodeSessionRecord(state, content);
        std::optional<SessionState> generated;
        try {
            generated = test.at("live").get<bool>() ? MissionGeneration(content).generate(state)
                                                    : prepareInitialMissionOffers(content, state);
        } catch (const std::exception &) {
            require(test.value("no_accounts", false) && encodeSessionRecord(state, content) == before,
                    "Unexpected failure or partial financial publication");
            std::cout << Json{{"date", state.date}, {"result", {{"error", true}}}} << '\n';
            continue;
        }
        require(encodeSessionRecord(state, content) == before, "Financial generator changed its caller");
        auto normalized = *generated;
        normalized.randomSeed = state.randomSeed;
        normalized.missionBoard = state.missionBoard;
        require(normalized.sameWorld(state),
                "Financial generation modified accounts, records, people, money, files or other world facts");
        const auto encoded = encodeSessionRecord(*generated, content);
        require(encodeSessionRecord(decodeSessionRecord(encoded, state.profile, content), content) == encoded,
                "Generated financial offers changed during save/load");
        std::cout << Json{{"date", state.date}, {"result", summary(*generated, content)}} << '\n';
    }
    stage = "custom";
    const auto custom = ContentSet::load({base, root / "custom"}, &data);
    auto input = original;
    const auto changed = prepareInitialMissionOffers(custom, input);
    require(changed.missionBoard->offers.size() == 1, "Custom financial generator did not produce its offer");
    const auto &mission = changed.missionBoard->offers.front().mission;
    require(changed.financial == input.financial && changed.account == input.account &&
                changed.randomSeed != input.randomSeed &&
                mission.financialQuery == SessionFinancialQuery{6, FinancialQueryMode::Loan} &&
                mission.payment == 777 && mission.contactTerms->maximumPayment == 999 &&
                formatSessionText(custom, "en", mission.details) ==
                    "Account 6, contact internal@Fixture Company.net." &&
                MissionGeneration(custom).nextDeadline(input.date) == input.date + 300,
            "Custom financial terms/objective/cadence fell back");
    const auto encoded = encodeSessionRecord(changed, custom);
    require(encodeSessionRecord(decodeSessionRecord(encoded, input.profile, custom), custom) == encoded,
            "Custom financial offer did not persist");
    for (const auto name :
         {"module", "late", "mode", "number", "absent", "other-bank", "index", "read-only", "cadence-host"}) {
        stage = name;
        const auto selected = ContentSet::load({base, root / name}, &data);
        const auto before = encodeSessionRecord(input, selected);
        MissionGeneration owner(selected);
        if (std::string_view(name) == "cadence-host")
            rejects([&] { owner.nextDeadline(input.date); });
        else
            rejects([&] { owner.generate(input, true); });
        require(!owner.checkActive() && encodeSessionRecord(input, selected) == before,
                "Invalid financial host retained a VM or leaked RNG/offer/account state");
    }
    stage = "typed limit";
    const auto bounded = ContentSet::load({base, root / "budget"}, &data);
    MissionGeneration owner(bounded);
    bool limited = false;
    try { owner.generate(input); }
    catch (const ScriptError &error) { limited = error.reason == ScriptFailure::Instructions; }
    require(limited && !owner.checkActive() && input.sameWorld(original),
            "Generator sanitization lost its typed instruction failure or changed the caller");
    rejects([&] { ContentSet::load({base, root / "old-feature"}, &data); });
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 4)
            return 2;
        run(argv[1], argv[2], argv[3]);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Financial generation " << stage << ": " << e.what() << '\n';
        return 1;
    }
}
