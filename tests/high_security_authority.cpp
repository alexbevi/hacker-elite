// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "password_child_fixture.h"
#include "game/game_session.h"
#include "game/high_security.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <atomic>
#include <fstream>
#include <iostream>
#include <limits>
#include <nlohmann/json.hpp>
#include <source_location>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F f, std::source_location at = std::source_location::current()) {
    try { f(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find("high-authority-private-marker") == std::string_view::npos,
                "High-security provider leaked its error payload");
        return;
    }
    throw std::runtime_error("Expected authority rejection at " + std::to_string(at.line()));
}
Resources::Reader reader(const fs::path &root) {
    Resources resources; resources.load(root / "dataset", ResourceVariant::MacOS); return resources.reader();
}
SessionComputer &computer(SessionState &state) {
    return *std::ranges::find(state.companyWorld->computers, Test::companyInternal, &SessionComputer::address);
}
const SessionComputer &computer(const SessionState &state) {
    return *std::ranges::find(state.companyWorld->computers, Test::companyInternal, &SessionComputer::address);
}
struct View final : CypherTargetPresentation {
    bool live = true;
    unsigned remaining = 0;
    bool active() const noexcept override { return live; }
    unsigned unlocked() const noexcept override { return remaining; }
};
struct ParentView final : HighSecurityPresentation {
    bool live = true;
    bool active() const noexcept override { return live; }
};
enum class TargetRole { Criminal, Academic, Ordinary, Uplink };
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
    std::shared_ptr<Test::PasswordChildView> passwordPage = std::make_shared<Test::PasswordChildView>(&session);
    Fixture(const ContentSet &selected, fs::path directory, const fs::path &root, ScriptCancellation cancellation = {},
            std::optional<std::vector<SessionSecurityChallenge>> requirements = {}, TargetRole role = TargetRole::Criminal)
        : content(selected), home(std::move(directory)),
          profile{{"Agent", "high-private-key"}, {3, true}, OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)} {
        fs::create_directory(home);
        OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create high-security profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(SessionStorage(home), content, profile, [&](ScriptCancellation token) {
            auto state = createSession(content, profile, Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345), token);
            require(state.highSecurityHacks == 0, "A new player did not start with zero high-security hacks");
            Test::addCompanyWorld(state);
            // This authentication fixture has no mission-generating employer.
            state.companyWorld->companies[0].type = 0;
            auto &target = computer(state);
            target.name = "Moved Criminal Store";
            target.security = {0,10,9,{{1,1,false},{4,1,true}}};
            target.loginDifficulty = 73; target.cypherDifficulty = 37;
            target.highSecurity = requirements;
            target.records = Test::accountRecords({{"admin","admin-private",1},{"readwrite","write-private",2},{"readonly","read-private",4}});
            target.records.append({{"Name", "Agent"}, {"Convictions", "Preserved history\r\n"}});
            if (role == TargetRole::Criminal) state.criminal = SessionCriminalDatabase{Test::companyInternal};
            else if (role == TargetRole::Academic) {
                state.population.emplace();
                state.population->academicHost = Test::companyInternal;
                target.security.systems[1].enabled = false;
                for (const auto &record : target.records.entries())
                    for (const auto key : {"College", "University", "Other"})
                        target.records.setField(record.id, key, record.field("Password") ? "-1" : "Registered");
            }
            if (role == TargetRole::Uplink) {
                target.highSecurity.reset(); target.security = {0,0,0,{}};
                state.initializedWorld.emplace();
                state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkInternal, Test::companyInternal);
            }
            state.highSecurityHacks = 7;
            return state;
        }, cancellation, nullptr, reader(root));
        session.publish(opening, content);
        session.state()->bootComplete = true;
        session.state()->randomSeed = 12345;
    }
    void connect() {
        auto pending = session.prepareConnection({"127.0.0.1", Test::companyInternal}, true, content);
        session.commitConnection(pending);
        passwordPage = std::make_shared<Test::PasswordChildView>(&session);
    }
    std::optional<SessionAuthentication> password(std::string_view name, std::string_view code) {
        if (passwordPage->epoch != session.remoteAccessEpoch())
            passwordPage = std::make_shared<Test::PasswordChildView>(&session);
        return session.prepareAuthentication(name, code, passwordPage);
    }
};
void passwordEntryProofs(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "password-entry-proof", root); f.connect();
    const auto before = encodeSessionRecord(*f.session.state(), content);
    GameSession other;
    rejects([&] { f.session.prepareAuthentication("readonly", "read-private", std::make_shared<Test::PasswordChildView>(&other)); });
    rejects([&] { f.session.prepareAuthentication("readonly", "read-private"); });
    rejects([&] { f.session.prepareAuthentication("readonly", "read-private", std::make_shared<ParentView>()); });
    f.passwordPage->live = false;
    rejects([&] { f.password("readonly", "read-private"); });
    f.passwordPage->live = true;
    f.passwordPage->kind = SecurityChallengeKind::Cypher;
    rejects([&] { f.password("readonly", "read-private"); });
    f.passwordPage->kind = SecurityChallengeKind::Password;
    require(encodeSessionRecord(*f.session.state(), content) == before && !f.session.remoteIdentity(),
            "Invalid child entry changed world, RNG or accepted identity");
    for (unsigned invalidation = 0; invalidation != 4; ++invalidation) {
        auto page = std::make_shared<Test::PasswordChildView>(&f.session);
        auto pending = f.session.prepareAuthentication("readonly", "read-private", page);
        require(bool(pending), "Current password page did not prepare its child identity");
        if (invalidation == 0) page->live = false;
        else if (invalidation == 1) page->kind = SecurityChallengeKind::Cypher;
        else if (invalidation == 2) page.reset();
        else page->owner = &other;
        rejects([&] { f.session.commitAuthentication(*pending); });
        require(encodeSessionRecord(*f.session.state(), content) == before && !f.session.remoteIdentity(),
                "Retired, replaced or expired password entry published a candidate");
    }
    auto pending = f.password("readonly", "read-private");
    require(bool(pending) && encodeSessionRecord(*f.session.state(), content) == before,
            "Password identity preparation changed accepted state");
    f.session.commitAuthentication(*pending);
    f.passwordPage->live = false;
    require(f.session.remoteIdentity() && !f.session.remotePrincipal(),
            "Accepted partial identity retained its transient page proof or gained full access");
    const auto oldPage = std::make_shared<Test::PasswordChildView>(&f.session);
    f.connect();
    const auto reconnected = encodeSessionRecord(*f.session.state(), content);
    rejects([&] { f.session.prepareAuthentication("readonly", "read-private", oldPage); });
    require(encodeSessionRecord(*f.session.state(), content) == reconnected && !f.session.remoteIdentity(),
            "A prior connection's password page authorized a same-route reconnection");
    const auto account = computer(*f.session.state()).records.first("Name", "admin");
    require(account && f.password("admin", account->fields.at("Password")),
            "Reconnection rejected a fresh password entry");
}
void childReturns(const ContentSet &content, const fs::path &base, const IcuData &data, const fs::path &root) {
    const auto selected = [&](const char *name) { return ContentSet::load({base,root/name},&data); };
    auto view = std::make_shared<ParentView>();
    const std::vector<SessionSecurityChallenge> partial{{SecurityChallengeKind::Password,10},{SecurityChallengeKind::Cypher,1}};
    {
        Fixture f(content,root/"default-return-saved",root); f.connect();
        const auto seed = f.session.state()->randomSeed;
        auto stop = f.session.prepareSecurity(SecurityEvent::EndTrace); f.session.commitSecurity(stop);
        auto password = f.password("readonly","read-private");
        auto returned = f.session.prepareHighSecurityReturn(view,std::move(*password)); f.session.commitHighSecurity(returned);
        require(computer(*f.session.state()).highSecurity->front().security == 4 && f.session.security()->progress.tracing &&
                !f.session.remotePrincipal() && f.session.state()->highSecurityHacks == 7,
                "Default password return did not capture/trace as a partial identity");
        auto cells = std::make_shared<View>(); auto target = f.session.openCypherTarget(cells);
        auto cypher = f.session.prepareCypherAuthentication(target);
        auto second = f.session.prepareHighSecurityReturn(view,std::move(*cypher)); f.session.commitHighSecurity(second); target.close();
        require(computer(*f.session.state()).highSecurity->back().security == 1 && !f.session.remotePrincipal(),
                "Default cypher return lost its independent requirement or became full access");
        auto finish = f.session.prepareHighSecurityFinish(view); f.session.commitHighSecurity(finish);
        require(f.session.remotePrincipal() && *f.session.remotePrincipal() == RemotePrincipal{"Valid",4} &&
                f.session.state()->highSecurityHacks == 8 && f.session.state()->randomSeed == seed,
                "Default combined entry lost readonly aggregation, one final score increment or no-draw semantics");
        auto home = f.session.prepareConnection({"127.0.0.1"},false,content); f.session.commitConnection(home);
        f.session.save(SessionStorage(f.home),content);
    }
    {
        const auto c = selected("return-order");
        Fixture f(c,root/"return-password",root,{},partial); f.connect();
        auto stop = f.session.prepareSecurity(SecurityEvent::EndTrace); f.session.commitSecurity(stop);
        const auto before = *f.session.state();
        const auto progress = *f.session.security();
        SessionRandom rng(before.randomSeed);
        auto deadline = progress.progress.deadline;
        for (const auto tag : {17u,31u,31u}) deadline = deadline*3u + rng.draw(0,INT32_MAX)%17 + tag;
        {
            auto child = f.password("readonly","read-private");
            auto pending = f.session.prepareHighSecurityReturn(view,std::move(*child));
            require(pending.authentication() && pending.authentication()->principal().security == 4 &&
                    !f.session.permitsRemote(*pending.authentication(),RemoteOperation::ReadRecords) &&
                    computer(pending.state()).highSecurity->front().security == 4 && pending.state().randomSeed == rng.state() &&
                    f.session.state()->sameWorld(before) && !f.session.remoteIdentity() &&
                    f.session.security()->progress == progress.progress,
                    "Child-return preflight published identity/levels/trace/RNG or lost Login-before-review ordering");
            rejects([&] { f.session.commitAuthentication(*child); });
        }
        require(f.session.state()->sameWorld(before) && !f.session.remoteIdentity() &&
                f.session.security()->progress == progress.progress, "Discarded child return leaked accepted effects");
        auto child = f.password("readonly","read-private");
        auto pending = f.session.prepareHighSecurityReturn(view,std::move(*child));
        auto other = f.password("readonly","read-private");
        auto competing = f.session.prepareHighSecurityReturn(view,std::move(*other));
        f.session.commitHighSecurity(pending);
        require(computer(*f.session.state()).highSecurity->front().security == 4 && f.session.state()->randomSeed == rng.state() &&
                f.session.security()->progress.deadline == deadline && f.session.security()->progress.tracing &&
                f.session.remoteIdentity() && f.session.remoteIdentity()->security == 4 && !f.session.remotePrincipal() &&
                f.session.state()->highSecurityHacks == 7,
                "Combined password return lost ordered Login/traces, partial identity or score preservation");
        rejects([&] { f.session.commitHighSecurity(competing); });
        rejects([&] { f.session.commitHighSecurity(pending); });
    }
    {
        const auto c = ContentSet::load({base, root / "return-order", root / "high-two-traces"}, &data);
        const std::vector<SessionSecurityChallenge> levels{{SecurityChallengeKind::Password,4},{SecurityChallengeKind::Cypher,10}};
        Fixture f(c,root/"return-cypher",root,{},levels); f.connect();
        auto stop = f.session.prepareSecurity(SecurityEvent::EndTrace); f.session.commitSecurity(stop);
        const auto before = *f.session.state();
        SessionRandom rng(before.randomSeed);
        auto deadline = f.session.security()->progress.deadline;
        for (unsigned i=0;i<2;++i) deadline = deadline*3u + rng.draw(0,INT32_MAX)%17 + 31u;
        auto cells = std::make_shared<View>(); auto target = f.session.openCypherTarget(cells);
        {
            auto child = f.session.prepareCypherAuthentication(target);
            auto pending = f.session.prepareHighSecurityReturn(view,std::move(*child));
            cells->remaining = 1; rejects([&] { f.session.commitHighSecurity(pending); }); cells->remaining = 0;
        }
        {
            auto child = f.session.prepareCypherAuthentication(target);
            auto pending = f.session.prepareHighSecurityReturn(view,std::move(*child)); target.close();
            rejects([&] { f.session.commitHighSecurity(pending); });
        }
        target = f.session.openCypherTarget(cells);
        auto child = f.session.prepareCypherAuthentication(target);
        auto pending = f.session.prepareHighSecurityReturn(view,std::move(*child));
        require(f.session.state()->sameWorld(before) && !f.session.remoteIdentity(), "Cypher return leaked its partial identity");
        f.session.commitHighSecurity(pending); target.close();
        require(computer(*f.session.state()).highSecurity->back().security == 1 &&
                f.session.state()->randomSeed == rng.state() && f.session.security()->progress.deadline == deadline &&
                f.session.remoteIdentity() && f.session.remoteIdentity()->security == 1 && !f.session.remotePrincipal(),
                "Cypher return lost proof release or added a UserID Login effect");
    }
    {
        const auto c = ContentSet::load({base,root/"return-order",root/"high-review-error"},&data);
        Fixture f(c,root/"return-error",root,{},partial); f.connect();
        auto accepted = f.password("readonly","read-private"); f.session.commitAuthentication(*accepted);
        auto stop = f.session.prepareSecurity(SecurityEvent::EndTrace); f.session.commitSecurity(stop);
        const auto before = *f.session.state(); const auto progress = *f.session.security();
        auto admin = f.password("admin","admin-private");
        rejects([&] { f.session.prepareHighSecurityReturn(view,std::move(*admin)); });
        require(f.session.state()->sameWorld(before) && f.session.security()->progress == progress.progress &&
                f.session.remoteIdentity() && f.session.remoteIdentity()->security == 4,
                "Failed parent review published a new child identity or its Login effects");
    }
    {
        Fixture f(content,root/"return-stale",root); f.connect();
        const auto before = *f.session.state();
        auto child = f.password("readonly","read-private");
        auto token = std::make_shared<std::atomic_bool>(false);
        auto pending = f.session.prepareHighSecurityReturn(view,std::move(*child),token);
        token->store(true); rejects([&] { f.session.commitHighSecurity(pending); });
        token->store(false); rejects([&] { f.session.commitHighSecurity(pending); });
        auto source = f.password("readonly","read-private");
        auto retired = f.session.prepareHighSecurityReturn(view,std::move(*source));
        view->live = false; rejects([&] { f.session.commitHighSecurity(retired); }); view->live = true;
        auto changed = f.password("readonly","read-private");
        ++f.session.state()->account.balance;
        rejects([&] { f.session.prepareHighSecurityReturn(view,std::move(*changed)); });
        --f.session.state()->account.balance;
        require(f.session.state()->sameWorld(before) && !f.session.remoteIdentity(), "Cancelled/stale child return changed accepted state");
        auto old = f.password("readonly","read-private");
        auto disconnected = f.session.prepareHighSecurityReturn(view,std::move(*old));
        auto home = f.session.prepareConnection({"127.0.0.1"},false,content); f.session.commitConnection(home);
        rejects([&] { f.session.commitHighSecurity(disconnected); });
        f.connect();
        Fixture other(content,root/"return-foreign",root); other.connect();
        auto foreign = other.password("readonly","read-private");
        const auto ownBefore = *f.session.state(), foreignBefore = *other.session.state();
        rejects([&] { f.session.prepareHighSecurityReturn(view,std::move(*foreign)); });
        require(f.session.state()->sameWorld(ownBefore) && other.session.state()->sameWorld(foreignBefore),
                "Foreign child return changed either session");
        Fixture ordinary(content,root/"return-ordinary",root,{}, {},TargetRole::Ordinary); ordinary.connect();
        auto full = ordinary.session.prepareAuthentication("readonly","read-private");
        rejects([&] { ordinary.session.prepareHighSecurityReturn(view,std::move(*full)); });
        require(!ordinary.session.remoteIdentity(), "Ordinary account authentication became a high-security child return");
    }
    std::cout << "Atomic child returns preserve Login/trace order, partial identity and source proof without preflight effects\n";
}
void publication(const ContentSet &content, const fs::path &base, const IcuData &data, const fs::path &root) {
    const std::vector<SessionSecurityChallenge> partial{{SecurityChallengeKind::Password,4},{SecurityChallengeKind::Cypher,1}};
    const auto selected = [&](const char *name) { return ContentSet::load({base, root / name}, &data); };
    auto view = std::make_shared<ParentView>();
    Fixture f(content, root / "final-saved", root); f.connect();
    auto &state = *f.session.state();
    const auto original = state;
    auto empty = f.session.prepareHighSecurityReview(view);
    require(empty.state().sameWorld(original), "Guest reentry changed requirements or world progress");
    f.session.commitHighSecurity(empty);
    auto denied = f.session.prepareHighSecurityFinish(view);
    require(!denied.authentication() && denied.state().sameWorld(original), "Incomplete entry produced a grant or reset");
    f.session.commitHighSecurity(denied);
    auto password = f.password("readonly", "read-private"); f.session.commitAuthentication(*password);
    auto stop = f.session.prepareSecurity(SecurityEvent::EndTrace); f.session.commitSecurity(stop);
    require(!f.session.security()->progress.tracing, "Cannot stop the fixture's initial trace");
    auto review = f.session.prepareHighSecurityReview(view, SecurityChallengeKind::Password);
    require(computer(review.state()).highSecurity->front().security == 4 &&
            computer(state).highSecurity->front().security == 10 && !f.session.security()->progress.tracing &&
            review.state().highSecurityHacks == 7, "Parent preflight leaked levels/trace/score");
    auto competing = f.session.prepareHighSecurityReview(view, SecurityChallengeKind::Password);
    f.session.commitHighSecurity(review);
    require(computer(state).highSecurity->front().security == 4 && f.session.security()->progress.tracing &&
            state.randomSeed == original.randomSeed && !f.session.remotePrincipal(), "Parent capture/trace publication differs");
    rejects([&] { f.session.commitHighSecurity(competing); });
    rejects([&] { f.session.commitHighSecurity(review); });
    {
        auto token = std::make_shared<std::atomic_bool>(false);
        auto pending = f.session.prepareHighSecurityReview(view, {}, token);
        token->store(true); rejects([&] { f.session.commitHighSecurity(pending); });
        token->store(false); rejects([&] { f.session.commitHighSecurity(pending); });
    }
    {
        auto pending = f.session.prepareHighSecurityReview(view);
        view->live = false; rejects([&] { f.session.commitHighSecurity(pending); }); view->live = true;
        rejects([&] { f.session.commitHighSecurity(pending); });
        auto dying = std::make_shared<ParentView>();
        auto expired = f.session.prepareHighSecurityReview(dying); dying.reset();
        rejects([&] { f.session.commitHighSecurity(expired); });
    }
    {
        auto pending = f.session.prepareHighSecurityReview(view);
        ++state.account.balance;
        const auto changed = state;
        rejects([&] { f.session.commitHighSecurity(pending); });
        require(state.sameWorld(changed), "Stale full-world preparation changed accepted facts");
        --state.account.balance;
    }
    auto cells = std::make_shared<View>(); auto target = f.session.openCypherTarget(cells);
    auto cypher = f.session.prepareCypherAuthentication(target); f.session.commitAuthentication(*cypher); target.close();
    auto previousPage = f.session.prepareHighSecurityReview(view, SecurityChallengeKind::Password);
    require(previousPage.state().findComputer(Test::companyInternal)->highSecurity->front().security == 1,
            "Parent capture incorrectly required an identity from the same child kind");
    auto returned = f.session.prepareHighSecurityReview(view, SecurityChallengeKind::Cypher); f.session.commitHighSecurity(returned);
    require(computer(state).highSecurity == partial, "Two child returns lost independent completion");
    {
        const auto accepted = state;
        auto token = std::make_shared<std::atomic_bool>(false);
        auto pending = f.session.prepareHighSecurityFinish(view, token);
        token->store(true); rejects([&] { f.session.commitHighSecurity(pending); });
        require(state.sameWorld(accepted) && !f.session.remotePrincipal(), "Cancelled final publication changed world or access");
        auto closed = f.session.prepareHighSecurityFinish(view);
        view->live = false; rejects([&] { f.session.commitHighSecurity(closed); }); view->live = true;
        auto stale = f.session.prepareHighSecurityFinish(view);
        ++state.highSecurityHacks.value();
        rejects([&] { f.session.commitHighSecurity(stale); }); --state.highSecurityHacks.value();
    }
    {
        Fixture other(content, root / "foreign-parent", root, {}, partial); other.connect();
        auto pending = f.session.prepareHighSecurityFinish(view);
        rejects([&] { other.session.commitHighSecurity(pending); });
        auto old = other.session.prepareHighSecurityFinish(view);
        auto home = other.session.prepareConnection({"127.0.0.1"},false,content); other.session.commitConnection(home);
        rejects([&] { other.session.commitHighSecurity(old); });
        require(other.session.state()->highSecurityHacks == 7 && !other.session.remotePrincipal(),
                "Foreign/replaced connection accepted a final grant/count");
    }
    const auto before = state;
    auto finish = f.session.prepareHighSecurityFinish(view);
    require(finish.authentication() && finish.authentication()->principal() == RemotePrincipal{"Valid",4} &&
            f.session.permitsRemote(*finish.authentication(), RemoteOperation::ReadRecords) &&
            !f.session.permitsRemote(*finish.authentication(), RemoteOperation::ReadLogs) &&
            finish.state().highSecurityHacks == 8 && state.sameWorld(before) && !f.session.remotePrincipal(),
            "Final preflight leaked state or lost readonly max aggregation");
    auto duplicate = f.session.prepareHighSecurityFinish(view);
    auto moved = std::move(finish);
    rejects([&] { f.session.commitHighSecurity(finish); });
    const auto *bank = &computer(state).records;
    f.session.commitHighSecurity(moved);
    require(state.highSecurityHacks == 8 && computer(state).highSecurity->front().security == 10 &&
            computer(state).highSecurity->back().security == 10 && f.session.remotePrincipal() &&
            f.session.remotePrincipal()->security == 4 && f.session.permitsRemote(RemoteOperation::ReadRecords) &&
            !f.session.permitsRemote(RemoteOperation::AdministerHost) && &computer(state).records == bank &&
            computer(state).records == computer(before).records,
            "Final publication lost reset, count, readonly authority or bank ownership");
    rejects([&] { f.session.commitHighSecurity(duplicate); });
    auto repeat = f.session.prepareHighSecurityFinish(view);
    require(!repeat.authentication() && repeat.state().highSecurityHacks == 8, "Repeated Proceed incremented reset challenges");
    f.session.commitHighSecurity(repeat);
    auto home = f.session.prepareConnection({"127.0.0.1"}, false, content); f.session.commitConnection(home);
    f.session.save(SessionStorage(f.home), content);
    for (const bool unknown : {false,true}) {
        Fixture score(content, root / (unknown ? "unknown-score" : "wrapped-score"), root, {}, partial); score.connect();
        auto &world = *score.session.state();
        if (unknown) world.highSecurityHacks.reset(); else world.highSecurityHacks = std::numeric_limits<std::int32_t>::max();
        auto pending = score.session.prepareHighSecurityFinish(view); score.session.commitHighSecurity(pending);
        require(unknown ? !world.highSecurityHacks : world.highSecurityHacks == std::numeric_limits<std::int32_t>::min(),
                "Final count guessed unknown history or lost native signed-32 wrap");
    }
    {
        const auto c = selected("high-denied");
        Fixture g(c, root / "denied-levels", root, {}, partial); g.connect();
        auto pending = g.session.prepareHighSecurityFinish(view);
        require(!pending.authentication() && pending.state().findComputer(Test::companyInternal)->highSecurity->front().security == 7,
                "Custom denied finish discarded its level penalty");
        g.session.commitHighSecurity(pending);
        require(computer(*g.session.state()).highSecurity->front().security == 7 && g.session.state()->highSecurityHacks == 7 &&
                !g.session.remotePrincipal(), "Denied finish published a grant/count or lost level writes");
    }
    for (const bool finishError : {false,true}) {
        const auto c = selected(finishError ? "high-finish-error" : "high-review-error");
        Fixture g(c, root / (finishError ? "finish-error" : "review-error"), root, {}, partial); g.connect();
        const auto accepted = *g.session.state();
        if (finishError) rejects([&] { g.session.prepareHighSecurityFinish(view); });
        else rejects([&] { g.session.prepareHighSecurityReview(view, SecurityChallengeKind::Password); });
        require(g.session.state()->sameWorld(accepted) && !g.session.remotePrincipal(), "Late rule failure leaked candidate writes");
    }
    {
        const auto c = selected("trace-draws");
        Fixture g(c, root / "zero-traces", root); g.connect();
        const auto accepted = *g.session.state();
        auto pending = g.session.prepareHighSecurityReview(view); g.session.commitHighSecurity(pending);
        require(g.session.state()->sameWorld(accepted), "Zero trace requests ran a fake event or consumed RNG");
    }
    {
        const auto c = ContentSet::load({base,root/"high-two-traces",root/"trace-draws"}, &data);
        Fixture g(c, root / "trace-order", root, {}, partial); g.connect();
        SessionRandom rng(g.session.state()->randomSeed);
        const auto first = rng.draw(0,INT32_MAX)%17;
        const auto second = rng.draw(0,INT32_MAX)%17;
        const auto expected = g.session.security()->progress.deadline + first + second;
        auto pending = g.session.prepareHighSecurityReview(view);
        require(pending.state().randomSeed == rng.state(), "Multiple trace requests did not consume ordered candidate draws");
        g.session.commitHighSecurity(pending);
        require(g.session.state()->randomSeed == rng.state() && g.session.security()->progress.deadline == expected,
                "Trace requests restarted from accepted progress or consumed draws at commit");
    }
    std::cout << "Checked parent capture, ordered traces, final reset/grant/count, stale scopes and custom denial passed\n";
}
void run(const fs::path &dataPath, const fs::path &base, const fs::path &root, bool restart) {
    const IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    const auto selected = [&](const char *name) { return ContentSet::load({base, root / name}, &data); };
    if (restart) {
        for (const auto name : {"default", "custom", "partial", "default-return"}) {
            const auto chosen = selected("broken-initializer");
            const auto home = root / (std::string(name) + "-saved");
            OnboardingProfile profile;
            require(OnboardingProfiles(home).load("Agent", profile).succeeded(), "Saved high-security profile missing");
            SessionStorage storage(home);
            const auto saved = storage.load(profile, chosen);
            require(bool(saved), "Saved high-security state missing");
            auto opening = prepareSession(storage, chosen, profile, {}, {}, nullptr, reader(root));
            GameSession session; session.publish(opening, chosen);
            require(encodeSessionRecord(*session.state(), chosen) == encodeSessionRecord(saved->state, chosen) &&
                        !session.remotePrincipal() && !session.permitsRemote(RemoteOperation::ReadRecords),
                    "Restore changed known facts/RNG or recreated a grant");
            auto route = session.prepareConnection({"127.0.0.1", Test::companyInternal}, true, chosen);
            session.commitConnection(route);
            const auto passwordPage = std::make_shared<Test::PasswordChildView>(&session);
            auto pending = session.prepareAuthentication("readonly", "read-private", passwordPage);
            require(bool(pending) && !session.permitsRemote(*pending, RemoteOperation::ReadRecords), "Restored account bypassed final aggregation");
            session.commitAuthentication(*pending);
            require(!session.permitsRemote(RemoteOperation::ReadRecords), "Restored password child became full access");
        }
        const auto changed = selected("high-reselected");
        const auto home = root / "final-saved";
        OnboardingProfile profile; require(OnboardingProfiles(home).load("Agent",profile).succeeded(), "Final profile missing");
        auto opening = prepareSession(SessionStorage(home),changed,profile,{}, {},nullptr,reader(root));
        GameSession restored; restored.publish(opening,changed);
        require(restored.state()->highSecurityHacks == 8 && computer(*restored.state()).highSecurity->front().security == 10 &&
                !restored.remoteIdentity(), "Saved final count/reset or disconnected authority changed on restart");
        const auto facts = *restored.state();
        require(highSecuritySatisfied(changed, SecurityChallengeKind::Password, 10) &&
                !highSecuritySatisfied(content, SecurityChallengeKind::Password, 10) && restored.state()->sameWorld(facts),
                "Restart replaced saved levels or ignored the active satisfaction provider");
        auto route = restored.prepareConnection({"127.0.0.1",Test::companyInternal},true,changed); restored.commitConnection(route);
        auto view = std::make_shared<ParentView>();
        auto pending = restored.prepareHighSecurityFinish(view); restored.commitHighSecurity(pending);
        require(restored.remotePrincipal() && *restored.remotePrincipal() == RemotePrincipal{"Changed é",5} &&
                restored.state()->highSecurityHacks == 9 && computer(*restored.state()).highSecurity->front().security == 2,
                "Restart used saved policy or reran initialization instead of selected finish");
        std::cout << "Fresh-process configuration/score/history restoration and partial-access denial passed\n";
        return;
    }
    passwordEntryProofs(content, root);
    childReturns(content, base, data, root);
    publication(content, base, data, root);
    Fixture f(content, root / "default-saved", root);
    auto &state = *f.session.state();
    require(computer(state).highSecurity == std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password,10},{SecurityChallengeKind::Cypher,10}} &&
                state.highSecurityHacks == 7 && state.randomSeed == 12345, "Missing configuration did not use selected native requirements");
    {
        auto known = state;
        computer(known).highSecurity = std::vector<SessionSecurityChallenge>{};
        const auto broken = selected("broken-initializer");
        require(prepareHighSecurityFacts(broken, known).sameWorld(known), "Known-empty requirements activated an initializer");
        computer(known).highSecurity.reset();
        rejects([&] { prepareHighSecurityFacts(broken, known); });
        bool limited = false;
        const auto limit = selected("limit-initializer");
        try { (void)prepareHighSecurityFacts(limit, known); }
        catch (const ScriptError &error) { limited = error.reason == ScriptFailure::Instructions; }
        require(limited, "Missing-configuration preparation lost the actionable VM budget reason");
        known.criminal = SessionCriminalDatabase{};
        require(prepareHighSecurityFacts(broken, known).sameWorld(known), "Known absence activated high-security initialization");
        known.criminal.reset();
        require(prepareHighSecurityFacts(broken, known).sameWorld(known), "Unknown role inferred high-security initialization from metadata");
    }
    {
        WorldAuthentication auth(content, {}, &*state.companyWorld, nullptr, &*state.criminal);
        require(auth.permits(Test::companyInternal, {"Valid",4}, RemoteOperation::ReadRecords) &&
                    !auth.permits(Test::companyInternal, {"Valid",4}, RemoteOperation::ReadLogs) &&
                    auth.permits(Test::companyInternal, {"Valid",1}, RemoteOperation::AdministerHost),
                "Criminal role lost native menu thresholds");
        require(auth.cypher(Test::companyInternal, 0) == RemotePrincipal{"Admin",1} &&
                    !auth.cypher(Test::companyInternal, 1) && !auth.cypher(Test::companyInternal, 420),
                "Default cypher authorization differs from the native unlocked-cell test");
        rejects([&] { auth.cypher(Test::companyInternal, 421); });
        auto world = state.companyWorld;
        world->computers[1].cypherDifficulty = 38;
        require(!auth.matchesWorld(world, {}, state.criminal), "Changed cypher metadata retained authority");
        world = state.companyWorld; world->computers[1].highSecurity->front().security = 4;
        require(!auth.matchesWorld(world, {}, state.criminal), "Changed challenge levels retained authority");
        require(!auth.matchesWorld(state.companyWorld, {}, SessionCriminalDatabase{}), "Changed role retained authority");
        auto role = *state.criminal; role.host = "missing";
        rejects([&] { WorldAuthentication invalid(content, {}, &*state.companyWorld, nullptr, &role); });
    }
    {
        Fixture uplink(content, root / "standalone", root, {}, {}, TargetRole::Uplink);
        uplink.connect();
        auto cells = std::make_shared<View>(); cells->remaining = 420;
        rejects([&] { uplink.session.openCypherTarget(cells); });
        auto member = uplink.session.prepareAuthentication("readonly", "read-private");
        uplink.session.commitAuthentication(*member);
        rejects([&] { uplink.session.openCypherTarget(cells); });
        auto login = uplink.session.prepareAuthentication("admin", "admin-private");
        uplink.session.commitAuthentication(*login);
        auto target = uplink.session.openCypherTarget(cells);
        require(!uplink.session.prepareCypherAuthentication(target), "An unlocked administration grid granted access");
        cells->remaining = 1;
        require(!uplink.session.prepareCypherAuthentication(target), "One unlocked administration cell granted access");
        cells->remaining = 0;
        auto stale = uplink.session.prepareCypherAuthentication(target);
        cells->remaining = 1;
        rejects([&] { uplink.session.commitAuthentication(*stale); }); cells->remaining = 0;
        auto retired = uplink.session.prepareCypherAuthentication(target); target.close();
        rejects([&] { uplink.session.commitAuthentication(*retired); });
        target = uplink.session.openCypherTarget(cells);
        auto reauthenticated = uplink.session.prepareCypherAuthentication(target);
        auto same = uplink.session.prepareAuthentication("admin", "admin-private");
        uplink.session.commitAuthentication(*same);
        rejects([&] { uplink.session.commitAuthentication(*reauthenticated); });
        const auto before = encodeSessionRecord(*uplink.session.state(), content);
        const auto security = uplink.session.security()->progress;
        target = uplink.session.openCypherTarget(cells);
        auto accepted = uplink.session.prepareCypherAuthentication(target);
        require(accepted && uplink.session.permitsRemote(*accepted, RemoteOperation::ReadLogs),
                "Administration cypher did not prepare a full scoped Logs grant");
        uplink.session.commitAuthentication(*accepted); target.close();
        require(uplink.session.remotePrincipal() && *uplink.session.remotePrincipal() == RemotePrincipal{"Admin",1} &&
                    uplink.session.permitsRemote(RemoteOperation::ReadLogs) &&
                    encodeSessionRecord(*uplink.session.state(), content) == before &&
                    uplink.session.security()->progress == security && uplink.session.state()->highSecurityHacks == 7,
                "Standalone Proceed changed saved facts/trace/RNG/score or lost its full grant");
    }
    f.connect();
    {
        Fixture other(content, root / "foreign", root); other.connect();
        auto foreignView = std::make_shared<View>();
        auto foreign = other.session.openCypherTarget(foreignView);
        const auto before = *f.session.state();
        rejects([&] { f.session.prepareCypherAuthentication(foreign); });
        require(f.session.state()->sameWorld(before), "Foreign cypher scope changed the accepted world");
    }
    const auto bank = computer(state).records;
    const auto requirements = computer(state).highSecurity;
    auto password = f.password("readonly", "read-private");
    require(bool(password) && password->principal().security == 4 &&
                !f.session.permitsRemote(*password, RemoteOperation::ReadRecords), "Password child authorized a prepared remote operation");
    f.session.commitAuthentication(*password);
    require(f.session.remoteIdentity() && !f.session.remotePrincipal() &&
                !f.session.permitsRemote(RemoteOperation::ReadRecords), "Password child authorized live records");
    auto view = std::make_shared<View>(); view->remaining = 420;
    auto target = f.session.openCypherTarget(view);
    require(!f.session.prepareCypherAuthentication(target), "Unfinished grid supplied a cypher identity");
    view->remaining = 0;
    auto cypher = f.session.prepareCypherAuthentication(target);
    require(bool(cypher) && cypher->principal() == RemotePrincipal{"Admin",1} &&
                !f.session.permitsRemote(*cypher, RemoteOperation::ReadRecords), "Cypher child authorized a prepared operation");
    view->remaining = 1;
    rejects([&] { f.session.commitAuthentication(*cypher); });
    view->remaining = 0;
    auto closed = f.session.prepareCypherAuthentication(target);
    target.close();
    rejects([&] { f.session.commitAuthentication(*closed); });
    target = f.session.openCypherTarget(view);
    auto inactive = f.session.prepareCypherAuthentication(target);
    view->live = false; rejects([&] { f.session.commitAuthentication(*inactive); }); view->live = true;
    auto accepted = f.session.prepareCypherAuthentication(target);
    f.session.commitAuthentication(*accepted);
    target.close();
    require(f.session.remoteIdentity() && f.session.remoteIdentity()->security == 1 && !f.session.remotePrincipal() &&
                !f.session.permitsRemote(RemoteOperation::ReadRecords) && computer(state).records == bank &&
                computer(state).highSecurity == requirements && state.highSecurityHacks == 7,
            "Child publication changed records/completion/score or became full access");
    {
        auto active = f.session.openCypherTarget(view);
        auto pending = f.session.prepareCypherAuthentication(active);
        auto home = f.session.prepareConnection({"127.0.0.1"}, false, content); f.session.commitConnection(home);
        rejects([&] { f.session.commitAuthentication(*pending); });
    }
    f.session.save(SessionStorage(f.home), content);
    const std::vector<SessionSecurityChallenge> partialLevels{{SecurityChallengeKind::Password,4},{SecurityChallengeKind::Cypher,1}};
    {
        Fixture academic(content, root / "academic", root, {}, partialLevels, TargetRole::Academic);
        academic.connect();
        auto login = academic.password("admin", "admin-private");
        academic.session.commitAuthentication(*login);
        require(academic.session.remoteIdentity() && !academic.session.remotePrincipal() &&
                    academic.session.academicEditAccess(content, AcademicAction::Edit) == AcademicAccess::AccessDenied,
                "A protected academic child identity escaped the shared record-edit authority gate");
    }
    {
        Fixture saved(content, root / "partial-saved", root, {}, partialLevels);
        saved.session.save(SessionStorage(saved.home), content);
    }
    {
        Fixture reset(content, root / "reset", root, {}, partialLevels);
        reset.connect();
        auto &world = *reset.session.state();
        auto partial = reset.password("readonly", "read-private"); reset.session.commitAuthentication(*partial);
        const auto old = computer(world).highSecurity;
        auto pending = reset.session.prepareSecurityReset();
        Json expected; std::ifstream(root / "reset.json") >> expected;
        const auto accounts = pending.state().findComputer(Test::companyInternal)->accounts();
        require(pending.state().randomSeed == expected.at("after").get<std::uint32_t>() &&
                    accounts[0].password == expected.at("passwords")[0][2].get<std::string>() &&
                    accounts[1].password == expected.at("passwords")[1][2].get<std::string>() &&
                    accounts[2].password == expected.at("passwords")[2][2].get<std::string>(),
                "Relocated criminal role did not rotate all three accounts with native draws");
        reset.session.commitSecurity(pending);
        require(computer(world).highSecurity == old && world.highSecurityHacks == 7 && !reset.session.remotePrincipal(),
                "Credential reset erased challenge facts/score or kept a stale child grant");
    }
    {
        const auto custom = selected("custom");
        Fixture g(custom, root / "custom-saved", root); g.connect();
        auto login = g.password("readonly", "read-private");
        require(login && login->principal().security == 7, "Selected account security was bypassed");
        g.session.commitAuthentication(*login);
        auto field = std::make_shared<View>(); field->remaining = 17;
        auto scope = g.session.openCypherTarget(field);
        auto pending = g.session.prepareCypherAuthentication(scope);
        require(pending && pending->principal() == RemotePrincipal{"Lua Cypher é",4}, "Selected role/difficulty/cypher policy was bypassed");
        g.session.commitAuthentication(*pending);
        require(!g.session.permitsRemote(RemoteOperation::ReadRecords), "Custom child bypassed final authority");
        auto home = g.session.prepareConnection({"127.0.0.1"}, false, custom); g.session.commitConnection(home);
        g.session.save(SessionStorage(g.home), custom);
    }
    for (const auto name : {"late-error","cypher-missing","cypher-double","cypher-host","cypher-budget"}) {
        const auto c = selected(name);
        WorldAuthentication invalid(c, {}, &*state.companyWorld, nullptr, &*state.criminal);
        rejects([&] { invalid.cypher(Test::companyInternal, 0); });
        require(!invalid.checkActive(), "Failed cypher policy retained authority");
    }
    for (const auto name : {"cypher-module","module-private","cypher-signature"}) {
        rejects([&] {
            const auto c = selected(name);
            WorldAuthentication invalid(c, {}, &*state.companyWorld, nullptr, &*state.criminal);
        });
    }
    {
        const auto broken = selected("late-error");
        Fixture failed(broken, root / "failed", root); failed.connect();
        auto login = failed.password("readonly", "read-private"); failed.session.commitAuthentication(*login);
        auto field = std::make_shared<View>(); auto scope = failed.session.openCypherTarget(field);
        const auto before = *failed.session.state();
        rejects([&] { failed.session.prepareCypherAuthentication(scope); });
        require(!failed.session.remotePrincipal() && failed.session.state()->sameWorld(before),
                "Failed cypher query published a world change or retained child access");
    }
    auto token = std::make_shared<std::atomic_bool>(false);
    Fixture cancelled(content, root / "cancelled", root, token); cancelled.connect();
    auto field = std::make_shared<View>(); auto scope = cancelled.session.openCypherTarget(field);
    auto pending = cancelled.session.prepareCypherAuthentication(scope); token->store(true);
    rejects([&] { cancelled.session.commitAuthentication(*pending); });
    require(!cancelled.session.remotePrincipal(), "Cancellation retained child authority");
    std::cout << "Criminal role, selected cypher/account decisions, proof lifetime and reset preservation passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try { if (argc != 5) return 2; run(argv[1],argv[2],argv[3],fs::path(argv[4]) == "restart"); return 0; }
    catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
