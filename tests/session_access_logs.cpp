// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_limits.h"
#include "company_world_fixture.h"
#include "access_log_fixture.h"
#include "content/sha256.h"
#include "debug/log.h"
#include "game/access_log_rule.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "game/session_files.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <source_location>
#include <tuple>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template<class F> void rejects(F action, std::source_location where = std::source_location::current()) {
    try { action(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find("access-log-private-body") == std::string_view::npos,
                "Provider payload escaped an access-log failure");
        return;
    }
    throw std::runtime_error("Expected access-log rejection at " + std::to_string(where.line()));
}
SessionComputer &computer(SessionState &state, std::string_view address = Test::companyInternal) {
    return *std::ranges::find(state.companyWorld->computers, address, &SessionComputer::address);
}
const AccessLogBank &bank(const SessionState &state, std::string_view address = Test::companyInternal) {
    return *state.findComputer(address)->logs;
}
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
    Fixture(const ContentSet &selected, const fs::path &path, bool offline = false) : content(selected), home(path),
        profile{{"Agent", "access-log-owner-key"}, {3, true}, OnboardingProfile::Stage::GatewaySelected,
                captureOnboardingIdentity(content)} {
        fs::create_directories(home);
        OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create log profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const auto fixture = [&] {
            auto state = createSession(content, profile, Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},
                                       SessionRandom(12345));
            Test::addCompanyWorld(state);
            computer(state).security.action = 1;
            computer(state).running = !offline;
            state.companyWorld->computers.push_back({"127.0.0.1", "Fixture Gateway", "Fixture Company", {16,0,0,{}},0,true,true,{}});
            state.initializedWorld.emplace();
            state.initializedWorld->roles.emplace(InitializedComputerRole::Gateway, "127.0.0.1");
            std::ranges::find(state.hosts, "127.0.0.1", &SessionHost::address)->targetable = true;
            return prepareRemoteFiles(content, state);
        };
        // Evidence checks open captured computers without new-world mission factories.
        auto captured=fixture();SessionStorage storage(home);storage.save(captured,content);
        auto opening = prepareSession(storage, content, profile, {});
        session.publish(opening, content);
        session.state()->bootComplete = true;
        for (auto &event : session.state()->worldSchedule->events) event.date += 100000;
        *session.state()->loanInterestNext += 100000;
        for (const auto &c : session.state()->companyWorld->computers)
            require(c.logs && c.logs->entries().empty(), "Opening did not capture an empty canonical bank");
    }
    auto record() const { return encodeSessionRecord(*session.state(), content); }
    void connect() {
        auto change = session.prepareConnection({"127.0.0.1", Test::companyPublic, Test::companyInternal}, true, content);
        session.commitConnection(change);
    }
    void disconnect() {
        auto change = session.prepareConnection({"127.0.0.1"}, false, content); session.commitConnection(change);
    }
};
void vectors(SessionState state, const ContentSet &content) {
    state.connected = true; state.route = {"127.0.0.1", Test::companyPublic, Test::companyInternal};
    const auto date = state.date;
    for (const auto age : {299, 300, 301}) {
        auto trial = state;
        AccessLog connection{date - std::uint32_t(age), Test::companyPublic, "PLAYER", 2, 0, {}};
        auto original = connection;
        original.date = date - 450;
        original.source = "different-source";
        computer(trial).logs = AccessLogBank::restore({{connection, original}, {{}, connection}});
        AccessLogRule rule(content);
        require(rule.evaluate(trial, AccessLogEvent::Disconnect, {.tracing=true}), "Canonical disconnect was unavailable");
        const auto &result = bank(trial).entries();
        const bool found = age <= 300;
        connection.suspicious = original.suspicious = found;
        require(result.size() == 3 && result[0] == AccessLogPair{connection, original} &&
            result[2].visible == result[2].original &&
            result[2].visible->type == 3 && result[2].visible->suspicious == !found,
            "Disconnect lost strict five-minute bound, hole handling or paired suspicion");
    }
    for (const auto &context : {AccessLogContext{}, AccessLogContext{.tracing=true,.traced=true}}) {
        for (const bool connected : {false,true}) {
            auto trial = state; trial.connected=connected; AccessLogRule rule(content);
            rule.evaluate(trial, AccessLogEvent::Disconnect, context);
            require(bank(trial).entries().back().visible->suspicious == 0 && trial.connected==connected && trial.route==state.route,
                "Quiet or fully traced disconnect changed suspicion or connection ownership");
            if(!connected)for(const auto event:{AccessLogEvent::Connect,AccessLogEvent::Login})
                rejects([&]{rule.evaluate(trial,event);});
        }
    }
    auto trial = state;
    AccessLogBank logs;
    logs.append({date, Test::companyPublic, "PLAYER", 2, 0, {}});
    logs.append({date - 301, Test::companyPublic, "other", 1, 0, {}});
    computer(trial).logs = logs;
    AccessLogRule rule(content); rule.evaluate(trial, AccessLogEvent::Disconnect, {.tracing=true});
    require(bank(trial).entries()[0].visible->suspicious == 0 && bank(trial).entries().back().visible->suspicious == 1,
            "Reverse scan crossed an old populated entry to find a newer date");
    trial = state; computer(trial).logs = Test::accessLogBank(date); computer(trial, Test::companyPublic).logs.reset();
    const auto expected = computer(trial).logs;
    const auto seed = trial.randomSeed;
    const auto prepared = prepareComputerLogs(content, trial);
    require(prepared.findComputer(Test::companyPublic)->logs && prepared.findComputer(Test::companyPublic)->logs->entries().empty() &&
        prepared.findComputer(Test::companyInternal)->logs == expected && prepared.randomSeed == seed &&
        !trial.findComputer(Test::companyPublic)->logs, "Live preparation regenerated known evidence, drew RNG or changed its input");
    trial = state;
    while (trial.hosts.size() < maxWorldHosts) {
        auto host = *trial.findHost(Test::companyPublic);
        host.address = "budget-" + std::to_string(trial.hosts.size()); trial.hosts.push_back(std::move(host));
    }
    for (auto &host : trial.hosts) {
        host.targetable = true;
        if (!trial.findComputer(host.address)) {
            auto c = computer(trial); c.address = host.address;
            c.name = "Budget host " + std::to_string(trial.companyWorld->computers.size());
            trial.companyWorld->computers.push_back(std::move(c));
        }
    }
    for (auto &c : trial.companyWorld->computers) c.logs.reset();
    auto maximum = prepareComputerLogs(content, trial);
    require(maximum.companyWorld->computers.size() == maxWorldHosts && std::ranges::all_of(maximum.companyWorld->computers,
        [](const auto &c) { return c.logs && c.logs->entries().empty(); }), "Supported maximum world exceeded preparation's VM budget");
    AccessLogBank fullScan;
    for (std::size_t i = 0; i < AccessLogBank::maxSlots - 1; ++i)
        fullScan.append({date, "different-source", "PLAYER", 2, 0, {}});
    computer(maximum).logs = std::move(fullScan);
    AccessLogRule scan(content); scan.evaluate(maximum, AccessLogEvent::Disconnect, {.tracing=true});
    require(bank(maximum).entries().size() == AccessLogBank::maxSlots && bank(maximum).entries().back().visible->suspicious == 1,
            "A full physical scan exceeded its supported VM budget or lost disconnect evidence");
}
void actorVectors(SessionState state, const ContentSet &content, bool fail = false, int kind = 3) {
    state.connected = false; state.route = {"127.0.0.1"};
    state.population = SessionPopulation{8,
        {{7,"Raw actor é",Test::companyPublic,Test::companyInternal,Test::companyPublic,33,1,2,true,{}}}, {}};
    state.actorWorld = SessionActorWorld{{PlayerActor{},PersonActor{7},MailboxActor{"Fixture Company"}},
        {{"Fixture Company",Test::companyPublic,0}}};
    const std::vector<SessionActorReference> actors{PersonActor{7},MailboxActor{"Fixture Company"}};
    for (const auto &actor : actors) for (const auto trace : {0,1,255}) for (const auto cursor : {-1,0,1,2,INT32_MAX}) {
        auto trial = state;
        const SessionActorConnection captured{std::uint8_t(trace),cursor,{Test::companyPublic,Test::companyInternal}};
        trial.population->people[0].connection = captured;
        trial.actorWorld->mailboxes[0].connection = captured;
        const auto name = std::string(trial.actorFacts(actor)->name);
        AccessLogBank logs;
        logs.append({trial.date - 300,Test::companyPublic,name,2,0,{}});
        logs.append({trial.date,Test::companyPublic,"PLAYER",2,0,{}});
        computer(trial).logs = logs;
        const auto before = encodeSessionRecord(trial,content);
        AccessLogRule rule(content);
        if (fail) {
            rejects([&] { rule.evaluate(trial,AccessLogEvent::Disconnect,{.actor=actor}); });
            require(encodeSessionRecord(trial,content)==before && !rule.checkActive(),
                "Actor disconnect failure published evidence or retained its writer");
            return;
        }
        require(rule.evaluate(trial,AccessLogEvent::Disconnect,{.actor=actor}),"Canonical actor disconnect was unavailable");
        const auto &result = bank(trial).entries();
        const bool suspicious = trace != 0 && cursor != 1;
        require(result.size()==3 && result[0].visible->suspicious==suspicious &&
            result[0].original->suspicious==suspicious && !result[1].visible->suspicious &&
            result.back().visible==result.back().original && result.back().visible->owner==name &&
            result.back().visible->source==Test::companyPublic && result.back().visible->type==kind &&
            !result.back().visible->suspicious,"Actor disconnect lost owner, exact cursor equality or paired evidence");
        const auto saved = encodeSessionRecord(trial,content);
        require(decodeSessionRecord(saved,trial.profile,content).sameWorld(trial),"Actor evidence changed on saved round trip");
        computer(trial).logs = logs;
        require(encodeSessionRecord(trial,content)==before,"Actor log write changed connection, remote host, Player state or RNG");
    }
    for (const auto &actor : actors) {
        auto trial = state; const auto before = encodeSessionRecord(trial,content);
        AccessLogRule rule(content);
        rejects([&] { rule.evaluate(trial,AccessLogEvent::Disconnect,{.actor=actor}); });
        require(encodeSessionRecord(trial,content)==before && rule.checkActive(),"Unknown actor history was guessed or activated a provider");
        rejects([&] { rule.evaluate(trial,AccessLogEvent::Connect,{.actor=actor}); });
    }
}
void defaults(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "default"); auto &s = f.session;
    vectors(*s.state(), content);
    actorVectors(*s.state(), content);
    const auto initial = f.record();
    auto discarded = s.prepareConnection({"127.0.0.1",Test::companyPublic,Test::companyInternal}, true, content);
    require(f.record() == initial, "Connection preparation left evidence in the live world");
    f.connect(); rejects([&] { s.commitConnection(discarded); });
    for (const auto &[address, kind, source, next] : std::vector<std::tuple<const char *,int,const char *,const char *>>{
            {"127.0.0.1",4,"LOCAL",Test::companyPublic}, {Test::companyPublic,5,"127.0.0.1",Test::companyInternal},
            {Test::companyInternal,2,Test::companyPublic,nullptr}}) {
        const auto &entries = bank(*s.state(), address).entries();
        require(entries.size() == 1 && entries[0].visible == entries[0].original, "Connection did not append independent paired logs");
        const auto &log = *entries[0].visible;
        require(log.type == kind && log.source == source && log.owner == "PLAYER" && !log.suspicious &&
            log.date == s.state()->date && log.data[0] == (next ? std::optional<std::string>(next) : std::nullopt) &&
            !log.data[1] && !log.data[2], "Connection route record differs from the native mapping");
    }
    const auto connected = f.record();
    require(!s.prepareAuthentication("entered-private-sentinel", "bad"), "Invalid credentials succeeded");
    require(f.record() == connected, "Failed login appended evidence");
    auto stale = s.prepareAuthentication("reader", "read-code");
    auto pairs = bank(*s.state(), Test::companyPublic).entries(); pairs[0].original->data[2] = "original edit";
    computer(*s.state(), Test::companyPublic).logs = AccessLogBank::restore(std::move(pairs));
    rejects([&] { s.commitAuthentication(*stale); });
    require(bank(*s.state()).entries().size() == 1 && !s.remotePrincipal(), "Stale login published a record or authority");
    auto login = s.prepareAuthentication("reader", "read-code"); s.commitAuthentication(*login);
    const auto &entry = *bank(*s.state()).entries().back().visible;
    require(entry.type == 1 && entry.source == Test::companyPublic && entry.data[0] == "User [reader] logged on (level 10)" &&
        !entry.data[1] && !entry.data[2], "Successful login lost raw ghost or catalog metadata");
    auto trace = s.prepareSecurity(SecurityEvent::PasswordTarget); s.commitSecurity(trace);
    require(s.security()->progress.tracing, "Trace fixture did not start");
    const auto before = f.record();
    auto pending = s.prepareConnection({"127.0.0.1"}, false, content);
    require(f.record() == before && pending.state()->findComputer(Test::companyInternal)->logs->entries()[0].visible->suspicious == 1,
            "Disconnect did not stage suspicion without publishing it");
    s.commitConnection(pending);
    require(!s.state()->connected && bank(*s.state()).entries().size() == 3 &&
        bank(*s.state()).entries()[0].original->suspicious == 1 && !bank(*s.state()).entries().back().visible->suspicious,
            "Disconnect failed to publish paired suspicion and new evidence atomically");
    s.save(SessionStorage(f.home), content);
    const auto bytes = f.record();
    std::cout << ContentDetail::sha256(std::string(bytes.begin(),bytes.end())) << '\n';
}
void custom(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "custom"); f.connect();
    require(bank(*f.session.state()).entries()[0].visible->type == 42, "Selected replacement log writer was bypassed");
    f.disconnect();
    const auto bytes = f.record();
    std::cout << ContentDetail::sha256(std::string(bytes.begin(),bytes.end())) << '\n';
}
void openingConnection(SessionState state, const ContentSet &content, bool fail) {
    state.bootComplete = false;
    state.generation = 0;
    state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkPublic, Test::companyPublic);
    computer(state, "127.0.0.1").logs.reset();
    computer(state, Test::companyPublic).logs.reset();
    const auto before = state;
    AccessLogRule rule(content);
    if (fail) {
        rejects([&] { rule.recordOpeningEvent(state, AccessLogEvent::Connect); });
        require(state.sameWorld(before), "Rejected opening connection published a log or created a bank");
        return;
    }
    rule.recordOpeningEvent(state, AccessLogEvent::Connect);
    const auto &local = bank(state, "127.0.0.1").entries();
    const auto &remote = bank(state, Test::companyPublic).entries();
    require(local.size() == 1 && local.front().visible && local.front().visible == local.front().original &&
                local.front().visible->data[0] == Test::companyPublic &&
                remote.size() == 1 && remote.front().visible && remote.front().visible == remote.front().original &&
                remote.front().visible->type == 42,
            "Opening connection bypassed the selected log writer");
    computer(state, "127.0.0.1").logs.reset();
    computer(state, Test::companyPublic).logs.reset();
    require(state.sameWorld(before), "Opening log writes changed the disconnected candidate or its RNG");
}
void connectionPaths(const ContentSet &content, const fs::path &root) {
    Fixture refused(content, root / "offline", true);
    const auto before = refused.record();
    auto denied = refused.session.prepareConnection({"127.0.0.1",Test::companyInternal}, true, content);
    require(denied.outcome() == ConnectionOutcome::Offline, "Offline canonical target was allowed");
    refused.session.commitConnection(denied);
    require(before == refused.record(), "Refused connection left routing evidence or changed RNG");
    Fixture replaced(content, root / "replaced"); replaced.connect();
    auto &s = replaced.session;
    auto trace = s.prepareSecurity(SecurityEvent::PasswordTarget); s.commitSecurity(trace);
    replaced.connect();
    const auto &logs = bank(*s.state()).entries();
    require(logs.size() == 3 && logs[0].visible->suspicious == 1 && logs[1].visible->type == 3 &&
        logs[2].visible->type == 2 && !logs[2].visible->suspicious && bank(*s.state(),"127.0.0.1").entries().size() == 2,
        "Connection replacement lost old disconnect evidence or reordered the new route");
    Fixture caught(content, root / "caught"); caught.connect();
    auto &terminal = caught.session;
    trace = terminal.prepareSecurity(SecurityEvent::PasswordTarget); terminal.commitSecurity(trace);
    for (unsigned hop = 0; terminal.state()->connected && hop < 4; ++hop) {
        const auto progress = terminal.security()->progress;
        terminal.state()->date = std::max(progress.deadline, progress.nextUpdate) + 1;
        auto change = terminal.prepareWorldUpdate(); terminal.commitSecurity(change);
    }
    require(!terminal.state()->connected && bank(*terminal.state()).entries().size() == 2 &&
        bank(*terminal.state()).entries().back().visible->type == 3 &&
        bank(*terminal.state()).entries()[0].visible->suspicious == 0 &&
        bank(*terminal.state()).entries().back().original->suspicious == 0,
        "Caught teardown lost its disconnect record or marked fully traced evidence suspicious");
}
void failure(const ContentSet &content, const fs::path &root, bool loginFailure) {
    Fixture f(content, root); if (loginFailure) f.connect();
    const auto before = f.record();
    rejects([&] { if (loginFailure) (void)f.session.prepareAuthentication("admin", "ordinary-private-key"); else f.connect(); });
    require(f.record() == before && !f.session.remotePrincipal() &&
        (!f.session.security() || !f.session.security()->progress.tracing), "Failed log writer published evidence, authority, trace or RNG");
    rejects([&] { if (loginFailure) (void)f.session.prepareAuthentication("reader", "read-code"); else f.connect(); });
    require(f.record() == before, "Inactive log writer fell back to a default rule");
}
void recordEvents(SessionState state, const ContentSet &content) {
    state.connected = true; state.route = {"127.0.0.1",Test::companyPublic,Test::companyInternal};
    for (const auto ordinal : {0,17,INT32_MAX}) for (const auto event : {AccessLogEvent::Records,AccessLogEvent::RecordCommit}) {
        auto candidate = state;
        const auto count = bank(candidate).entries().size();
        AccessLogRule rule(content);
        require(rule.evaluate(candidate,event,{.record=ordinal}),"Canonical record evidence was unavailable");
        const auto &pair = bank(candidate).entries().back();
        require(bank(candidate).entries().size() == count+1 && pair.visible && pair.original &&
                    *pair.visible == *pair.original && pair.visible->type == 1 && pair.visible->suspicious == 0 &&
                    pair.visible->owner == "PLAYER" && pair.visible->source == Test::companyPublic &&
                    pair.visible->data[0] == (event == AccessLogEvent::Records ? "Accessed logs" : "Changed Record #"+std::to_string(ordinal)) &&
                    !pair.visible->data[1] && !pair.visible->data[2], "Record evidence changed its pair, source, type or ordinal text");
        computer(candidate).logs = computer(state).logs;
        require(candidate.sameWorld(state),"Record evidence changed facts outside its target bank");
    }
    AccessLogRule invalid(content); const auto before = encodeSessionRecord(state,content);
    rejects([&] { invalid.evaluate(state,AccessLogEvent::RecordCommit,{.record=-1}); });
    require(invalid.checkActive() && encodeSessionRecord(state,content) == before,"Invalid record ordinal changed the writer or world");
}
void inspect(const ContentSet &content, const fs::path &root) {
    const auto home = root / "default";
    OnboardingProfile profile; require(OnboardingProfiles(home).load("Agent",profile).succeeded(), "Saved log profile is absent");
    const auto stored = SessionStorage(home).load(profile,content); require(bool(stored), "Saved log slot is absent");
    auto opening = prepareSession(SessionStorage(home),content,profile,{});
    require(opening.state()->sameWorld(stored->state) && bank(*opening.state()).entries().size() == 3 &&
        bank(*opening.state()).entries()[0].original->suspicious == 1, "Fresh opening changed captured logs or world/RNG");
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4 && argc != 5) return 2;
        const IcuData data{fs::path(argv[1])}; const auto base = fs::path(argv[2]), root = fs::path(argv[3]);
        const auto content = ContentSet::load({base},&data);
        if (argc == 5 && fs::path(argv[4]) == "--inspect") { inspect(content,root); return 0; }
        if (argc == 5) Debug::configure({2,std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Tracing)});
        defaults(content,root);
        connectionPaths(content,root);
        const auto selected = [&](const char *name) { return ContentSet::load({base,root.parent_path()/name},&data); };
        custom(selected("custom"),root);
        Fixture actorFixture(content,root/"actor");
        openingConnection(*actorFixture.session.state(), selected("custom"), false);
        openingConnection(*actorFixture.session.state(), selected("connect-error"), true);
        actorVectors(*actorFixture.session.state(),selected("actor-custom"),false,43);
        actorVectors(*actorFixture.session.state(),selected("actor-error"),true);
        failure(selected("connect-error"),root/"connect-error",false);
        failure(selected("login-error"),root/"login-error",true);
        failure(selected("scope-error"),root/"scope-error",false);
        recordEvents(*actorFixture.session.state(),content);
        for (const auto *name : {"record-scope-error","record-number-error"}) {
            auto state = *actorFixture.session.state(); state.connected = true;
            state.route = {"127.0.0.1",Test::companyInternal};
            const auto before = encodeSessionRecord(state,content);
            const auto replacement = selected(name);
            AccessLogRule rule(replacement);
            rejects([&] { rule.evaluate(state,std::string_view(name)=="record-scope-error" ? AccessLogEvent::Records : AccessLogEvent::RecordCommit); });
            require(!rule.checkActive() && encodeSessionRecord(state,content) == before,"Invalid record text scope published or retained a writer");
        }
        bool retired = false;
        try { selected("retired-v4"); }
        catch (const std::exception &error) {
            require(std::string_view(error.what()).find("access-logs-v4") != std::string_view::npos,
                    "Old log provider failed for an unrelated reason");
            retired = true;
        }
        require(retired,"Old access-log surface was accepted");
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
