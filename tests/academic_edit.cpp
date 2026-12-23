// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "company_world_fixture.h"
#include <atomic>
#include <iostream>
#include <source_location>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool ok, std::string_view why) { if (!ok) throw std::runtime_error(std::string(why)); }
template<class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try { operation(); } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("academic-edit-private-marker") == std::string_view::npos,
                "Permission failure exposed script text");
        return;
    }
    throw std::runtime_error("Expected academic rejection at line " + std::to_string(at.line()));
}
constexpr RecordId dataId = 5;
const AcademicQualifications changed{"Maths      A\nPhysics      B\n", "Computing, Class 1", "Lua qualification é\r\n"};
OnboardingProfile profile(const ContentSet &content) {
    return {{"Agent", "academic-fixture-code"}, {3, true}, OnboardingProfile::Stage::GatewayConnected,
            captureOnboardingIdentity(content)};
}
struct Fixture {
    const ContentSet &content;
    fs::path home;
    GameSession session;
    OnboardingProfile owner;
    Fixture(const ContentSet &c, fs::path path, std::vector<SecuritySystemState> extraSystems = {}) : content(c), home(std::move(path)), owner(profile(c)) {
        std::cout << "Checking academic " << home.filename().string() << std::endl;
        fs::create_directory(home);
        const OnboardingProfiles profiles(home);
        auto checkpoint = owner; checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
        require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(), "Cannot create edit profile");
        auto opening = prepareSession(SessionStorage(home), content, owner, [&](ScriptCancellation token) {
            auto state = createSession(content, owner, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345), token);
            Test::addCompanyWorld(state);
            auto &computer = state.companyWorld->computers[1];
            computer.security.type = 0;
            computer.security.systems.insert(computer.security.systems.end(), extraSystems.begin(), extraSystems.end());
            computer.records = {};
            for (const auto &account : {SessionComputerAccount{"admin","code",1}, {"readwrite","rw",2},
                                        {"level3","three",3}, {"readonly","ro",4}}) computer.addAccount(account);
            require(computer.records.append({{"Name","Case Name"},{"IQ","123"},{"College","Old"},
                {"Other","Old"},{"Extra","Preserve"}}) == dataId, "Unexpected academic fixture ID");
            state.population.emplace(); state.population->academicHost = Test::companyInternal;
            return state;
        });
        session.publish(opening, content);
        session.state()->bootComplete = true;
        auto connection = session.prepareConnection({"127.0.0.1", Test::companyInternal}, true, content);
        session.commitConnection(connection);
    }
    void login(std::string_view name = "readwrite", std::string_view code = "rw") {
        auto authentication = session.prepareAuthentication(name, code);
        require(bool(authentication), "Academic fixture login rejected");
        session.commitAuthentication(*authentication);
    }
    const RecordBank &bank() const { return session.state()->findComputer(Test::companyInternal)->records; }
    std::vector<std::uint8_t> snapshot() const { return encodeSessionRecord(*session.state(), content); }
};
void verify(const SessionState &state) {
    const auto &bank = state.findComputer(Test::companyInternal)->records;
    const auto &fields = bank.find(dataId)->fields;
    require(bank.entries().size() == 5 && bank.nextId() == 6 && fields == RecordFields{
        {"Name","Case Name"},{"IQ","123"},{"College",changed.college},{"University",changed.university},
        {"Other",changed.other},{"Extra","Preserve"}}, "Academic edit lost fields, identity or raw bytes");
    require(state.findComputer(Test::companyInternal)->accounts() == std::vector<SessionComputerAccount>{
        {"admin","code",1},{"readwrite","rw",2},{"level3","three",3},{"readonly","ro",4}},
        "Academic edit changed account authority");
}
void run(const fs::path &dataPath, const fs::path &base, const fs::path &root, bool restart) {
    IcuData data(dataPath);
    const auto content = ContentSet::load({base, root / "no-offers"}, &data);
    const auto selection = [&](std::string_view name) { return ContentSet::load({base, root / "no-offers", root / name}, &data); };
    if (restart) {
        const auto replacement = selection("module");
        for (const auto name : {"saved","custom"}) {
            const auto home=root / name;
            OnboardingProfile owner;
            require(OnboardingProfiles(home).load("Agent",owner).succeeded(), "Saved edit profile was absent");
            SessionStorage storage(home);
            const auto saved = storage.load(owner, replacement);
            require(bool(saved), "Academic edit save was absent in fresh process"); verify(saved->state);
            auto opening = prepareSession(storage, replacement, owner, {});
            GameSession game; game.publish(opening, replacement); verify(*game.state());
            require(!game.remotePrincipal(), "Fresh process restored transient academic access");
        }
        std::cout << "Fresh process preserved default/custom academic fields, IDs and accounts without access-rule activation or writes\n";
        return;
    }
    for (const auto security : {0,1,2,3,4,INT32_MAX}) for (const auto proxy : {false,true}) {
        require(academicAccess(content, AcademicAction::Edit, security, proxy) ==
                    (security < 3 ? AcademicAccess::Allowed : AcademicAccess::AccessDenied), "Native edit threshold differs");
        require(academicAccess(content, AcademicAction::Commit, security, proxy) ==
                    (security >= 3 ? AcademicAccess::AccessDenied : proxy ? AcademicAccess::ProxyDenied : AcademicAccess::Allowed),
                "Native commit threshold/proxy gate differs");
    }
    for (const auto name : {"feature","schema","signature","extra-export","no-gameplay","failure","invalid","type","budget","host","module"})
        rejects([&] { academicAccess(selection(name), AcademicAction::Commit, 2, false); });
    const auto custom = selection("custom"), denied = selection("denied"), proxyDenied = selection("proxy"), fresh = selection("fresh");
    require(academicAccess(custom, AcademicAction::Commit, 4, true) == AcademicAccess::Allowed &&
                academicAccess(denied, AcademicAction::Edit, 1, false) == AcademicAccess::AccessDenied &&
                academicAccess(proxyDenied, AcademicAction::Commit, 1, false) == AcademicAccess::ProxyDenied,
            "Selected permission outcomes fell back to default");
    for (int i=0; i<2; ++i) require(academicAccess(fresh, AcademicAction::Edit, 2, false) == AcademicAccess::Allowed,
                                  "Academic permission retained module locals");
    rejects([&] { academicAccess(content, AcademicAction::Edit, -1, false); });
    rejects([&] { academicAccess(content, static_cast<AcademicAction>(99), 1, false); });
    Fixture live(content, root / "saved");
    const auto guest = live.snapshot();
    require(live.session.prepareAcademicEdit(dataId, changed, content).outcome() == AcademicAccess::AccessDenied && live.snapshot()==guest,
            "Guest changed academic data");
    live.login("readonly","ro");
    require(!live.session.permitsRemote(RemoteOperation::ReadRecords), "Native academic search threshold changed");
    auto refused = live.session.prepareAcademicEdit(dataId, changed, content);
    require(refused.outcome() == AcademicAccess::AccessDenied, "Readonly committed academic fields");
    rejects([&] { live.session.commitAcademicEdit(refused, content); });
    live.login("level3","three");
    require(live.session.permitsRemote(RemoteOperation::ReadRecords) &&
                live.session.academicEditAccess(content, AcademicAction::Edit) == AcademicAccess::AccessDenied,
            "Read/search and edit thresholds were conflated");
    live.login("admin","code");
    require(live.session.permitsRemote(RemoteOperation::ReadRecords) && live.session.permitsRemote(RemoteOperation::ReadLogs),
            "Native academic admin admission differs");
    live.login();
    require(!live.session.permitsRemote(RemoteOperation::ReadLogs), "Readwrite account received admin log access");
    const auto original = live.snapshot();
    auto pending = live.session.prepareAcademicEdit(dataId, changed, content);
    require(pending.outcome() == AcademicAccess::Allowed && live.snapshot() == original,
            "Edit preparation changed live fields"); verify(*pending.state());
    for (const auto id : {RecordId(0),RecordId(1),RecordId(999)}) rejects([&] { live.session.prepareAcademicEdit(id, changed, content); });
    for (const auto &bad : {std::string(32769,'X'),std::string("bad\0text",8),std::string("\xff",1)})
        rejects([&] { live.session.prepareAcademicEdit(dataId, {"Staged",bad,"Staged"}, content); });
    require(live.snapshot() == original, "Rejected edit published partial fields");
    for (const auto name : {"failure","invalid","module","denied"}) {
        const auto selected=selection(name);
        Fixture rejected(selected, root / (std::string("selected-")+name)); rejected.login();
        const auto before=rejected.snapshot();
        if (std::string_view(name)=="denied")
            require(rejected.session.prepareAcademicEdit(dataId, changed, selected).outcome()==AcademicAccess::AccessDenied,
                    "Selected permission denial fell back");
        else rejects([&] { rejected.session.prepareAcademicEdit(dataId, changed, selected); });
        require(rejected.snapshot()==before, "Selected denial/failure published academic state");
    }
    rejects([&] { live.session.prepareAcademicEdit(dataId, changed, custom); });
    rejects([&] { live.session.commitAcademicEdit(pending, custom); });
    require(live.snapshot()==original, "Foreign gameplay selection changed academic state");
    auto token = std::make_shared<std::atomic_bool>(false);
    auto cancelled = live.session.prepareAcademicEdit(dataId, changed, content, token);
    token->store(true);
    rejects([&] { live.session.commitAcademicEdit(cancelled, content); });
    rejects([&] { live.session.prepareAcademicEdit(dataId, changed, content, token); });
    require(live.snapshot() == original, "Cancelled edit changed live state");
    Fixture foreign(content, root / "foreign"); foreign.login();
    rejects([&] { foreign.session.commitAcademicEdit(pending, content); });
    auto staleWorld = live.session.prepareWorldUpdate();
    auto moved = std::move(pending);
    rejects([&] { live.session.commitAcademicEdit(pending, content); });
    const auto seed=live.session.state()->randomSeed;
    const auto date=live.session.state()->date;
    live.session.commitAcademicEdit(moved, content); verify(*live.session.state());
    rejects([&] { live.session.commitAcademicEdit(moved, content); });
    rejects([&] { live.session.commitSecurity(staleWorld); });
    require(live.session.remotePrincipal() && live.session.security() && live.session.permitsRemote(RemoteOperation::ReadRecords) &&
                live.session.state()->randomSeed == seed && live.session.state()->date == date,
            "Data edit revoked authority or consumed game time/RNG");
    live.session.save(SessionStorage(live.home), content);

    Fixture blocked(content, root / "blocked", {{1,5,true,false}}); blocked.login();
    require(blocked.session.academicEditAccess(content, AcademicAction::Edit) == AcademicAccess::Allowed,
            "Proxy incorrectly hid native commit control");
    const auto blockedBefore=blocked.snapshot();
    auto rejection=blocked.session.prepareAcademicEdit(dataId, changed, content);
    require(rejection.outcome()==AcademicAccess::ProxyDenied && blocked.snapshot()==blockedBefore,
            "Active Proxy did not reject commit atomically");
    rejects([&] { blocked.session.commitAcademicEdit(rejection, content); });
    Fixture allowed(custom, root / "custom", {{1,5,true,false}}); allowed.login();
    auto permitted=allowed.session.prepareAcademicEdit(dataId, changed, custom);
    allowed.session.commitAcademicEdit(permitted, custom); verify(*allowed.session.state());
    require(allowed.session.remotePrincipal(), "Custom Proxy policy lost authority");
    allowed.session.save(SessionStorage(allowed.home), custom);
    Fixture disabled(content, root / "disabled", {{1,5,false,false}}); disabled.login();
    auto disabledEdit=disabled.session.prepareAcademicEdit(dataId, changed, content);
    require(disabledEdit.outcome()==AcademicAccess::Allowed, "Disabled Proxy rejected academic commit");
    disabled.session.commitAcademicEdit(disabledEdit, content); verify(*disabled.session.state());
    const auto bypass=selection("bypass");
    Fixture bypassed(bypass,root / "bypassed",{{1,5,true,false}});bypassed.login();
    require(bypassed.session.securityComputer()->systems[1].bypassed && !bypassed.session.state()->findComputer(Test::companyInternal)->security.systems[1].bypassed,
            "Bypass fixture lost its transient/canonical boundary");
    auto bypassedEdit=bypassed.session.prepareAcademicEdit(dataId,changed,bypass);
    require(bypassedEdit.outcome()==AcademicAccess::Allowed,"Live bypassed Proxy rejected academic commit");
    bypassed.session.commitAcademicEdit(bypassedEdit,bypass);verify(*bypassed.session.state());
    Fixture mixed(bypass,root / "mixed-proxies",{{1,5,true,false},{1,1,true,false}});mixed.login();
    require(mixed.session.prepareAcademicEdit(dataId,changed,bypass).outcome()==AcademicAccess::ProxyDenied,
            "Live Proxy observation stopped at a bypassed duplicate");
    for (const auto name : {"bank","record","role","route","date","account"}) {
        Fixture stale(content, root / (std::string("stale-")+name)); stale.login();
        auto edit=stale.session.prepareAcademicEdit(dataId, changed, content);
        auto &state=*stale.session.state(); auto &bank=state.companyWorld->computers[1].records;
        if (std::string_view(name)=="bank") bank.append({{"Name","Another"}});
        if (std::string_view(name)=="record") { bank.erase(dataId); bank.append({{"Name","Case Name"}}); }
        if (std::string_view(name)=="role") state.population->academicHost=Test::companyPublic;
        if (std::string_view(name)=="route") { auto d=stale.session.prepareConnection({"127.0.0.1"},false,content);stale.session.commitConnection(d); }
        if (std::string_view(name)=="date") ++state.date;
        if (std::string_view(name)=="account") bank.setField(1,"Password","changed");
        const auto captured=stale.snapshot();
        rejects([&] { stale.session.commitAcademicEdit(edit, content); });
        require(stale.snapshot()==captured, "Stale academic publication replaced newer facts");
    }
    Fixture epoch(content,root / "stale-live-security");epoch.login();
    auto epochEdit=epoch.session.prepareAcademicEdit(dataId,changed,content);
    const auto epochBefore=epoch.snapshot();const auto access=epoch.session.remoteAccessEpoch();
    auto trace=epoch.session.prepareSecurity(SecurityEvent::EndTrace);epoch.session.commitSecurity(trace);
    require(epoch.snapshot()==epochBefore && epoch.session.remoteAccessEpoch()==access,"Transient security fixture changed durable facts or access");
    rejects([&]{epoch.session.commitAcademicEdit(epochEdit,content);});
    require(epoch.snapshot()==epochBefore,"Stale live-security edit changed canonical data");
    std::cout << "Academic permission boundaries, custom Proxy outcomes, atomic edits, stale/failed/cancelled guards and save passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4 && argc != 5) return 2;
        run(argv[1],argv[2],argv[3],argc==5);return 0;
    } catch (const std::exception &e) { std::cerr << e.what() << '\n';return 1; }
}
