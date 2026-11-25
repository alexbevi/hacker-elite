// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "company_world_fixture.h"
#include <algorithm>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr std::string_view secret = "authentication-private-key";
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template <class F> std::string rejects(F operation) {
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find(secret) == std::string_view::npos, "Credential escaped in a diagnostic");
        return error.what();
    }
    throw std::runtime_error("Expected authentication rejection");
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files files(const fs::path &root) {
    Files result;
    for (const auto &entry : fs::directory_iterator(root))
        if (entry.is_regular_file())
            result.emplace(entry.path().filename(), std::pair{Detail::readFile(entry.path(), maxSessionRecordBytes), entry.last_write_time()});
    return result;
}
struct Fixture {
    const ContentSet &content;
    fs::path home;
    GameSession session;
    OnboardingProfile profile;
    Fixture(const ContentSet &selected, fs::path directory, ScriptCancellation cancellation = {},
            std::optional<SessionCompanyWorld> company = {})
        : content(selected), home(std::move(directory)),
          profile{{"Agent", std::string(secret)}, {3, true}, OnboardingProfile::Stage::GatewaySelected,
                   captureOnboardingIdentity(content)} {
        fs::create_directory(home);
        const OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create authentication checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state = createSession(content, profile, Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345), cancellation);
        if (company) {
            Test::addCompanyWorld(state); state.companyWorld = *company;
            for (auto &owner : state.companyWorld->companies) owner.administrator = "";
        }
        state.missionBoard.emplace();
        for (const auto &mission : state.missions)
            state.missionBoard->nextMissionId = std::max(state.missionBoard->nextMissionId, std::uint64_t(mission.id) + 1);
        // Restore captured authentication facts without initial mission target creation.
        SessionStorage storage(home); storage.save(state, content);
        auto opening = prepareSession(storage, content, profile, {}, cancellation);
        session.publish(opening, content);
        session.state()->bootComplete = true;
    }
    void connect(std::string address = "128.185.0.8") {
        auto change = session.prepareConnection({"127.0.0.1", std::move(address)}, true, content);
        session.commitConnection(change);
    }
    void login() {
        auto pending = session.prepareAuthentication("Agent", secret);
        require(bool(pending) && !session.remotePrincipal(), "Preparation granted access or rejected the real agent");
        session.commitAuthentication(*pending);
        rejects([&] { session.commitAuthentication(*pending); });
    }
};
void run(const fs::path &dataPath, const fs::path &base, const fs::path &root, const fs::path &example) {
    const IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    WorldAuthentication policy(content);
    auto facts = Test::companyFacts();
    require(policy.connection("128.185.0.4", "127.0.0.1") == ConnectionOutcome::Allowed,
            "Initialized host adapter lost connection access");
    {
        SessionInitializedWorld roles;
        roles.roles.emplace(InitializedComputerRole::UplinkInternal, Test::companyInternal);
        WorldAuthentication uplink(content, {}, &facts, &roles);
        for (const auto operation : {RemoteOperation::ListFiles, RemoteOperation::ReadLogs, RemoteOperation::AdministerHost})
            require(uplink.permits(Test::companyInternal, {"Admin",1}, operation) &&
                        !uplink.permits(Test::companyInternal, {"Member",5}, operation),
                    "Uplink administration thresholds differ from native security 1");
    }
    auto privateFacts = facts;
    privateFacts.computers[1].externallyOpen = false;
    WorldAuthentication privatePolicy(content, {}, &privateFacts);
    require(privatePolicy.connection(Test::companyInternal, "127.0.0.1") == ConnectionOutcome::Private &&
                privatePolicy.connection(Test::companyInternal, Test::companyPublic) == ConnectionOutcome::Allowed,
            "Private connection ignored exact company ownership of the preceding hop");
    privateFacts.computers[1].running = false;
    WorldAuthentication offline(content, {}, &privateFacts);
    require(offline.connection(Test::companyInternal, Test::companyPublic) == ConnectionOutcome::Offline &&
                offline.connection(Test::companyInternal, "127.0.0.1") == ConnectionOutcome::Offline,
            "Offline connection did not take priority over trusted/private access");
    const auto customConnection = ContentSet::load({base, root / "connection-custom"}, &data);
    WorldAuthentication customRoute(customConnection, {}, &facts);
    require(customRoute.connection(Test::companyInternal, Test::companyPublic) == ConnectionOutcome::Offline,
            "Selected connection policy did not receive canonical endpoint companies");
    for (const auto name : {"connection-invalid", "connection-error", "connection-host"}) {
        const auto selection = ContentSet::load({base, root / name}, &data);
        WorldAuthentication broken(selection, {}, &facts);
        rejects([&] { broken.connection(Test::companyInternal, Test::companyPublic); });
        require(!broken.checkActive(), "Invalid connection outcome or account access fell back or stayed active");
    }
    facts.computers[1].records.insertSorted({{"Name", "admin"}, {"College", ""}}, "Name");
    WorldAuthentication ordinary(content, {}, &facts);
    require(ordinary.credential(Test::companyInternal, "admin", "Agent", "code") ==
                std::optional(RemoteCredential{"admin", "ordinary-private-key", 1, 45}) &&
                !ordinary.credential(Test::companyInternal, "Agent", "Agent", "code") &&
                !ordinary.credential(Test::companyPublic, "admin", "Agent", "code") &&
                ordinary.credential(Test::companyInternal, "semi;name", "Agent", "code") ==
                    std::optional(RemoteCredential{"semi;name", "semi.code", 7, 45}),
            "Canonical accounts/difficulty fell back to initialized credentials");
    require(ordinary.authenticate(Test::companyInternal, "admin", "ordinary-private-key", "Agent", "code") ==
                std::optional(RemotePrincipal{"admin", 1}) &&
                ordinary.authenticate(Test::companyInternal, "semi;name", "semi;code", "Agent", "code") ==
                    std::optional(RemotePrincipal{"semi;name", 7}) &&
                !ordinary.authenticate(Test::companyInternal, "Admin", "ordinary-private-key", "Agent", "code"),
            "Canonical account matching lost case or native sanitization semantics");
    {
        auto bankFacts = facts;
        auto &bank = bankFacts.computers[1]; bank.security.type = 8; bank.records = {};
        bank.records.append({{"Name","shared.name"},{"Password","first.code"},{"Security","3"}});
        bank.records.append({{"Name","shared.name"},{"Password","second.code"},{"Security","7"}});
        bank.records.append({{"Name","shared.name"},{"Password","second.code"},{"Security","9"}});
        WorldAuthentication aliases(content, {}, &bankFacts);
        auto retargeted = bankFacts;
        retargeted.computers[1].records.setField(1, "Account Number", "50");
        require(!aliases.matchesWorld(retargeted),
                "A changed bank account reference retained captured authentication authority");
        require(aliases.authenticate(Test::companyInternal,"shared;name","second;code","Agent","code") ==
                    std::optional(RemotePrincipal{"shared;name",7}) &&
                    aliases.authenticate(Test::companyInternal,"shared.name","first.code","Agent","code") ==
                    std::optional(RemotePrincipal{"shared.name",3}) &&
                    !aliases.authenticate(Test::companyInternal,"shared.name","wrong","Agent","code") &&
                    !aliases.authenticate(Test::companyInternal,"Shared.name","first.code","Agent","code") &&
                    aliases.credential(Test::companyInternal,"shared.name","Agent","code") ==
                    std::optional(RemoteCredential{"shared.name","first.code",3,45}),
                "Bank joint authentication or first-name credential lookup changed native match order");
        auto invalid = bankFacts; invalid.computers[1].security.type = 2;
        rejects([&] { WorldAuthentication duplicateOrdinary(content, {}, &invalid); });

        auto fileServerFacts = invalid;
        auto &fileServer = fileServerFacts.computers[1];
        fileServer.layout = ComputerLayout::FileServer;
        rejects([&] { fileServer.addAccount({"shared.name", "other.code", 3}); });
        WorldAuthentication deliveryAccounts(content, {}, &fileServerFacts);
        require(deliveryAccounts.authenticate(Test::companyInternal, "shared.name", "first.code", "Agent", "code") ==
                    std::optional(RemotePrincipal{"shared.name", 3}) &&
                    deliveryAccounts.authenticate(Test::companyInternal, "shared.name", "second.code", "Agent", "code") ==
                    std::optional(RemotePrincipal{"shared.name", 7}) &&
                    !deliveryAccounts.authenticate(Test::companyInternal, "shared.name", "wrong", "Agent", "code"),
                "File Server login did not resolve the first joint Name and Password match");

        bank.records = {};
        for (unsigned i=0;i<256;++i)
            bank.records.append({{"Name","shared.name"},{"Password",i==255?"last.code":"unmatched"},{"Security","3"}});
        WorldAuthentication capacity(content, {}, &bankFacts);
        require(capacity.authenticate(Test::companyInternal,"shared.name","last.code","Agent","code") ==
                    std::optional(RemotePrincipal{"shared.name",3}) &&
                    !capacity.authenticate(Test::companyInternal,"shared.name","wrong","Agent","code") && capacity.checkActive(),
                "Full bank credential scan exceeded its budget or missed the last joint match");
    }
    for (const auto operation : {RemoteOperation::ListFiles, RemoteOperation::ReadRecords, RemoteOperation::ListLinks})
        require(ordinary.permits(Test::companyInternal, {"reader",10}, operation) &&
                    !ordinary.permits(Test::companyInternal, {"limited",11}, operation),
                "Ordinary internal-services security thresholds differ");
    require(ordinary.permits(Test::companyInternal, {"admin",1}, RemoteOperation::AdministerHost) &&
                !ordinary.permits(Test::companyInternal, {"reader",10}, RemoteOperation::AdministerHost) &&
                !ordinary.permits(Test::companyInternal, {"admin",1}, RemoteOperation::ListMissions),
            "Ordinary host permissions leaked into Uplink service operations");
    for (const auto operation : {RemoteOperation::ReadLogs, RemoteOperation::OpenConsole})
        require(ordinary.permits(Test::companyInternal, {"admin",1}, operation) &&
                    !ordinary.permits(Test::companyInternal, {"reader",10}, operation),
                "Ordinary administrative operation thresholds differ");
    require(ordinary.matchesWorld(facts), "Unchanged account banks invalidated authentication");
    facts.computers[1].records.setField(1, "Extra", "data changed");
    require(ordinary.matchesWorld(facts), "Data-only record changes invalidated account authority");
    auto malformed = facts;
    malformed.computers[1].records.eraseField(1, "Security");
    require(!ordinary.matchesWorld(malformed), "Malformed changed account bypassed validation");
    facts.computers[1].records.setField(1, "Password", "changed");
    require(ordinary.credential(Test::companyInternal, "admin", "Agent", "code")->code == "ordinary-private-key" &&
                !ordinary.matchesWorld(facts), "Authentication borrowed mutable caller facts");
    auto invalidFacts = Test::companyFacts();
    invalidFacts.computers[1].records.setField(2, "Name", "admin");
    rejects([&] { WorldAuthentication invalid(content, {}, &invalidFacts); });
    Fixture deniedConnection(content, root / "private-connection", {}, privateFacts);
    const auto beforeConnection = encodeSessionRecord(*deniedConnection.session.state(), content);
    auto rejectedConnection = deniedConnection.session.prepareConnection(
        {"127.0.0.1", Test::companyPublic, Test::companyInternal}, true, content);
    require(rejectedConnection.outcome() == ConnectionOutcome::Offline && !rejectedConnection.connected() &&
                rejectedConnection.route() == std::vector<std::string>{"127.0.0.1"} &&
                encodeSessionRecord(*deniedConnection.session.state(), content) == beforeConnection,
            "Rejected connection changed live state during preparation or exposed a target route");
    deniedConnection.session.commitConnection(rejectedConnection);
    require(!deniedConnection.session.state()->connected && !deniedConnection.session.security(),
            "Rejected connection retained its transient security binding");
    rejects([&] { deniedConnection.session.commitConnection(rejectedConnection); });
    auto staleAdmission = deniedConnection.session.prepareConnection(
        {"127.0.0.1", Test::companyInternal}, true, content);
    deniedConnection.session.state()->companyWorld->computers[1].running = true;
    rejects([&] { deniedConnection.session.commitConnection(staleAdmission); });
    auto manualDisconnect = deniedConnection.session.prepareConnection({"127.0.0.1"}, false, content);
    deniedConnection.session.commitConnection(manualDisconnect);
    privateFacts.computers[1].running = true;
    privateFacts.computers[0].running = false;
    Fixture trustedConnection(content, root / "trusted-connection", {}, privateFacts);
    auto trusted = trustedConnection.session.prepareConnection(
        {"127.0.0.1", Test::companyPublic, Test::companyInternal}, true, content);
    require(trusted.connected() && trusted.outcome() == ConnectionOutcome::Allowed,
            "Trusted preceding hop was rejected because an intermediate computer was offline");
    auto untrustedLastHop = trustedConnection.session.prepareConnection(
        {"127.0.0.1", Test::companyPublic, "234.773.0.666", Test::companyInternal}, true, content);
    require(!untrustedLastHop.connected() && untrustedLastHop.outcome() == ConnectionOutcome::Private,
            "Private connection trusted an earlier route entry instead of the immediate preceding hop");
    Fixture generated(content, root / "ordinary", {}, Test::companyFacts());
    generated.session.state()->codes = {{Test::companyInternal, "NAME:'admin', CODE:'forged'"},
        {Test::companyInternal, "NAME:'reader', CODE:'read-code'"},
        {Test::companyInternal, "NAME:'semi.name', CODE:'semi.code'"}};
    auto companyConnection = generated.session.prepareConnection({"127.0.0.1", Test::companyPublic, Test::companyInternal}, true, content);
    generated.session.commitConnection(companyConnection);
    auto companyTrace = generated.session.prepareSecurity(SecurityEvent::PasswordTarget);
    require(companyTrace.accounts() == std::vector<std::int32_t>{-1,-1,7},
            "Trace account lookup did not validate canonical credentials and choose lowest security");
    auto companyLogin = generated.session.prepareAuthentication("admin", "ordinary-private-key");
    require(bool(companyLogin), "Canonical account did not authenticate through GameSession");
    generated.session.commitAuthentication(*companyLogin);
    require(generated.session.remotePrincipal() && generated.session.security()->progress.tracing &&
                generated.session.prepareRemoteFileTarget({}).outcome() == FileTargetOutcome::NoTarget,
            "Canonical login did not start native admin trace or authorize its real file bank");
    auto staleCompanyLogin = generated.session.prepareAuthentication("admin", "ordinary-private-key");
    auto staleCompanySecurity = generated.session.prepareSecurity(SecurityEvent::PasswordTarget);
    generated.session.state()->companyWorld->computers[1].records.setField(1, "Password", "changed");
    rejects([&] { generated.session.commitAuthentication(*staleCompanyLogin); });
    rejects([&] { generated.session.commitSecurity(staleCompanySecurity); });
    require(!generated.session.remotePrincipal() && !generated.session.security(), "Changed facts retained a stale authority");
    auto overlap = Test::companyFacts();
    overlap.computers[1].address = "128.185.0.4";
    WorldAuthentication replacedAdapter(content, {}, &overlap);
    require(!replacedAdapter.authenticate("128.185.0.4", "admin", "rosebud", "Agent", "code") &&
                replacedAdapter.authenticate("128.185.0.4", "admin", "ordinary-private-key", "Agent", "code"),
            "Known canonical record bank fell back to the fixed test-machine account");
    const auto changedPolicy = ContentSet::load({base, root / "canonical-custom"}, &data);
    WorldAuthentication changed(changedPolicy, {}, &overlap);
    require(changed.credential("128.185.0.4", "admin", "Agent", "code") ==
                std::optional(RemoteCredential{"admin", "ordinary-private-key", 9, 50}),
            "Selected replacement could not use canonical account observations");
    for (const auto name : {"canonical-index", "canonical-error", "canonical-host-phase"}) {
        const auto selection = ContentSet::load({base, root / name}, &data);
        WorldAuthentication broken(selection, {}, &overlap);
        const auto error = name == std::string_view("canonical-host-phase")
            ? rejects([&] { broken.permits("128.185.0.4", {"admin",1}, RemoteOperation::ListFiles); })
            : rejects([&] { broken.credential("128.185.0.4", "admin", "Agent", "code"); });
        require(!broken.checkActive() && error.find("ordinary-private-key") == error.npos,
                "Invalid canonical query fell back or leaked stored credentials");
    }
    for (const auto &[name, code] : std::array{
             std::pair{"Agent", "wrong"}, std::pair{"agent", "code"},
             std::pair{"Agent ", "code"}, std::pair{"Agent", "Code"}})
        require(!policy.authenticate("128.185.0.8", name, code, "Agent", "code"), "Credential matching folded or trimmed input");
    const auto principal = policy.authenticate("128.185.0.8", "Agent", "code", "Agent", "code");
    require(principal == std::optional(RemotePrincipal{"Agent",5}), "Native registered-agent security differs");
    require(!policy.authenticate("234.773.0.666", "Agent", "code", "Agent", "code"), "Default rule authenticated an unsupported record bank");
    const auto credential = policy.credential("128.185.0.8", "Agent", "Agent", "code");
    require(credential == std::optional(RemoteCredential{"Agent", "code", 5, 300}), "Internal account query differs from authentication");
    require(policy.credential("128.185.0.4", "admin", "Agent", "code") ==
                std::optional(RemoteCredential{"admin", "rosebud", 1, 30}), "Native test-machine credential/difficulty differs");
    require(!policy.credential("128.185.0.4", "Agent", "Agent", "code") &&
                !policy.credential("unknown", "admin", "Agent", "code") && policy.checkActive(),
            "Missing account query fell back or retired authentication");
    const auto utf8 = policy.credential("128.185.0.8", "Agént", "Agént", "clé");
    require(utf8 && policy.authenticate("128.185.0.8", utf8->name, utf8->code, "Agént", "clé"),
            "Credential query did not share UTF-8 account definitions with authentication");
    const auto sanitized = policy.authenticate("128.185.0.8", "Agent", "a;b", "Agent", "a.b");
    require(bool(sanitized) && !policy.authenticate("128.185.0.8", "Agent", "a;b", "Agent", "a;b"), "Semicolon sanitization lost native asymmetry");
    const auto longName = std::string(127, 'a'), longCode = std::string(63, 'b');
    require(bool(policy.authenticate("128.185.0.8", longName + "tail", longCode + "tail", longName, longCode)), "Native credential truncation changed");
    require(bool(policy.authenticate("128.185.0.8", "Agént", "clé", "Agént", "clé")), "UTF-8 credentials were compared through display text");
    for (const auto operation : {RemoteOperation::ReadNews, RemoteOperation::ListMissions, RemoteOperation::PurchaseSoftware,
                                 RemoteOperation::PurchaseHardware, RemoteOperation::ExchangeGateway, RemoteOperation::ReadRankings, RemoteOperation::ReadHelp})
        require(policy.permits("128.185.0.8", *principal, operation), "Ordinary agent lost native menu eligibility");
    require(!policy.permits("128.185.0.8", *principal, RemoteOperation::AdministerHost) &&
                policy.permits("128.185.0.8", {"admin",1}, RemoteOperation::AdministerHost), "Native security threshold direction changed");
    const auto administrator = policy.authenticate("128.185.0.4", "admin", "rosebud", "Agent", "code");
    require(administrator == std::optional(RemotePrincipal{"admin",1}), "Native test-machine account differs");
    require(!policy.authenticate("128.185.0.4", "Agent", "code", "Agent", "code") &&
                !policy.authenticate("128.185.0.4", "Admin", "rosebud", "Agent", "code") &&
                !policy.authenticate("128.185.0.4", "admin", "Rosebud", "Agent", "code"),
            "Test-machine authentication used the agent record or folded credentials");
    for (const auto operation : {RemoteOperation::ListFiles, RemoteOperation::ReadLogs, RemoteOperation::OpenConsole}) {
        require(policy.permits("128.185.0.4", *administrator, operation) &&
                    policy.permits("128.185.0.4", {"admin",10}, operation) &&
                    !policy.permits("128.185.0.4", {"admin",11}, operation) &&
                    policy.permits("128.185.0.8", *administrator, operation) == (operation != RemoteOperation::OpenConsole),
                "Test-machine operations lost native thresholds or leaked across hosts");
    }
    require(!policy.permits("128.185.0.4", *administrator, RemoteOperation::ReadNews),
            "Internal Services operation leaked into the test machine");
    rejects([&] { policy.permits("128.185.0.8", *principal, static_cast<RemoteOperation>(99)); });
    rejects([&] { policy.authenticate("128.185.0.8", std::string("a\0b",3), "", "Agent", "code"); });
    require(policy.checkActive(), "Invalid caller input poisoned authentication");

    Fixture live(content, root / "live"), foreign(content, root / "foreign");
    rejects([&] { live.session.prepareAuthentication("Agent", secret); });
    require(!live.session.permitsRemote(RemoteOperation::ReadHelp), "Guest received an authenticated operation");
    rejects([&] { live.session.prepareConnection({"127.0.0.1", "unknown"}, true, content); });
    live.connect(); foreign.connect();
    live.session.state()->codes = {{"128.185.0.8", "NAME:'Agent', CODE:'forged'"}};
    require(!live.session.prepareAuthentication("Agent", "forged"), "Known-code text became an account record");
    auto pending = live.session.prepareAuthentication("Agent", secret);
    require(bool(pending) && !live.session.remotePrincipal(), "Prepared authentication became live");
    require(live.session.permitsRemote(*pending,RemoteOperation::ReadHelp) &&
                !live.session.permitsRemote(*pending,RemoteOperation::AdministerHost) && !live.session.remotePrincipal(),
            "Permission preflight published access or changed native thresholds");
    rejects([&] { foreign.session.permitsRemote(*pending,RemoteOperation::ReadHelp); });
    rejects([&] { foreign.session.commitAuthentication(*pending); });
    auto moved = std::move(*pending);
    rejects([&] { live.session.commitAuthentication(*pending); });
    const auto before = encodeSessionRecord(*live.session.state(), content);
    const auto disk = files(live.home);
    live.session.commitAuthentication(moved);
    require(live.session.remotePrincipal()->security == 5 && live.session.permitsRemote(RemoteOperation::ReadHelp) &&
                !live.session.permitsRemote(RemoteOperation::AdministerHost), "Committed principal does not own native permissions");
    require(!live.session.prepareAuthentication("Agent", "wrong") && live.session.remotePrincipal(), "Denied credentials removed a valid same-connection grant");
    require(encodeSessionRecord(*live.session.state(), content) == before && files(live.home) == disk, "Authentication rewrote world or storage");
    auto superseded = live.session.prepareAuthentication("Agent", secret);
    auto latest = live.session.prepareAuthentication("Agent", secret);
    live.session.commitAuthentication(*latest);
    rejects([&] { live.session.commitAuthentication(*superseded); });
    auto old = live.session.prepareAuthentication("Agent", secret);
    auto reconnect = live.session.prepareConnection(live.session.state()->route, true, content);
    live.session.commitConnection(reconnect);
    require(!live.session.remotePrincipal(), "Same-route reconnect kept access");
    rejects([&] { live.session.commitConnection(reconnect); });
    rejects([&] { live.session.commitAuthentication(*old); });
    rejects([&] { live.session.permitsRemote(*old,RemoteOperation::ReadHelp); });
    live.login();
    auto staleConnection = live.session.prepareConnection({"127.0.0.1"}, false, content);
    rejects([&] { foreign.session.commitConnection(staleConnection); });
    auto newLogin = live.session.prepareAuthentication("Agent", secret);
    live.session.commitAuthentication(*newLogin);
    rejects([&] { live.session.commitConnection(staleConnection); });
    require(live.session.remotePrincipal(), "Stale connection publication revoked current access");
    live.session.save(SessionStorage(live.home), content);
    require(live.session.remotePrincipal(), "Ordinary save revoked a live grant");
    auto opening = prepareSession(SessionStorage(live.home), content, live.profile, {});
    auto staleLogin = live.session.prepareAuthentication("Agent", secret);
    live.session.save(SessionStorage(live.home), content);
    rejects([&] { live.session.publish(opening, content); });
    require(live.session.remotePrincipal(), "Failed restore revoked live access");
    opening = prepareSession(SessionStorage(live.home), content, live.profile, {});
    const auto saved = files(live.home);
    live.session.publish(opening, content);
    require(!live.session.remotePrincipal() && !live.session.state()->connected && files(live.home) == saved, "Restore retained access or rewrote storage");
    rejects([&] { live.session.commitAuthentication(*staleLogin); });
    live.connect(); live.login();
    auto disconnect = live.session.prepareConnection({"127.0.0.1"}, false, content);
    live.session.commitConnection(disconnect);
    require(!live.session.remotePrincipal() && !live.session.permitsRemote(RemoteOperation::ReadHelp), "Disconnect retained access");
    live.connect(); live.login();
    live.session.state()->profile.registration.password = "changed";
    require(!live.session.remotePrincipal(), "Changed account snapshot retained access");
    foreign.login();
    const auto failedOpening = ContentSet::load({base, root / "module-error"}, &data);
    const auto foreignDisk = files(foreign.home);
    rejects([&] { (void)prepareSession(SessionStorage(foreign.home), failedOpening, foreign.profile, {}); });
    require(foreign.session.remotePrincipal() && files(foreign.home) == foreignDisk,
            "Failed provider preparation changed live ownership or storage");
    Fixture changing(content, root / "changing-host");
    changing.connect(); changing.login();
    auto wrongHost = changing.session.prepareAuthentication("Agent", secret);
    changing.session.state()->route.back() = "234.773.0.666";
    rejects([&] { changing.session.commitAuthentication(*wrongHost); });
    require(!changing.session.remotePrincipal(), "Changed remote host retained access");
    Fixture loggingOff(content, root / "logging-off");
    loggingOff.connect(); loggingOff.login();
    fs::create_directory(loggingOff.home / "Agent.state1");
    rejects([&] { loggingOff.session.logoff(SessionStorage(loggingOff.home), content); });
    require(loggingOff.session.remotePrincipal(), "Failed logoff revoked access before storage committed");
    fs::remove(loggingOff.home / "Agent.state1");
    loggingOff.session.logoff(SessionStorage(loggingOff.home), content);
    require(!loggingOff.session.remotePrincipal(), "Successful logoff retained access");

    const auto custom = ContentSet::load({base, example}, &data);
    WorldAuthentication customAccounts(custom);
    require(customAccounts.credential("128.185.0.4", "tester", "Agent", "code") ==
                std::optional(RemoteCredential{"tester", "practice", 7, 30}) &&
                !customAccounts.credential("128.185.0.4", "admin", "Agent", "code"),
            "Custom account query fell back to default credentials");
    const auto customAccount = customAccounts.credential("128.185.0.8", "Agent", "Agent", "code");
    require(customAccount && customAccount->security == 8 &&
                customAccounts.authenticate("128.185.0.8", customAccount->name, customAccount->code, "Agent", "code"),
            "Custom query and authentication used different account definitions");
    Fixture replacement(custom, root / "custom");
    replacement.connect(); replacement.login();
    require(replacement.session.remotePrincipal()->security == 8 &&
                replacement.session.permitsRemote(RemoteOperation::PurchaseSoftware) &&
                !replacement.session.permitsRemote(RemoteOperation::PurchaseHardware), "Custom authentication/permission did not replace the default rule");
    for (const auto variant : {"partial", "duplicate", "missing", "bad-name", "bad-level", "wrong-result", "budget", "permission-error", "permission-host", "denied"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        Fixture invalid(selected, root / (std::string(variant) + "-live"));
        // Exercise login failure separately from the connection's account query.
        invalid.session.state()->codes.clear();
        invalid.connect();
        const auto original = encodeSessionRecord(*invalid.session.state(), selected);
        const auto savedFiles = files(invalid.home);
        if (std::string_view(variant) == "denied") {
            require(!invalid.session.prepareAuthentication("Agent", secret), "Custom denial silently fell back");
        } else if (std::string_view(variant).starts_with("permission-")) {
            invalid.login();
            const auto diagnostic = rejects([&] { invalid.session.permitsRemote(RemoteOperation::ReadHelp); });
            require(diagnostic.find("org.example.flow:authentication") != diagnostic.npos,
                    "Permission failure omitted its selected provider");
            require(!invalid.session.remotePrincipal(), "Failed permission rule kept a grant");
        } else {
            const auto diagnostic = rejects([&] { invalid.session.prepareAuthentication("Agent", secret); });
            require(diagnostic.find("org.example.flow:authentication") != diagnostic.npos,
                    "Authentication failure omitted its selected provider");
            rejects([&] { invalid.session.prepareAuthentication("Agent", secret); });
            require(!invalid.session.remotePrincipal(), "Failed login published partial access");
        }
        require(encodeSessionRecord(*invalid.session.state(), selected) == original && files(invalid.home) == savedFiles, "Provider failure changed world/storage");
        require(invalid.session.tasks()->active(), "Authentication failure retired unrelated task policy");
    }
    for (const auto variant : {"feature", "schema", "signature", "requires", "retired-v3", "retired-v4", "retired-v5", "retired-v6", "retired-v7", "retired-v8", "retired-v9"})
        rejects([&] { const auto invalid = ContentSet::load({base,root/variant}, &data); WorldAuthentication broken(invalid); });
    const auto cancellation = std::make_shared<std::atomic_bool>(false);
    Fixture cancelled(content, root / "cancelled", cancellation);
    cancelled.connect(); cancelled.login();
    auto cancelledLogin = cancelled.session.prepareAuthentication("Agent", secret);
    cancellation->store(true);
    require(!cancelled.session.remotePrincipal(), "Cancellation kept access");
    cancellation->store(false);
    rejects([&] { cancelled.session.commitAuthentication(*cancelledLogin); });
    rejects([&] { cancelled.session.prepareAuthentication("Agent", secret); });
    replacement.session.reset();
    require(!replacement.session.remotePrincipal(), "Reset retained access");
    std::cout << "Default/custom authentication, checked connection/grant publication, failure atomicity and save/restore passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5) return 2;
        run(fs::path(argv[1]),fs::path(argv[2]),fs::path(argv[3]),fs::path(argv[4]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
