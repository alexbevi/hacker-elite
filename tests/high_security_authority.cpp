// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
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
enum class TargetRole { Criminal, Academic };
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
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
            auto &target = computer(state);
            target.name = "Moved Criminal Store";
            target.security = {0,10,9,{{1,1,false},{4,1,true}}};
            target.loginDifficulty = 73; target.cypherDifficulty = 37;
            target.highSecurity = requirements;
            target.records = Test::accountRecords({{"admin","admin-private",1},{"readwrite","write-private",2},{"readonly","read-private",4}});
            target.records.append({{"Name", "Agent"}, {"Convictions", "Preserved history\r\n"}});
            if (role == TargetRole::Criminal) state.criminal = SessionCriminalDatabase{Test::companyInternal};
            else {
                state.population.emplace();
                state.population->academicHost = Test::companyInternal;
                target.security.systems[1].enabled = false;
                for (const auto &record : target.records.entries())
                    for (const auto key : {"College", "University", "Other"})
                        target.records.setField(record.id, key, record.field("Password") ? "-1" : "Registered");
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
    }
};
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
    auto password = f.session.prepareAuthentication("readonly", "read-private"); f.session.commitAuthentication(*password);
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
        for (const auto name : {"default", "custom", "partial"}) {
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
            auto pending = session.prepareAuthentication("readonly", "read-private");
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
    auto password = f.session.prepareAuthentication("readonly", "read-private");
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
        auto login = academic.session.prepareAuthentication("admin", "admin-private");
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
        auto partial = reset.session.prepareAuthentication("readonly", "read-private"); reset.session.commitAuthentication(*partial);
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
        auto login = g.session.prepareAuthentication("readonly", "read-private");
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
        auto login = failed.session.prepareAuthentication("readonly", "read-private"); failed.session.commitAuthentication(*login);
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
