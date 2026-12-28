// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "company_world_fixture.h"
#include "game/computer_activity.h"
#include "game/game_session.h"
#include "game/initialized_computers.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <array>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected initialized-authority rejection");
}
SessionComputer &computer(SessionState &state, std::string_view address = "128.185.0.8") {
    auto &values = state.companyWorld->computers;
    return *std::ranges::find(values, address, &SessionComputer::address);
}
struct FixtureOptions { bool disabled = false; };
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
    Fixture(const ContentSet &selected, fs::path path, FixtureOptions options = {})
        : content(selected), home(std::move(path)), profile{{"Agent", "initialized-authority-key"}, {3, true},
          OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)} {
        fs::create_directory(home); OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create authority profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(SessionStorage(home), content, profile, [&](ScriptCancellation token) {
            auto state = createSession(content, profile, Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345), token);
            Test::addCompanyWorld(state);
            state = prepareInitializedComputers(content, state, [](auto) { return std::vector<std::uint8_t>{'a','b','c','\n'}; }, true, token);
            if (options.disabled) {
                computer(state).security.systems[0].enabled = false;
                computer(state, state.account.bank).security.systems[0].enabled = false;
            }
            return state;
        });
        session.publish(opening, content); session.state()->bootComplete = true;
        // Defer other phases so breach checks and restart retain a complete queue.
        auto &state = *session.state();
        for (auto &event : state.worldSchedule->events) if (!isStatelessPackEvent(event, "hacker-elite", "security-reset")) {
            event.date = state.date + 100 * 28800;
            if (worldEventKind(event) == WorldEventKind::LoanInterest) state.loanInterestNext = event.date;
        }
        std::ranges::sort(state.worldSchedule->events, [](const auto &a, const auto &b) {
            return a.date != b.date ? a.date < b.date : a.sequence < b.sequence;
        });
    }
    void connect(std::string address = "128.185.0.8", bool bankHop = false) {
        std::vector<std::string> route{"127.0.0.1"};
        if (bankHop) route.push_back(session.state()->account.bank);
        route.push_back(std::move(address));
        auto change = session.prepareConnection(std::move(route), true, content); session.commitConnection(change);
    }
    void login() {
        auto change = session.prepareAuthentication("Agent", profile.registration.password);
        require(change.has_value(), "Canonical member login failed"); session.commitAuthentication(*change);
    }
    void disable() {
        const std::array<std::size_t,1> indices{0};
        auto change = session.prepareSystemDisable({indices, false}); session.commitSecurity(change);
    }
};
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    IcuData icu(data); const auto content = ContentSet::load({base}, &icu);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    if (restart) {
        const auto changed = selected("module-error");
        OnboardingProfile profile;
        require(OnboardingProfiles(root / "default").load("Agent", profile).succeeded(), "Cannot load authority profile");
        const SessionStorage storage(root / "default"); const auto loaded = storage.load(profile, changed);
        auto opening = prepareSession(storage, changed, profile, {});
        require(loaded && encodeSessionRecord(*opening.state(), changed) == loaded->record,
                "Fresh authority opening changed roles/banks/RNG or invoked missing initialization");
        GameSession session; session.publish(opening, changed);
        auto connection = session.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, changed); session.commitConnection(connection);
        auto login = session.prepareAuthentication("Agent", profile.registration.password);
        require(login.has_value(), "Fresh canonical member authority was lost"); session.commitAuthentication(*login);
        require(session.permitsRemote(RemoteOperation::ListMissions), "Fresh TYPE-0 Internal role became a generic record service");
        std::cout << "Fresh process retained canonical initialized authority without rewriting records\n"; return;
    }
    Fixture f(content, root / "default");
    auto &state = *f.session.state();
    WorldAuthentication authority(content, {}, &*state.companyWorld, &*state.initializedWorld);
    const auto customer=authority.credential(state.account.bank,std::to_string(state.account.number),"Agent","wrong");
    require(customer && customer->difficulty==100 && customer->security==3 && customer->code==f.profile.registration.password,
            "Canonical bank credential query lost native customer UserID difficulty");
    auto older=state;computer(older,older.account.bank).loginDifficulty=0;
    WorldAuthentication olderAuthority(content,{},&*older.companyWorld,&*older.initializedWorld);
    const auto olderCustomer=olderAuthority.credential(older.account.bank,std::to_string(older.account.number),"Agent","wrong");
    require(olderCustomer && olderCustomer->difficulty==0,
            "Canonical bank credential query replaced older saved difficulty");
    require(authority.authenticate("128.185.0.8", "Agent", f.profile.registration.password, "different", "wrong") ==
                std::optional(RemotePrincipal{"Agent",5}) &&
                authority.credential("128.185.0.8", "admin", "Agent", "wrong")->code == computer(state).accounts()[0].password &&
                authority.authenticate(state.account.bank, std::to_string(state.account.number), f.profile.registration.password, "Agent", "wrong") ==
                    std::optional(RemotePrincipal{std::to_string(state.account.number),3}) &&
                !authority.authenticate("128.185.0.8", "Guest", "", "Guest", "") &&
                !authority.credential(state.account.bank, "admin", "Agent", "wrong"),
            "Initialized credentials used profile/Guest/admin fallback instead of canonical records");
    require(authority.permits("128.185.0.8", {"Agent",5}, RemoteOperation::ListMissions) &&
                !authority.permits("128.185.0.8", {"Agent",5}, RemoteOperation::ReadRecords) &&
                authority.permits("128.185.0.4", {"admin",1}, RemoteOperation::ListFiles),
            "Native fixed TYPE-0 service roles lost their permissions");
    auto mapped = *state.initializedWorld;
    mapped.roles[InitializedComputerRole::UplinkInternal] = Test::companyInternal;
    WorldAuthentication relocated(content, {}, &*state.companyWorld, &mapped);
    require(relocated.permits(Test::companyInternal, {"admin",1}, RemoteOperation::ListMissions) &&
                !relocated.permits("128.185.0.8", {"Agent",5}, RemoteOperation::ListMissions) &&
                !authority.matchesWorld(state.companyWorld, mapped), "Roles were inferred from fixed IPs or borrowed mutable state");
    SessionInitializedWorld absent;
    WorldAuthentication noAdapters(content, {}, nullptr, &absent);
    require(!noAdapters.authenticate("128.185.0.8", "Agent", f.profile.registration.password, "Agent", f.profile.registration.password) &&
                !noAdapters.credential("128.185.0.4", "admin", "Agent", "code") &&
                !noAdapters.permits("128.185.0.8", {"Agent",5}, RemoteOperation::ListMissions),
            "Known-empty preparation revived a legacy authentication adapter");
    WorldSecurity security(content);
    require(!security.describe("128.185.0.8", state.account.bank, nullptr, {.known=true}) &&
                !security.describe("128.185.0.4", state.account.bank, nullptr, {.known=true}) &&
                !security.describe(state.account.bank, state.account.bank, nullptr, {.known=true}),
            "Known absence revived a legacy security description");
    const auto customSecurity = selected("security-roles"); WorldSecurity roleSecurity(customSecurity);
    const auto &canonical = computer(state).security;
    require(roleSecurity.describe("128.185.0.8", state.account.bank, &canonical, {true,"uplink-internal"})->speed == canonical.speed+11 &&
                roleSecurity.describe("128.185.0.8", state.account.bank, &canonical)->speed == canonical.speed,
            "Selected security description did not observe initialized phase/role");
    const auto customAuth = selected("auth-roles"); WorldAuthentication roleAuth(customAuth, {}, &*state.companyWorld, &*state.initializedWorld);
    require(roleAuth.permits("128.185.0.8", {"Agent",5}, RemoteOperation::ReadRecords) &&
                !roleAuth.permits("128.185.0.8", {"Agent",5}, RemoteOperation::ListMissions), "Selected authentication role policy was bypassed");
    const auto customConnection = selected("connection-roles");
    WorldAuthentication roleConnection(customConnection, {}, &*state.companyWorld, &*state.initializedWorld);
    require(roleConnection.connection("128.185.0.8", "127.0.0.1") == ConnectionOutcome::Private &&
                roleConnection.connection(state.account.bank, "127.0.0.1") == ConnectionOutcome::Allowed,
            "Selected connection policy did not receive the target initialized role");
    f.connect("128.185.0.8", true); f.login();
    auto observed = f.session.prepareSecurity(SecurityEvent::TraceRequest);
    require(observed.accounts() == std::vector<std::int32_t>{-1,3,5}, "HasAccount route facts lost customer/member security or invented a gateway account");
    const auto bank = computer(state).records;
    const auto *identity = &computer(state).records;
    f.disable();
    require(!f.session.securityComputer()->systems[0].enabled && !computer(state).security.systems[0].enabled &&
                f.session.remotePrincipal() && f.session.permitsRemote(RemoteOperation::ListMissions),
            "Initialized flag publication detached security, credentials or permissions");
    const auto reset = std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::SecurityReset))->date;
    state.date = reset+1; state.worldNextUpdate=reset;
    const auto activitySeed = prepareComputerActivity(content, state, state.randomSeed).randomSeed();
    auto sweep = f.session.prepareWorldUpdate();
    require(sweep.state().randomSeed == activitySeed, "Fixed-service reset changed RNG beyond computer activity");
    require(sweep.lostLogins().empty() &&
                sweep.state().findComputer("128.185.0.8")->records == bank &&
                sweep.state().findComputer("128.185.0.8")->security.systems[0].enabled,
            "Fixed-service breach reset rotated credentials or lost canonical re-enablement");
    f.session.commitSecurity(sweep);
    require(f.session.securityComputer()->systems[0].enabled && &computer(state).records == identity &&
                computer(state).records == bank && f.session.remotePrincipal(), "Reset publication replaced bank identity or retired valid fixed-service access");
    f.disable();
    auto trace = f.session.prepareSecurity(SecurityEvent::TraceRequest); f.session.commitSecurity(trace);
    state.date += 3;
    auto tick = f.session.prepareWorldUpdate(); f.session.commitSecurity(tick);
    require(f.session.security()->progress.cursor == 1, "Exposed disconnect fixture did not advance one route hop");
    const auto beforeDisconnect = state.randomSeed;
    auto disconnect = f.session.prepareConnection({"127.0.0.1"}, false, content);
    require(disconnect.lostLogins().empty() && disconnect.state()->findComputer("128.185.0.8")->security.systems[0].enabled &&
                disconnect.state()->randomSeed == beforeDisconnect, "Exposed fixed-service disconnect rotated credentials or omitted re-enablement");
    f.session.commitConnection(disconnect);
    require(computer(state).records == bank && &computer(state).records == identity, "Disconnect changed initialized record-bank ownership");
    f.connect(); f.login();
    auto pending = f.session.prepareAuthentication("Agent", f.profile.registration.password);
    const auto roles = state.initializedWorld;
    state.initializedWorld->roles.erase(InitializedComputerRole::UplinkInternal);
    require(!f.session.remotePrincipal() && !f.session.securityComputer(), "Changed role authority retained an accepted login/security view");
    rejects([&] { f.session.commitAuthentication(*pending); });
    state.initializedWorld = roles;
    require(!f.session.remotePrincipal(), "Restoring stale role bytes resurrected access");
    f.login();
    auto home = f.session.prepareConnection({"127.0.0.1"}, false, content); f.session.commitConnection(home);
    f.session.save(SessionStorage(f.home), content);
    const auto chosen = selected("reset-roles"); Fixture customReset(chosen, root / "custom-reset", {.disabled=true});
    auto &custom = *customReset.session.state(); custom.date += 1; custom.worldNextUpdate=custom.date-1;
    auto change = customReset.session.prepareWorldUpdate(); customReset.session.commitSecurity(change);
    require(computer(custom).security.systems[0].enabled && !computer(custom, custom.account.bank).security.systems[0].enabled,
            "Selected reset could not distinguish canonical initialized roles or fell back to default");
    std::cout << "Canonical initialized authentication/role permissions, HasAccount, selected descriptions/resets, publication and stale authority passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try { if(argc!=4 && argc!=5)return 2; run(argv[1],argv[2],argv[3],argc==5); return 0; }
    catch(const std::exception &e) { std::cerr<<e.what()<<'\n'; return 1; }
}
