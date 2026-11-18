// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/obituary.h"
#include "game/player_financial.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "player_financial_fixture.h"
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &error) {
        require(std::string_view(error.what()).find("private-capture-error") == std::string_view::npos,
                "Capture exposed private provider text");
        return;
    }
    throw std::runtime_error("Expected capture failure");
}
void run(const fs::path &data, const fs::path &base, const fs::path &root) {
    IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root/name}, &icu); };
    OnboardingProfile profile{{"CaptureAgent", "private-capture-key"}, {3,true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addFinancialWorld(state);
    state = preparePlayerFinancial(content,state,true);
    state.generation = 1;
    state.progress = SessionProgress{7,11,0x10005};
    state.highSecurityHacks = 13;
    state.gateway.definitionValue = -2999;
    state.uplinkRating = 5;
    state.neuromancerRating = 4;
    state.mail->uplinkScore = 12345;
    const SessionText reason{"org.hackerelite.base:session.initialize",
        "org.hackerelite.base:session.mail.welcome.subject", {}};
    for (unsigned missing = 0; missing < 6; ++missing) {
        auto legacy = state;
        switch (missing) {
        case 0: legacy.financial.reset(); break;
        case 1: legacy.financial->playerAccounts.reset(); break;
        case 2: legacy.progress.reset(); break;
        case 3: legacy.highSecurityHacks.reset(); break;
        case 4: legacy.mail.reset(); break;
        case 5: legacy.gateway.definitionValue.reset(); break;
        }
        const auto before = encodeSessionRecord(legacy,content);
        rejects([&] { captureObituary(content,legacy,reason); });
        require(encodeSessionRecord(legacy,content) == before,"Missing-history capture initialized or changed input");
    }
    Test::addPlayerFinancialAccounts(state);
    state.account.balance = 500000;
    state.account.loan = 900000;
    const auto before = encodeSessionRecord(state,content);
    const auto first = captureObituary(content,state,reason);
    require(first == SessionObituary{profile.registration.name,state.date,reason,
                499999,5,4,0x10005,7,11,13,1777300,false,false},
            "Canonical capture lost linked money, rating/score distinction, raw mask or gateway value");
    require(encodeSessionRecord(state,content) == before && !state.obituary,
            "Private capture published terminal or other world state");
    auto zero = state;
    zero.account.balance = 1;
    zero.progress = SessionProgress{0,0,0};
    zero.highSecurityHacks = zero.gateway.definitionValue = 0;
    zero.mail->uplinkScore = 0;
    zero.uplinkRating = zero.neuromancerRating = 0;
    require(captureObituary(content,zero,reason) == SessionObituary{
                profile.registration.name,zero.date,reason,0,0,0,0,0,0,0,0,false,false},
            "Capture treated known zero facts as missing history");
    const auto balance = selected("balance");
    const auto capped = captureObituary(balance,state,reason);
    require(capped.money == 10000000 && capped.score == 11277400,
            "Capture bypassed selected total or default obituary cap");
    const auto both = selected("both");
    const auto custom = captureObituary(both,state,reason);
    require(custom.money == 10000001 && custom.score == 9346 && custom.uplink == 5 && custom.neuromancer == 4 &&
                custom.specialMissions == 0x10005 && custom.highSecurityHacks == 13,
            "Capture reapplied native policy after selected calculation");
    for (const auto name : {"balance-error","obituary-error","balance-budget","obituary-budget"}) {
        const auto bad = selected(name);
        if (std::string_view(name).ends_with("budget")) {
            bool typed = false;
            try { captureObituary(bad,state,reason); }
            catch (const ScriptError &error) { typed = error.reason == ScriptFailure::Instructions; }
            require(typed,"Capture lost selected rule limit category");
        } else rejects([&] { captureObituary(bad,state,reason); });
        require(encodeSessionRecord(state,content) == before,"Failed capture published partial output");
    }
    auto badReason = reason;
    badReason.key = "org.hackerelite.base:missing.reason";
    rejects([&] { captureObituary(content,state,badReason); });
    const auto stopped = std::make_shared<std::atomic_bool>(true);
    rejects([&] { captureObituary(content,state,reason,stopped); });
    state.obituary = first;
    const auto frozen = encodeSessionRecord(state,content);
    const auto errorRules = selected("obituary-error");
    auto restored = decodeSessionRecord(frozen,profile,errorRules);
    require(encodeSessionRecord(restored,errorRules) == frozen && restored.obituary == first,
            "Pure restoration reevaluated frozen terminal facts");
    restored.account.balance += 100;
    restored.mail->uplinkScore += 1;
    restored.date += 61;
    auto newReason = reason;
    newReason.key = "org.hackerelite.base:session.mail.welcome.from";
    const auto repeatedBefore = encodeSessionRecord(restored,content);
    const auto repeated = captureObituary(content,restored,newReason);
    require(repeated.money == first.money+100 && repeated.score == first.score+200 &&
                repeated.date == restored.date && repeated.reason == newReason &&
                restored.obituary == first && encodeSessionRecord(restored,content) == repeatedBefore,
            "Explicit repeated capture reused old statistics or published over the frozen result");
    restored.obituary->demo = restored.obituary->warez = true;
    const auto flagged = captureObituary(content,restored,newReason);
    require(flagged.demo && flagged.warez && flagged.score == 0,"Ordinary capture reset existing terminal flags");
    restored.obituary->warez = false;
    require(captureObituary(content,restored,newReason).score == repeated.score,"Demo altered ordinary obituary scoring");
    std::cout << "Canonical default/custom terminal capture, missing history, repeated requests and frozen restoration passed\n";
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try { require(argc == 4,"Expected DATA BASE ROOT"); run(fs::path(argv[1]),fs::path(argv[2]),fs::path(argv[3])); return 0; }
    catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
