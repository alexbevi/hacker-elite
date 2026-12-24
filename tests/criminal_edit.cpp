// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "game/game_session.h"
#include "password_child_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <source_location>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
template <class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try {
        operation();
    } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("criminal-edit-private-marker") == std::string_view::npos,
                "Private provider payload escaped");
        return;
    }
    throw std::runtime_error("Expected criminal edit rejection at " + std::to_string(at.line()));
}
struct Parent final : HighSecurityPresentation {
    bool active() const noexcept override { return true; }
};
struct Cells final : CypherTargetPresentation {
    bool active() const noexcept override { return true; }
    unsigned unlocked() const noexcept override { return 0; }
};
constexpr RecordId dataId = 4;
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession game;
    Fixture(const ContentSet &c, fs::path h, bool proxy = false)
        : content(c), home(std::move(h)), profile{{"Agent", "criminal-edit-private-key"},
                                                  {3, true},
                                                  OnboardingProfile::Stage::GatewayConnected,
                                                  captureOnboardingIdentity(c)} {
        fs::create_directory(home);
        auto checkpoint = profile;
        checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
        OnboardingProfiles profiles(home);
        require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
                "Cannot create profile");
        Resources resources;
        resources.load(home.parent_path() / "runtime-resources", ResourceVariant::MacOS);
        auto opening = prepareSession(SessionStorage(home), content, profile, [&](ScriptCancellation token) {
            auto state =
                createSession(content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                              SessionRandom(12345), token);
            Test::addCompanyWorld(state);
            auto &computer = state.companyWorld->computers[1];
            computer.records =
                Test::accountRecords({{"admin", "admin", 1}, {"readwrite", "rw", 2}, {"readonly", "ro", 4}});
            require(computer.records.append(
                        {{"Name", "Agent"}, {"Convictions", "None"}, {"Tag", "Retain"}}) == dataId,
                    "Unexpected record ID");
            computer.cypherDifficulty = 1;
            computer.highSecurity = std::vector<SessionSecurityChallenge>{
                {SecurityChallengeKind::Password, 10}, {SecurityChallengeKind::Cypher, 10}};
            computer.security = {0, 15, 3, {{1, 1, proxy, false}}};
            state.criminal = SessionCriminalDatabase{Test::companyInternal};
            return state;
        }, {}, nullptr, resources.reader());
        game.publish(opening, content);
        game.state()->bootComplete = true;
        auto connection = game.prepareConnection({"127.0.0.1", Test::companyInternal}, true, content);
        game.commitConnection(connection);
    }
    void login(std::string_view name = "readwrite", std::string_view code = "rw") {
        const auto parent = std::make_shared<Parent>();
        const auto passwordPage = std::make_shared<Test::PasswordChildView>(&game);
        auto password = game.prepareAuthentication(name, code, passwordPage);
        require(bool(password), "Password failed");
        auto returned = game.prepareHighSecurityReturn(parent, std::move(*password));
        game.commitHighSecurity(returned);
        const auto cells = std::make_shared<Cells>();
        auto scope = game.openCypherTarget(cells);
        auto cypher = game.prepareCypherAuthentication(scope);
        require(bool(cypher), "Cypher identity failed");
        auto child = game.prepareHighSecurityReturn(parent, std::move(*cypher));
        game.commitHighSecurity(child);
        auto final = game.prepareHighSecurityFinish(parent);
        game.commitHighSecurity(final);
        require(game.remotePrincipal(), "Full authentication failed");
    }
    RecordBank &bank() { return game.state()->companyWorld->computers[1].records; }
    auto prepare(CriminalEditAction action, std::string text = "candidate", ScriptCancellation token = {}) {
        return game.prepareCriminalEdit(dataId, action, text, content, std::move(token));
    }
};
void onlyHistory(const SessionState &before, const SessionState &after,
                 const std::optional<std::string> &history) {
    auto normalized = after;
    const auto &a = after.companyWorld->computers[1].records;
    const auto &b = before.companyWorld->computers[1].records;
    require(a.entries().size() == b.entries().size() && a.nextId() == b.nextId(),
            "Edit changed record identities");
    auto expected = b.find(dataId)->fields;
    if (history)
        expected["Convictions"] = *history;
    else
        expected.erase("Convictions");
    require(a.find(dataId)->fields == expected, "History bytes or unrelated fields changed");
    normalized.companyWorld->computers[1].records = b;
    require(normalized.sameWorld(before), "Criminal edit changed other world facts");
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    if (restart) {
        const auto changed = selected("module");
        for (const auto *name : {"default", "custom"}) {
            const auto home = root / (std::string("saved-") + name);
            OnboardingProfile profile;
            require(OnboardingProfiles(home).load("Agent", profile).succeeded(), "Missing profile");
            const SessionStorage storage(home);
            const auto saved = storage.load(profile, changed);
            require(saved &&
                        saved->state.playerCriminalHistory() ==
                            (std::string_view(name) == "default" ? "Saved\nCharge é" : "Lua:add:None:saved"),
                    "Saved criminal history differs");
            auto opening = prepareSession(storage, changed, profile, {});
            auto expected = saved->state;
            expected.connected = false;
            expected.route = {"127.0.0.1"};
            require(encodeSessionRecord(*opening.state(), changed) == encodeSessionRecord(expected, changed),
                    "Restore changed saved history or RNG");
            GameSession game;
            game.publish(opening, changed);
            require(!game.remoteIdentity() && storage.load(profile, changed)->record == saved->record,
                    "Restore granted access or wrote storage");
        }
        std::cout
            << "Fresh process retained criminal edits under erroring providers without authority or writes\n";
        return;
    }
    std::ifstream input(root / "vectors.json");
    const auto vectors = nlohmann::json::parse(input);
    CriminalEditRule rule(content);
    for (const auto &v : vectors) {
        const auto action = v.at("action") == "add" ? CriminalEditAction::Add : CriminalEditAction::Clear;
        const std::optional<std::string> history =
            v.at("history").is_null() ? std::nullopt : std::optional(v.at("history").get<std::string>());
        const auto security = v.at("security").get<std::int32_t>();
        require(rule.canEdit(security) == (security < 3), "Native edit threshold differs");
        const auto result = rule.change(action, security, v.at("proxy").get<bool>(), history,
                                        v.at("conviction").get<std::string>());
        const auto expected = v.at("outcome") == "allowed"        ? RecordEditAccess::Allowed
                              : v.at("outcome") == "proxy-denied" ? RecordEditAccess::ProxyDenied
                                                                  : RecordEditAccess::AccessDenied;
        require(result.outcome == expected && (result.history ? nlohmann::json(*result.history)
                                                              : nlohmann::json(nullptr)) == v.at("result"),
                "Independent Add/Clear candidate differs");
    }
    require(rule.change(CriminalEditAction::Add, 1, false, std::string("Raw \xff", 5), "").history ==
                std::string("Raw \xff\n", 6),
            "Legacy history bytes were transcoded");
    require(rule.change(CriminalEditAction::Add, 1, false, std::string(32767, 'a'), "").history->size() ==
                32768,
            "Maximum history boundary rejected");
    std::string nearMatch;
    for (unsigned i = 0; i < 8191; ++i)
        nearMatch += "Nonn";
    nearMatch += "Non";
    require(rule.change(CriminalEditAction::Add, 1, false, nearMatch, "").history == nearMatch + "\n",
            "Maximum near-match history exceeded the default scan budget");
    rejects([&] { rule.change(CriminalEditAction::Add, 1, false, std::string(32768, 'a'), ""); });
    require(!rule.checkActive(), "Failed rule remained active");
    for (const auto *name :
         {"feature", "schema", "signature", "extra", "no-gameplay", "module", "late", "budget", "missing",
          "double", "outcome", "denied-write", "discarded-text", "embedded-nul", "large", "return", "module-host"})
        rejects([&] {
            const auto pack = selected(name);
            CriminalEditRule candidate(pack);
            candidate.change(CriminalEditAction::Add, 1, false, "None", "value");
        });
    for (const auto *name : {"controls-host", "controls-type"})
        rejects([&] {
            const auto pack = selected(name);
            CriminalEditRule candidate(pack);
            candidate.canEdit(1);
        });
    const auto fresh = selected("fresh");
    CriminalEditRule freshRule(fresh);
    for (unsigned i = 0; i < 3; ++i) {
        require(freshRule.canEdit(4), "Custom controls ignored");
        freshRule.change(CriminalEditAction::Clear, 4, true, {}, "");
    }
    auto stopped = std::make_shared<std::atomic_bool>(true);
    CriminalEditRule cancelled(content, stopped);
    rejects([&] { cancelled.canEdit(1); });
    {
        Fixture f(content, root / "saved-default");
        f.login();
        require(f.game.canEditCriminalRecords(content), "Write controls denied");
        auto trace = f.game.prepareSecurity(SecurityEvent::TraceRequest);
        f.game.commitSecurity(trace);
        const auto progress = f.game.security()->progress;
        require(progress.tracing, "Trace fixture did not start");
        auto before = *f.game.state();
        auto edit = f.prepare(CriminalEditAction::Add, "First é");
        require(f.game.state()->sameWorld(before), "Preparation changed live state");
        onlyHistory(before, *edit.state(), "First é");
        f.game.commitCriminalEdit(edit, content);
        onlyHistory(before, *f.game.state(), "First é");
        require(f.game.remotePrincipal() && f.game.security() &&
                    f.game.security()->progress == progress &&
                    f.game.permitsRemote(RemoteOperation::ReadRecords) &&
                    f.game.state()->playerConvictions == "None" &&
                    f.game.state()->playerCriminalHistory() == "First é",
                "Data edit lost authority or canonical history ownership");
        rejects([&] { f.game.commitCriminalEdit(edit, content); });
        f.bank().eraseField(dataId, "Convictions");
        before = *f.game.state();
        auto add = f.prepare(CriminalEditAction::Add, "");
        f.game.commitCriminalEdit(add, content);
        onlyHistory(before, *f.game.state(), {});
        auto clear = f.prepare(CriminalEditAction::Clear);
        f.game.commitCriminalEdit(clear, content);
        onlyHistory(before, *f.game.state(), "None");
        auto saved = f.prepare(CriminalEditAction::Add, "Saved\nCharge é");
        f.game.commitCriminalEdit(saved, content);
        f.game.save(SessionStorage(f.home), content);
    }
    {
        const auto custom = selected("custom");
        Fixture f(custom, root / "saved-custom", true);
        f.login("readonly", "ro");
        require(f.game.canEditCriminalRecords(custom), "Custom controls ignored");
        const auto before = *f.game.state();
        auto edit = f.prepare(CriminalEditAction::Add, "saved");
        f.game.commitCriminalEdit(edit, custom);
        onlyHistory(before, *f.game.state(), "Lua:add:None:saved");
        f.game.save(SessionStorage(f.home), custom);
    }
    for (const auto *name : {"proxy", "readonly", "partial", "late", "cancel", "balance", "rng", "bank",
                             "security", "disconnect", "reset", "move", "generation", "foreign"}) {
        const auto chosen = std::string_view(name) == "late"      ? selected("late")
                            : std::string_view(name) == "partial" ? selected("custom")
                                                                  : content;
        Fixture f(chosen, root / (std::string("kernel-") + name), std::string_view(name) == "proxy");
        const std::string_view key(name);
        if (key != "partial")
            f.login(key == "readonly" ? "readonly" : "readwrite", key == "readonly" ? "ro" : "rw");
        else {
            const auto passwordPage = std::make_shared<Test::PasswordChildView>(&f.game);
            auto password = f.game.prepareAuthentication("readwrite", "rw", passwordPage);
            f.game.commitAuthentication(*password);
            require(f.game.remoteIdentity() && !f.game.remotePrincipal() &&
                        !f.game.canEditCriminalRecords(chosen),
                    "Custom edit bypassed partial authority");
        }
        const auto before = *f.game.state();
        if (key == "late") {
            rejects([&] { f.prepare(CriminalEditAction::Add); });
            require(f.game.state()->sameWorld(before), "Failed rule changed live bank");
            continue;
        }
        auto token = std::make_shared<std::atomic_bool>(false);
        auto edit = f.prepare(CriminalEditAction::Add, "candidate", token);
        if (key == "proxy" || key == "readonly" || key == "partial") {
            require(edit.outcome() ==
                        (key == "proxy" ? RecordEditAccess::ProxyDenied : RecordEditAccess::AccessDenied),
                    "Denied edit outcome differs");
            rejects([&] { f.game.commitCriminalEdit(edit, chosen); });
            require(f.game.state()->sameWorld(before), "Denied edit changed world");
            continue;
        }
        if (key == "move") {
            auto moved = std::move(edit);
            rejects([&] { f.game.commitCriminalEdit(edit, chosen); });
            f.game.commitCriminalEdit(moved, chosen);
            continue;
        }
        if (key == "generation") {
            f.game.save(SessionStorage(f.home), chosen);
            const auto saved = SessionStorage(f.home).load(f.profile, chosen)->record;
            f.game.commitCriminalEdit(edit, chosen);
            require(f.game.state()->generation == 2 &&
                        SessionStorage(f.home).load(f.profile, chosen)->record == saved,
                    "Data publication rewrote storage or lost generation");
            continue;
        }
        if (key == "foreign") {
            Fixture other(content, root / "other");
            other.login();
            rejects([&] { other.game.commitCriminalEdit(edit, chosen); });
            f.game.commitCriminalEdit(edit, chosen);
            continue;
        }
        if (key == "cancel")
            token->store(true);
        if (key == "balance")
            ++f.game.state()->account.balance;
        if (key == "rng") {
            SessionRandom advanced(f.game.state()->randomSeed);
            advanced.draw(0, 0);
            f.game.state()->randomSeed = advanced.state();
        }
        if (key == "bank")
            f.bank().setField(dataId, "Tag", "external");
        if (key == "security") {
            auto change = f.game.prepareSecurity(SecurityEvent::EndTrace);
            f.game.commitSecurity(change);
        }
        if (key == "disconnect") {
            auto change = f.game.prepareConnection({"127.0.0.1"}, false, chosen);
            f.game.commitConnection(change);
        }
        if (key == "reset") {
            f.game.reset();
            rejects([&] { f.game.commitCriminalEdit(edit, chosen); });
            continue;
        }
        const auto accepted = *f.game.state();
        rejects([&] { f.game.commitCriminalEdit(edit, chosen); });
        require(f.game.state()->sameWorld(accepted),
                "Stale publication overwrote an accepted external change");
    }
    {
        Fixture f(content, root / "capacity");
        f.login();
        rejects([&] { f.game.prepareCriminalEdit(1, CriminalEditAction::Add, "value", content); });
        f.bank().eraseField(dataId, "Convictions");
        for (unsigned i = 0; i < RecordBank::maxFields - 2; ++i)
            f.bank().setField(dataId, "Extra" + std::to_string(i), "retained");
        const auto before = *f.game.state();
        rejects([&] { f.prepare(CriminalEditAction::Clear); });
        require(f.game.state()->sameWorld(before), "Field-capacity failure changed live data");
    }
    std::cout << vectors.size()
              << " independent criminal edit candidates, canonical publication, custom policy and rollback "
                 "passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            return 2;
        run(argv[1], argv[2], argv[3], std::string_view(argv[4]) == "restart");
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Criminal edit: " << why.what() << '\n';
        return 1;
    }
}
