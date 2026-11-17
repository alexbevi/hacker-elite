// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "game/world_authentication.h"
#include "profiles/onboarding_identity.h"
#include <atomic>
#include <iostream>

namespace {
using namespace HackerElite;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); }
    catch (const std::exception &e) {
        require(std::string_view(e.what()).find("voice-private-marker") == std::string_view::npos,
                "Voice identification exposed private provider data");
        return;
    }
    throw std::runtime_error("Expected voice identification rejection");
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    const OnboardingProfile profile{{"Agent", "voice-private-marker"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345));
    Test::addCompanyWorld(state);
    state.generation = 1;
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    const auto identify = [&](const ContentSet &rules, std::string_view name, ScriptCancellation cancellation = {}) {
        return identifyVoice(rules, state, Test::companyInternal, name, cancellation);
    };
    const auto unknown = encodeSessionRecord(state, content);
    rejects([&] { identify(content, "Unlisted"); });
    require(encodeSessionRecord(state, content) == unknown, "Unknown administrator was initialized by a voice query");
    for (const auto &administrator : std::vector<std::string>{"Unlisted", "", "Unknown person", "PLAYER", "Admin;raw", "Person é", std::string(127, 'x')}) {
        state.companyWorld->companies[0].administrator = administrator;
        const auto before = encodeSessionRecord(state, content);
        require(identify(content, administrator) == RemotePrincipal{"Admin", 1}, "Exact raw administrator did not supply native child identity");
        const auto mismatch = administrator.empty() ? " " : administrator.substr(1);
        require(!identify(content, mismatch), "Partial name or whitespace matched the administrator");
        require(encodeSessionRecord(state, content) == before, "Voice query changed world, RNG, credentials or challenge state");
        const auto restored = decodeSessionRecord(before, profile, content);
        require(identifyVoice(content, restored, Test::companyPublic, administrator) == RemotePrincipal{"Admin", 1},
                "Saved company identity or sibling computer ownership changed voice matching");
    }
    state.companyWorld->companies[0].administrator = "Admin;raw";
    for (const auto name : {"admin;raw", "Admin.raw", "Admin;raw ", " Admin;raw", "admin"})
        require(!identify(content, name), "Voice matching sanitized, folded or trimmed a raw name");
    {
        auto other = state;
        auto company = state.companyWorld->companies[0];
        company.name = "Other Company";
        company.mailbox.clear(); company.publicHost.clear();
        company.administrator = "Other administrator";
        other.companyWorld->companies.push_back(std::move(company));
        other.companyWorld->computers[1].company = "Other Company";
        require(!identifyVoice(content, other, Test::companyInternal, "Admin;raw") &&
                    identifyVoice(content, other, Test::companyInternal, "Other administrator") &&
                    identifyVoice(content, other, Test::companyPublic, "Admin;raw"),
                "Voice query selected the first company instead of the computer owner");
    }
    state.companyWorld->companies[0].administrator = "voice-private-marker";
    const auto before = encodeSessionRecord(state, content);
    {
        const auto custom = selected("custom");
        require(identify(custom, "other") == RemotePrincipal{"Lua Voice é", 7} &&
                    !identify(custom, "voice-private-marker"), "C++ replaced selected voice policy with native comparison");
        state.companyWorld->companies[0].administrator.reset();
        require(identify(custom, "unknown") == RemotePrincipal{"Lua Unknown", 3}, "Custom policy could not observe unknown metadata");
        rejects([&] { identify(selected("unknown-read"), "sample"); });
        state.companyWorld->companies[0].administrator = "voice-private-marker";
    }
    const auto fresh = selected("fresh");
    require(identify(fresh, "sample")->security == 1 && identify(fresh, "sample")->security == 1,
            "Voice queries retained VM locals");
    {
        const auto broken = selected("module-error");
        const auto inspected = decodeSessionRecord(before, profile, broken);
        require(inspected.companyWorld == state.companyWorld && inspected.randomSeed == state.randomSeed,
                "Pure saved-state inspection executed voice policy");
        rejects([&] { identifyVoice(broken, inspected, Test::companyInternal, "voice-private-marker"); });
    }
    for (const auto name : {"feature", "schema", "arguments", "result", "extra", "no-gameplay", "module-error", "module-host",
                            "duplicate", "missing", "wrong-result", "late-error", "account-host", "world-write", "bad-name", "bad-utf8", "bad-nul", "bad-level", "budget"}) {
        rejects([&] { const auto rules = selected(name); identify(rules, "voice-private-marker"); });
        require(encodeSessionRecord(state, content) == before, "Failed voice query changed accepted state");
    }
    auto cancel = std::make_shared<std::atomic_bool>(true);
    rejects([&] { identify(content, "voice-private-marker", cancel); });
    cancel->store(false);
    require(identify(content, "voice-private-marker", cancel) == RemotePrincipal{"Admin", 1}, "Cancellation contaminated a later query");
    for (const auto &name : {std::string(128, 'x'), std::string("x\0y", 3), std::string(1, char(255))})
        rejects([&] { identify(content, name); });
    for (const auto address : {"", "missing", "123456789012345678901234"})
        rejects([&] { identifyVoice(content, state, address, "voice-private-marker"); });
    auto malformed = state;
    malformed.companyWorld->computers[1].company = "missing";
    rejects([&] { identifyVoice(content, malformed, Test::companyInternal, "voice-private-marker"); });
    auto noWorld = state;
    noWorld.companyWorld.reset();
    rejects([&] { identifyVoice(content, noWorld, Test::companyInternal, "voice-private-marker"); });
    state.companyWorld->companies[0].administrator = "changed";
    require(!identify(content, "voice-private-marker") && identify(content, "changed"), "Voice queries reused stale company identity");
    std::cout << "Raw voice identity, selected replacements, saved continuation and atomic rejection passed\n";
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
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
