// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/high_security.h"
#include "game/session_creation.h"
#include "game/world_security.h"
#include "financial_world_fixture.h"
#include "profiles/onboarding_identity.h"
#include <array>
#include <atomic>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <source_location>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F f, std::source_location at = std::source_location::current()) {
    try { f(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find("high-security-private-marker") == std::string_view::npos,
                "High-security provider leaked its private error");
        return;
    }
    throw std::runtime_error("Expected high-security rejection at line " + std::to_string(at.line()));
}
SecurityChallengeKind kind(std::string_view name) {
    if (name == "password") return SecurityChallengeKind::Password;
    if (name == "cypher") return SecurityChallengeKind::Cypher;
    if (name == "voice") return SecurityChallengeKind::Voice;
    throw std::runtime_error("Invalid independent vector kind");
}
std::vector<SessionSecurityChallenge> challenges(const Json &values) {
    std::vector<SessionSecurityChallenge> result;
    for (const auto &v : values) result.push_back({kind(v.at("kind").get<std::string>()), v.at("security").get<std::int32_t>()});
    return result;
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    const auto initialize = [](const ContentSet &selected, bool known, ScriptCancellation cancellation = {}) {
        return initializeHighSecurity(selected, HighSecurityFamily::Criminal,
                                      known ? std::optional<std::int32_t>(180) : std::nullopt,
                                      std::move(cancellation)).challenges;
    };
    const std::vector<SessionSecurityChallenge> initial{{SecurityChallengeKind::Password, 10}, {SecurityChallengeKind::Cypher, 10}};
    require(initialize(content, true) == initial, "Default high-security requirements differ from native");
    rejects([&] { initialize(content, false); });
    const std::array<SecuritySystemState, 1> activeMonitor{{{4, 1, true, false}}};
    const std::span<const SecuritySystemState> monitored = activeMonitor;
    Json vectors; std::ifstream(root / "vectors.json") >> vectors;
    for (const auto &v : vectors) {
        const auto before = challenges(v.at("before")), expected = challenges(v.at("after"));
        if (v.at("operation") == "finish") {
            const auto result = finishHighSecurity(content, before);
            require(result.challenges == expected, "Final challenge reset differs from native");
            const auto &grant = v.at("grant");
            require(grant.is_null() ? !result.principal :
                    result.principal == RemotePrincipal{"Valid", grant.get<std::int32_t>()},
                    "Final aggregate, incomplete denial or floor differs from native");
        } else {
            const auto child = v.at("child").get<std::string>();
            const auto systems = v.at("monitor").get<bool>() ? monitored : std::span<const SecuritySystemState>{};
            const auto result = reviewHighSecurity(content, before, child.empty() ? std::nullopt : std::optional(kind(child)),
                                                   v.at("security").get<std::int32_t>(), systems);
            require(result.challenges == expected && result.traceRequests == v.at("traces"),
                    "Returned-child capture or completed-row tracing differs from native");
        }
        require(before == challenges(v.at("before")), "A rule query mutated its captured input");
        for (const auto &challenge : expected)
            require(highSecuritySatisfied(content, challenge.kind, challenge.security) == (challenge.security != 10),
                    "Selected satisfaction differs from native row status");
    }
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    {
        const std::vector<SessionSecurityChallenge> bank{{SecurityChallengeKind::Password, 10},
            {SecurityChallengeKind::Voice, 10}, {SecurityChallengeKind::Cypher, 10}};
        const auto setup = initializeHighSecurity(content, HighSecurityFamily::Bank, {});
        require(setup.challenges == bank && setup.cypherDifficulty == 300,
                "Bank setup differs from native child order, levels or cypher difficulty");
        const auto known = initializeHighSecurity(content, HighSecurityFamily::Bank, 0);
        require(known.challenges == bank && known.cypherDifficulty == 0,
                "Known bank cypher difficulty was replaced");
        const auto custom = selected("bank-custom");
        const auto replacement = initializeHighSecurity(custom, HighSecurityFamily::Bank, {});
        require(replacement.challenges == std::vector<SessionSecurityChallenge>{
                    {SecurityChallengeKind::Voice, 27}, {SecurityChallengeKind::Cypher, 4}, {SecurityChallengeKind::Password, 3}} &&
                    replacement.cypherDifficulty == 77,
                "C++ replaced custom bank order, levels or missing cypher policy");
        require(initializeHighSecurity(custom, HighSecurityFamily::Bank, 0).cypherDifficulty == 0,
                "Custom initialization replaced known setup");
        rejects([&] { initializeHighSecurity(content, static_cast<HighSecurityFamily>(99), {}); });
        rejects([&] { initializeHighSecurity(content, HighSecurityFamily::Bank, -1); });

        const OnboardingProfile profile{{"Agent", "bank-setup-private"}, {3, true},
            OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
        auto state = createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                   SessionRandom(12345));
        Test::addFinancialWorld(state);
        const auto original = state;
        const auto prepared = prepareHighSecurityFacts(content, state);
        auto expected = state;
        for (auto &computer : expected.companyWorld->computers) {
            if (expected.findFinancialBank(computer.address)) {
                computer.highSecurity = bank;
                computer.cypherDifficulty = 300;
            }
        }
        require(prepared.sameWorld(expected) && state.sameWorld(original) &&
                    prepared.randomSeed == state.randomSeed && prepared.date == state.date,
                "Bank preparation changed unrelated banks, records, score, clock or RNG");
        const auto replaced = prepareHighSecurityFacts(custom, state);
        for (const auto &computer : replaced.companyWorld->computers)
            if (state.findFinancialBank(computer.address))
                require(computer.highSecurity == replacement.challenges && computer.cypherDifficulty == 77,
                        "Selected bank setup was not used for the complete captured cohort");
        const auto broken = selected("bank-late-error");
        require(prepareHighSecurityFacts(broken, prepared).sameWorld(prepared),
                "Known bank setup activated a failing initializer");
        for (auto &computer : state.companyWorld->computers)
            if (state.findFinancialBank(computer.address)) computer.highSecurity.emplace();
        require(prepareHighSecurityFacts(broken, state).sameWorld(state),
                "Known-empty bank requirements were refilled");
        state = original;
        state.companyWorld->computers[1].cypherDifficulty = 73;
        const auto beforeFailure = state;
        rejects([&] { prepareHighSecurityFacts(broken, state); });
        require(state.sameWorld(beforeFailure) && state.randomSeed == beforeFailure.randomSeed,
                "Failed bank cohort preparation published partial setup or RNG");
        state = original;
        state.financial.reset(); state.initializedWorld.reset();
        require(prepareHighSecurityFacts(broken, state).sameWorld(state),
                "Raw TYPE-8 metadata invented captured bank authority");
    }
    {
        const auto custom = selected("custom");
        require(initialize(custom, true) ==
                    std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Cypher, 27}, {SecurityChallengeKind::Password, 3}},
                "C++ replaced selected requirement order or levels");
        const auto review = reviewHighSecurity(custom, initial, SecurityChallengeKind::Password, 4, {});
        require(review.challenges == std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, 6}, {SecurityChallengeKind::Cypher, 10}} &&
                    review.traceRequests == 2, "Custom capture/trace policy fell back to native");
        const auto result = finishHighSecurity(custom, initial);
        require(result.principal == RemotePrincipal{"Lua Verified é", 7} &&
                    result.challenges == std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, 0}, {SecurityChallengeKind::Cypher, 0}},
                "Custom incomplete aggregation/reset was replaced by C++ policy");
        require(highSecuritySatisfied(custom, SecurityChallengeKind::Password, 10) &&
                !highSecuritySatisfied(custom, SecurityChallengeKind::Password, 27) &&
                highSecuritySatisfied(custom, SecurityChallengeKind::Cypher, 27) &&
                !highSecuritySatisfied(custom, SecurityChallengeKind::Cypher, 10),
                "C++ replaced selected kind-dependent satisfaction with the native threshold");
    }
    require(initialize(selected("empty"), false).empty(), "Known-empty selected requirements were refilled");
    require(initialize(selected("password-only"), false) ==
                std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, 10}},
            "C++ forced cypher into a custom requirement set");
    {
        const auto fresh = selected("fresh");
        for (unsigned i = 0; i < 2; ++i) {
            require(initialize(fresh, true).front().security == 1 &&
                        reviewHighSecurity(fresh, initial, SecurityChallengeKind::Password, 4, {}).challenges.front().security == 1 &&
                        finishHighSecurity(fresh, initial).principal->security == 1,
                    "High-security queries retained VM locals");
            require(highSecuritySatisfied(fresh, SecurityChallengeKind::Password, 10), "Satisfaction retained VM locals");
        }
    }
    for (const auto name : {"feature", "legacy-feature", "schema", "initialize-signature", "review-signature", "finish-signature", "satisfied-signature", "satisfied-result", "extra-export", "no-gameplay",
                            "module-host", "module-read"})
        rejects([&] { const auto c = selected(name); initialize(c, true); });
    Json failures; std::ifstream(root / "failures.json") >> failures;
    for (const auto &[name, operation] : failures.items()) {
        const auto c = selected(name);
        const auto before = initial;
        rejects([&] {
            if (operation == "initialize") initialize(c, name != "missing-cypher" && name != "duplicate-cypher" &&
                name != "negative-cypher" && name != "overflow-cypher");
            else if (operation == "review") reviewHighSecurity(c, before, SecurityChallengeKind::Password, 4, monitored);
            else if (operation == "satisfied") highSecuritySatisfied(c, SecurityChallengeKind::Password, 4);
            else finishHighSecurity(c, before);
        });
        require(before == initial, "A failed rule query changed accepted challenges");
    }
    for (const auto &invalid : {std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, -1}},
                              std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, 1}, {SecurityChallengeKind::Password, 10}},
                              std::vector<SessionSecurityChallenge>{{static_cast<SecurityChallengeKind>(99), 1}}})
        rejects([&] { finishHighSecurity(content, invalid); });
    rejects([&] { reviewHighSecurity(content, initial, SecurityChallengeKind::Password, -1, {}); });
    rejects([&] { reviewHighSecurity(content, initial, static_cast<SecurityChallengeKind>(99), 1, {}); });
    rejects([&] { highSecuritySatisfied(content, static_cast<SecurityChallengeKind>(99), 1); });
    rejects([&] { highSecuritySatisfied(content, SecurityChallengeKind::Password, -1); });
    auto token = std::make_shared<std::atomic_bool>(true);
    rejects([&] { initialize(content, true, token); });
    rejects([&] { reviewHighSecurity(content, initial, {}, 10, {}, token); });
    rejects([&] { finishHighSecurity(content, initial, token); });
    rejects([&] { highSecuritySatisfied(content, SecurityChallengeKind::Password, 4, token); });
    token->store(false);
    require(initialize(content, true) == initial, "Failed/cancelled query contaminated a new selected query");
    std::cout << vectors.size() << " independent challenge/trace/aggregate vectors and selected policy guards passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4) return 2;
        run(argv[1], argv[2], argv[3]);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
