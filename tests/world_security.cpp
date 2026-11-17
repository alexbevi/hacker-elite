// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_security.h"
#include <array>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}
template <class F> void rejects(F operation, std::string_view provider = {}) {
    try {
        operation();
    } catch (const std::exception &error) {
        const std::string_view message(error.what());
        require(message.find("security-private-name") == message.npos, "Provider input leaked in diagnostic");
        require(message.find(provider) != message.npos, "Diagnostic omitted selected provider");
        return;
    }
    throw std::runtime_error("Expected security rejection");
}
Json output(const SecurityEvaluation &r) {
    const auto &s = r.state;
    return {{"active", s.tracing},       {"cursor", s.cursor},
            {"deadline", s.deadline},    {"monitor", s.monitor},
            {"index", s.index},          {"scan_due", s.monitorDeadline},
            {"flagged", s.flagged},      {"next_update", s.nextUpdate},
            {"caught", r.caught},        {"remaining", r.remaining},
            {"random", r.random.state()}};
}
void run(const fs::path &icu, const fs::path &base, const fs::path &root, const fs::path &example) {
    const IcuData data(icu);
    const auto content = ContentSet::load({base}, &data);
    WorldSecurity rule(content);
    SecurityComputer canonical{2, 17, 3, {{4, 2, true, false}, {2, 1, false, false}}};
    require(rule.describe("10.20.30.41", "bank", &canonical) == canonical &&
                rule.describe("128.185.0.4", "bank", &canonical) == canonical,
            "Canonical security was ignored or fell back to fixed address descriptions");
    auto badCanonical = canonical;
    badCanonical.systems[0].bypassed = true;
    rejects([&] { rule.describe("10.20.30.41", "bank", &badCanonical); });
    require(rule.checkActive(), "Invalid saved security facts retired an otherwise valid rule");
    rejects([&] { rule.describe("128.185.0.8", "bank", &canonical, {false,"uplink-internal"}); });
    rejects([&] { rule.describe("128.185.0.8", "bank", nullptr, {true,"uplink-internal"}); });
    require(rule.checkActive(), "Invalid initialized description input retired a valid rule");
    const auto shifted = ContentSet::load({base, root / "saved-custom"}, &data);
    WorldSecurity shiftedRule(shifted);
    auto expectedCanonical = canonical;
    expectedCanonical.speed += 25;
    require(shiftedRule.describe("10.20.30.41", "bank", &canonical) == expectedCanonical && canonical.speed == 17,
            "Selected description could not use saved facts or mutated its input");
    for (const auto name : {"saved-index", "saved-error"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        WorldSecurity broken(selected);
        rejects([&] { broken.describe("10.20.30.41", "bank", &canonical); }, "org.example.flow");
        require(!broken.checkActive(), "Invalid saved-fact description remained active or fell back");
    }
    require(rule.idle(100, 100) == 100 && rule.idle(101, 100) == 103 && rule.idle(10000, 103) == 10002,
            "Disconnected world sweep changed strict deadlines or caught up missed intervals");
    const auto test = rule.describe("128.185.0.4", "bank");
    require(test && *test == SecurityComputer{0, 30, 1, {{4, 1, true, false}}}, "Test machine native security differs");
    for (const auto type : {0, 1, 2, 3, 4, INT32_MAX})
        for (const bool enabled : {false, true})
            for (const bool bypassed : {false, true}) {
                const SecurityComputer computer{0, 30, 1, {{type, 1, enabled, bypassed}}};
                const auto before = computer;
                require(rule.fileTargetAllowed(computer) == !(type == 2 && enabled && !bypassed) && computer == before,
                        "File-target permission changed the native firewall predicate or its input");
                require(rule.logTargetAllowed(computer) == !(type == 1 && enabled && !bypassed) && computer == before,
                        "Log-target permission changed the native Proxy predicate or its input");
            }
    SecurityComputer many{0, 30, 1, std::vector<SecuritySystemState>(64, {2, 1, false, false})};
    require(rule.fileTargetAllowed(many), "Disabled firewall array blocked targeting");
    many.systems.back().enabled = true;
    require(!rule.fileTargetAllowed(many), "A later active firewall was skipped");
    require(rule.fileTargetAllowed({0, 30, 1, {}}), "A computer without systems blocked targeting");
    many.systems.assign(64,{1,1,false,false});
    require(rule.logTargetAllowed(many),"Disabled Proxy array blocked Logs");
    many.systems.back().enabled=true;
    require(!rule.logTargetAllowed(many) && rule.fileTargetAllowed(many),"A later running Proxy was skipped or treated as a Firewall");
    rejects([&] { rule.fileTargetAllowed({-1, 30, 1, {}}); });
    require(rule.checkActive(), "Invalid caller input retired the selected rule");
    const SecurityContext local{{0,0,0,{{1,1,true,false},{4,1,true,false}}},{-1},100,{}};
    for (const auto event : {SecurityEvent::TraceRequest, SecurityEvent::SystemsChanged}) {
        const auto result = rule.evaluate(event, local, {}, SessionRandom(12345));
        require(result.state == SecurityState{} && !result.caught && result.remaining == 0 && result.random.state() == 12345,
                "Local system evaluation invented trace/monitor progress or consumed RNG");
    }
    for (const auto event : {SecurityEvent::Connect, SecurityEvent::Update, SecurityEvent::Login, SecurityEvent::PasswordTarget, SecurityEvent::LogTarget,
                            SecurityEvent::Disconnect, SecurityEvent::EndTrace})
        rejects([&] { rule.evaluate(event, local, {}, SessionRandom(12345)); });
    require(rule.checkActive(), "Rejected singleton-route remote events retired the valid rule");
    const auto internal = rule.describe("128.185.0.8", "bank");
    require(internal &&
                *internal == SecurityComputer{0, 5, 9, {{1, 5, true, false}, {2, 5, true, false}, {4, 5, true, false}}},
            "Internal Services security differs");
    require(rule.describe("bank", "bank") == SecurityComputer{8, 5, 9, {{1, 5, true, false}, {4, 5, true, false}}} &&
                rule.describe("458.615.48.651", "bank") == SecurityComputer{0, 15, 3, {}} &&
                rule.describe("234.773.0.666", "bank") == SecurityComputer{0, -1, 0, {}} &&
                !rule.describe("unknown", "bank"),
            "Other native defaults/unknown host differ");
    std::ifstream input(root / "reference.json");
    const auto reference = Json::parse(input);
    for (const auto &record : reference) {
        SecurityContext context{{record.at("type").get<std::int32_t>(),
                                 record.at("speed").get<std::int32_t>(),
                                 record.at("action").get<std::int32_t>(),
                                 {}},
                                {record.at("account").get<std::int32_t>(), -1},
                                1,
                                {}};
        SecurityState state;
        state.tracing = true;
        const SessionRandom random(record.at("seed").get<std::uint32_t>());
        const auto before = state;
        auto result = rule.evaluate(SecurityEvent::Update, context, state, random);
        require(output(result) == record.at("expected"), "Native rational trace delay/variance differs");
        require(state == before && random.state() == record.at("seed"), "Evaluation changed caller state/RNG");
        require(output(rule.evaluate(SecurityEvent::Update, context, state, random)) == output(result),
                "Discarded candidate changed default evaluation");
    }
    SecurityContext context{*test, {-1, -1}, 100, {}};
    const SessionRandom random(12345);
    auto connection = rule.evaluate(SecurityEvent::Connect, context, {}, random);
    require(connection.state == SecurityState{false, 0, 100, 1, 0, 130, -1, 0} && !connection.caught &&
                connection.random.state() == 12345,
            "Connection initialization consumed RNG or started a healthy trace");
    auto target = rule.evaluate(SecurityEvent::PasswordTarget, context, connection.state, connection.random);
    require(output(rule.evaluate(SecurityEvent::LogTarget,context,connection.state,connection.random))==output(target),
            "Admitted Log Deleter targeting changed the native Monitor/BeginTrace predicate");
    require(target.state.tracing && target.state.deadline == 100 && target.remaining == 60,
            "Target reset native deadline");
    require(output(rule.evaluate(SecurityEvent::PasswordTarget, context, target.state, target.random)) ==
                output(target),
            "Repeated start reset progress or consumed RNG");
    require(rule.fileTargetAllowed(*test) && output(rule.evaluate(SecurityEvent::PasswordTarget, context, target.state,
                                                                  target.random)) == output(target),
            "File permission changed accepted trace evaluation or RNG");
    auto equal = rule.evaluate(SecurityEvent::Update, context, target.state, target.random);
    require(!equal.caught && equal.state.cursor == 0 && equal.state.nextUpdate == 102 && equal.random.state() == 12345,
            "Equal trace deadline advanced a direct route");
    context.now = 102;
    auto sweepEqual = rule.evaluate(SecurityEvent::Update, context, equal.state, equal.random);
    require(output(sweepEqual) == output(equal), "Equal world sweep deadline advanced tracing");
    context.now = 103;
    auto caught = rule.evaluate(SecurityEvent::Update, context, equal.state, equal.random);
    require(caught.caught && caught.state.cursor == 1 && caught.random.state() != 12345,
            "Direct route did not consume terminal variance before caught outcome");
    auto stopped = rule.evaluate(SecurityEvent::Disconnect, context, caught.state, caught.random);
    require(!stopped.state.tracing && stopped.state.cursor == 0 && stopped.state.monitor == 0 && !stopped.caught &&
                stopped.remaining == 0,
            "Disconnect did not end tracing/monitor");
    context.accounts = {-1, 5, -1, -1};
    context.now = 100;
    auto bounce = rule.evaluate(SecurityEvent::PasswordTarget, context, connection.state, random);
    context.now = 10000;
    bounce = rule.evaluate(SecurityEvent::Update, context, bounce.state, bounce.random);
    require(bounce.state.cursor == 1 && !bounce.caught, "Large time jump drained several trace hops");
    const auto firstDeadline = bounce.state.deadline;
    context.now = firstDeadline;
    auto wait = rule.evaluate(SecurityEvent::Update, context, bounce.state, bounce.random);
    require(wait.state.cursor == 1 && wait.random.state() == bounce.random.state(), "Equal bounced deadline drew RNG");
    context.now = wait.state.nextUpdate + 1;
    auto second = rule.evaluate(SecurityEvent::Update, context, wait.state, wait.random);
    require(second.state.cursor == 2 && second.remaining == 50 && !second.caught,
            "Reverse relay order or validated non-admin delay differs");
    // A disabled system observed during a scan starts the same shared trace.
    context = {*internal, {-1, -1, -1}, 100, {}};
    auto scan = rule.evaluate(SecurityEvent::Connect, context, {}, random);
    require(scan.state.monitorDeadline == 110, "Scan did not use integer 30/system-count interval");
    context.now = 111;
    scan = rule.evaluate(SecurityEvent::Update, context, scan.state, scan.random);
    require(scan.state.monitor == 2 && scan.state.flagged == 0 && scan.state.monitorDeadline == 115,
            "Monitor did not enter the four-second observation phase");
    context.computer.systems[0].enabled = false;
    context.now = 115;
    auto scanEqual = rule.evaluate(SecurityEvent::Update, context, scan.state, scan.random);
    require(!scanEqual.state.tracing, "Equal scan deadline began tracing");
    context.now = 118;
    scan = rule.evaluate(SecurityEvent::Update, context, scanEqual.state, scanEqual.random);
    require(scan.state.tracing && scan.state.cursor == 1 && scan.state.monitor == 1 && scan.state.index == 1 &&
                scan.state.flagged == -1,
            "Disabled monitored system did not begin/advance shared trace");
    context.computer.systems[0].enabled = true;
    context.computer.systems[2].bypassed = true;
    require(!rule.evaluate(SecurityEvent::PasswordTarget, context, {}, random).state.tracing,
            "Bypassed monitor still detected password targeting");
    auto bypass = rule.evaluate(SecurityEvent::Connect, context, {}, random);
    require(!bypass.state.tracing, "Bypass alone satisfied initially-disabled check");
    context.loginName = "Admin";
    require(!rule.evaluate(SecurityEvent::Login, context, bypass.state, random).state.tracing,
            "Login case folded admin");
    context.loginName = "admin";
    require(rule.evaluate(SecurityEvent::Login, context, bypass.state, random).state.tracing,
            "Accepted admin login required running monitor");
    context.computer.action = 0;
    require(!rule.evaluate(SecurityEvent::Login, context, bypass.state, random).state.tracing,
            "Zero action started a trace");
    context.computer.action = 1;
    context.computer.speed = -1;
    SecurityState active;
    active.tracing = true;
    auto inert = rule.evaluate(SecurityEvent::Update, context, active, random);
    require(inert.state.cursor == 0 && inert.random.state() == 12345, "Negative trace speed advanced hops");
    auto end = rule.evaluate(SecurityEvent::EndTrace, context, active, random);
    require(!end.state.tracing && end.state.deadline == active.deadline, "EndTrace changed more than active flag");
    context.computer = {0, 30, 1, std::vector<SecuritySystemState>(WorldSecurity::maxSystems, {4, 1, true, false})};
    context.accounts.assign(WorldSecurity::maxRoute, -1);
    auto maximum = rule.evaluate(SecurityEvent::PasswordTarget, context, {}, random);
    require(maximum.state.tracing && maximum.remaining == 7680 && maximum.random.state() == 12345,
            "Supported route/system limits exceeded the default rule budget");
    {
        SecurityContext request{{0,15,1,{}},{-1,-1,-1},200,{}};
        SecurityState before; before.deadline=123; before.nextUpdate=170;
        const auto started=rule.evaluate(SecurityEvent::TraceRequest,request,before,random);
        auto expected=before;expected.tracing=true;
        require(started.state==expected && started.remaining==45 && started.random.state()==12345,
                "Explicit trace request required a Monitor, reset deadlines or consumed RNG");
        const auto refreshed=rule.evaluate(SecurityEvent::SystemsChanged,request,started.state,started.random);
        require(refreshed.state==started.state && refreshed.remaining==45 && refreshed.random.state()==12345,
                "System-change observation advanced native trace/monitor progress");
        expected.cursor=1;
        require(rule.evaluate(SecurityEvent::TraceRequest,request,expected,random).state==expected,
                "Repeated trace request restarted an active trace");
        request.computer.action=0;
        require(rule.evaluate(SecurityEvent::TraceRequest,request,before,random).state==before,
                "Action-zero computer accepted a native trace request");
    }
    context = {*test, {-1, -1}, 100, {}};
    auto invalid = context;
    invalid.accounts = {-2, -1};
    rejects([&] { rule.evaluate(SecurityEvent::Update, invalid, {}, random); });
    require(rule.checkActive(), "Invalid caller input retired rule");

    const RecentHacks counters{4, 3, 9};
    const auto captured = rule.caught(1, counters);
    require(captured.counters == RecentHacks{5, 4, 9} && captured.outcome == SecurityCaughtOutcome::Disconnect,
            "Caught policy did not preserve native counters/disconnect");
    require(rule.caught(0, counters).outcome == SecurityCaughtOutcome::None &&
                rule.caught(9, counters).outcome == SecurityCaughtOutcome::Unsupported,
            "Unsupported legal consequences silently became a disconnect");
    require(rule.caught(1,{INT32_MAX,INT32_MAX,INT32_MIN}).counters==RecentHacks{INT32_MIN,INT32_MIN,INT32_MIN} &&
        rule.caught(0,{INT32_MIN,-1,INT32_MAX}).counters==RecentHacks{INT32_MIN+1,0,INT32_MAX},
        "Caught consequences rejected or lost wrapping native recent-hack counters");
    const auto customContent = ContentSet::load({base, example}, &data);
    WorldSecurity custom(customContent);
    require(custom.fileTargetAllowed({0, 30, 1, {{2, 1, true, false}}}),
            "Custom file-target permission fell back to native firewall denial");
    require(custom.caught(1, counters).counters == RecentHacks{6, 5, 9}, "Custom caught policy did not replace counters");
    context = {*custom.describe("128.185.0.4", "bank"), {-1, -1}, 100, {}};
    auto practice = custom.evaluate(SecurityEvent::Connect, context, {}, random);
    practice = custom.evaluate(SecurityEvent::PasswordTarget, context, practice.state, practice.random);
    context.now = 103;
    practice = custom.evaluate(SecurityEvent::Update, context, practice.state, practice.random);
    require(!practice.caught && practice.state.cursor == 0 && practice.random.state() == 12345,
            "Custom provider fell back to default first-hop/RNG behavior");
    context.now = 191;
    practice = custom.evaluate(SecurityEvent::Update, context, practice.state, practice.random);
    require(practice.caught && practice.random.state() == 12345, "Custom delay did not replace shared trace outcome");

    for (const auto variant : {"missing", "partial", "duplicate", "cursor", "date", "monitor", "flagged", "caught",
                               "remaining", "budget", "heap", "index", "late-error"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        WorldSecurity broken(selected);
        auto before = active;
        const auto seed = random.state();
        context.loginName = "security-private-name";
        rejects([&] { broken.evaluate(SecurityEvent::Update, context, before, random); }, "org.example.flow");
        require(!broken.checkActive() && before == active && random.state() == seed,
                "Failed provider published partial state/RNG");
    }
    for (const auto variant :
         {"no-description", "duplicate-description", "too-many-systems", "bad-action", "describe-random"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        WorldSecurity broken(selected);
        rejects([&] { broken.describe("128.185.0.4", "bank"); }, "org.example.flow");
        require(!broken.checkActive(), "Failed descriptor stayed active");
    }
    for (const auto variant : {"signature", "schema", "module-host"}) {
        rejects([&] {
            const auto selected = ContentSet::load({base, root / variant}, &data);
            WorldSecurity broken(selected);
        });
    }
    for (const auto variant : {"idle-result", "idle-host", "idle-budget"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        WorldSecurity broken(selected);
        rejects([&] { broken.idle(100, 0); }, "org.example.flow");
        require(!broken.checkActive(), "Invalid disconnected sweep kept its provider active");
    }
    for (const auto variant : {"file-target-result", "file-target-random", "file-target-math", "file-target-publish",
                               "file-target-account", "file-target-route", "file-target-description",
                               "file-target-index", "file-target-budget", "file-target-error"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        WorldSecurity broken(selected);
        rejects([&] { broken.fileTargetAllowed(*test); }, "org.example.flow");
        require(!broken.checkActive(), "Failed file permission retained an active provider");
        WorldSecurity logPermission(selected);
        rejects([&] { logPermission.logTargetAllowed(*test); },"org.example.flow");
        require(!logPermission.checkActive(),"Failed log permission retained an active provider");
    }
    for (const auto variant : {"file-target-signature", "file-target-missing", "retired-v3", "retired-v4", "retired-v5", "retired-v6", "retired-v7", "retired-v8"})
        rejects([&] {
            const auto selected = ContentSet::load({base, root / variant}, &data);
            WorldSecurity broken(selected);
        });
    const auto permissionContent = ContentSet::load({base, root / "file-target-context"}, &data);
    WorldSecurity permission(permissionContent);
    require(permission.fileTargetAllowed({7, -1, 0, {{4, 1, false, true}, {2, 1, true, false}}}) &&
                !permission.fileTargetAllowed({0, -1, 0, {{4, 1, false, true}, {2, 1, true, false}}}),
            "Custom permission did not receive the immutable computer/system inputs");
    const auto lateContent = ContentSet::load({base, root / "late-random"}, &data);
    WorldSecurity late(lateContent);
    auto lateResult = late.evaluate(SecurityEvent::Update, context, active, random);
    require(lateResult.random.state() != 12345 && random.state() == 12345,
            "Post-publication draws escaped the candidate RNG cursor");
    auto cancellation = std::make_shared<std::atomic_bool>(false);
    WorldSecurity cancelled(content, cancellation);
    cancellation->store(true);
    rejects([&] { cancelled.evaluate(SecurityEvent::Update, context, {}, random); });
    require(!cancelled.checkActive(), "Cancelled rule remained active");
    cancellation->store(false);
    WorldSecurity cancelledPermission(content, cancellation);
    cancellation->store(true);
    rejects([&] { cancelledPermission.fileTargetAllowed(*test); });
    require(!cancelledPermission.checkActive(), "Cancelled file permission retained its provider");
    WorldSecurity overflow(content);
    context.computer = {4, INT32_MAX, 1, {}};
    context.accounts = {5, -1};
    context.now = 1;
    rejects([&] { overflow.evaluate(SecurityEvent::Update, context, active, random); },
            "org.hackerelite.base:world.security");
    require(!overflow.checkActive(), "Unrepresentable native shift silently wrapped");
    WorldSecurity dateOverflow(content);
    context.computer = *test;
    context.now = UINT32_MAX;
    rejects([&] { dateOverflow.evaluate(SecurityEvent::Update, context, active, random); },
            "org.hackerelite.base:world.security");
    require(!dateOverflow.checkActive(), "Unrepresentable deadline silently wrapped");
    std::cout << reference.size()
              << " rational trace cases; default/custom lifecycle, monitor and failure contracts passed\n";
}
} // namespace
int main(int argc, char *argv[]) {
    if (argc != 5) return 2;
    try {
        const auto path = [](const char *s) {
            const std::string_view v(s);
            return fs::path(std::u8string(v.begin(), v.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
