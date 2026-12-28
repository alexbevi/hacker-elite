// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "active_caught_fixture.h"
#include "game/session_creation.h"
#include "game/access_codes.h"
#include "content/sha256.h"
#include "debug/log.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <source_location>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}
template <class F>
void rejects(F operation, std::string_view part = {},
             const std::source_location caller = std::source_location::current()) {
    try {
        operation();
    } catch (const std::exception &error) {
        const std::string_view message(error.what());
        require(message.find("security-owner-private-key") == message.npos, "Security diagnostic leaked a credential");
        if (message.find(part) == message.npos)
            throw std::runtime_error("Unexpected security rejection at line " + std::to_string(caller.line()));
        return;
    }
    throw std::runtime_error("Expected security rejection at line " + std::to_string(caller.line()));
}
auto disk(const fs::path &root) {
    std::map<fs::path, std::string> result;
    for (const auto &entry : fs::recursive_directory_iterator(root))
        if (entry.is_regular_file()) {
            std::ifstream input(entry.path(), std::ios::binary);
            result.emplace(entry.path().lexically_relative(root),
                           std::string(std::istreambuf_iterator<char>(input), {}));
        }
    return result;
}
SessionHost &testHost(GameSession &session) {
    return *std::ranges::find_if(session.state()->hosts,
                                 [](const auto &host) { return host.address == "128.185.0.4"; });
}
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
    Fixture(const ContentSet &selected, fs::path directory)
        : content(selected), home(std::move(directory)), profile{{"Agent", "security-owner-private-key"},
                                                                 {3, true},
                                                                 OnboardingProfile::Stage::GatewaySelected,
                                                                 captureOnboardingIdentity(content)} {
        fs::create_directory(home);
        const OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Profile setup failed");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(SessionStorage(home), content, profile, [&](ScriptCancellation token) {
            return createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                 SessionRandom(12345), token);
        });
        session.publish(opening, content);
        Test::captureCaughtTestMachine(session,content,SessionStorage(home));
        session.state()->bootComplete = true;
        session.state()->speed = 1;
        // These direct trace scenarios do not dispatch mission-board events.
        session.state()->worldSchedule->missionDueEnabled = false;
        std::erase_if(session.state()->worldSchedule->events, [](const auto &event) {
            return worldEventKind(event) != WorldEventKind::LoanInterest;
        });
    }
    void connect(std::vector<std::string> route = {"127.0.0.1", "128.185.0.4"}) {
        auto change = session.prepareConnection(std::move(route), true, content);
        session.commitConnection(change);
    }
    void event(SecurityEvent event) {
        auto change = session.prepareSecurity(event);
        session.commitSecurity(change);
    }
    void arm() {
        connect();
        event(SecurityEvent::PasswordTarget);
    }
    void restore() {
        auto opening = prepareSession(SessionStorage(home), content, profile, {});
        session.publish(opening, content);
    }
};
void defaults(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "default");
    auto &s = f.session;
    rejects([&] { s.prepareSecurity(SecurityEvent::Connect); });
    f.connect();
    s.state()->codes.push_back({"128.185.0.4", "CODE:'rosebud'"});
    s.state()->codes.push_back({"128.185.0.4", "opaque"});
    const auto files = disk(f.home);
    const auto before = encodeSessionRecord(*s.state(), content);
    auto initial = s.prepareSecurity(SecurityEvent::Update);
    require(initial.accounts() == std::vector<std::int32_t>{-1, -1} && s.security() &&
                !s.security()->progress.tracing && !s.remotePrincipal() &&
                encodeSessionRecord(*s.state(), content) == before,
            "Query treated a prefill code as admin or changed live state");
    s.commitSecurity(initial);
    rejects([&] { s.commitSecurity(initial); });
    rejects([&] { s.prepareSecurity(SecurityEvent::Connect); });
    rejects([&] { s.prepareSecurity(SecurityEvent::Login); });
    s.state()->rememberCode({"128.185.0.4", userIdAccessCode("admin", "rosebud")});
    auto login = s.prepareAuthentication("admin", "rosebud");
    require(bool(login) && !s.security()->progress.tracing && !s.remotePrincipal(),
            "Login preparation published the trace trigger or access");
    s.commitAuthentication(*login);
    require(s.security()->progress.tracing, "Accepted admin login did not begin tracing");
    auto target = s.prepareSecurity(SecurityEvent::PasswordTarget);
    require(target.accounts() == std::vector<std::int32_t>{-1, 1} && s.remotePrincipal()->name == "admin",
            "Account query ignored validity or changed accepted access");
    s.commitSecurity(target);
    require(s.security() && s.security()->progress.tracing, "Session did not retain accepted trace");
    f.event(SecurityEvent::Update);
    s.state()->date += 3;
    s.state()->randomSeed = SessionRandom::fromLinuxSeed(7).state();
    const auto random = s.state()->randomSeed;
    auto discarded = s.prepareSecurity(SecurityEvent::Update);
    auto accepted = s.prepareSecurity(SecurityEvent::Update);
    require(accepted.caught() && accepted.outcome() == SecurityCaughtOutcome::Disconnect &&
                !accepted.state().connected && testHost(s).recentHacks == RecentHacks{} && s.state()->connected &&
                s.state()->randomSeed == random,
            "Preparation published terminal counters/RNG/disconnection");
    s.commitSecurity(accepted);
    require(testHost(s).recentHacks == RecentHacks{1, 1, 0} && !s.state()->connected &&
                s.state()->route == std::vector<std::string>{"127.0.0.1"} && !s.remotePrincipal() && !s.security() &&
                s.state()->randomSeed != random && disk(f.home) == files,
            "Caught commit lost atomicity or wrote implicitly");
    rejects([&] { s.commitSecurity(discarded); });
    const auto committedRandom = s.state()->randomSeed;
    s.save(SessionStorage(f.home), content);
    f.restore();
    require(testHost(s).recentHacks == RecentHacks{1, 1, 0} && !s.security() && !s.state()->connected &&
                s.state()->randomSeed == committedRandom,
            "Restore lost durable counters or retained a transient trace");
}
void savedWorldGate(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "saved-world-gate");
    auto &s = f.session;
    const auto now = s.state()->date;
    auto pending = s.prepareSecurity(SecurityEvent::Update);
    require(s.state()->worldNextUpdate == 0 && pending.state().worldNextUpdate == now + 2,
            "Preparing an idle update changed the shared cursor");
    s.commitSecurity(pending);
    auto idle = s.prepareWorldUpdate();
    s.state()->draft = SessionDraft{"someone","Subject","Preserved while idle",{}, {}};
    s.commitSecurity(idle);
    require(s.state()->draft.body == "Preserved while idle" &&
                s.state()->worldNextUpdate == now + 2,
            "Idle security publication replaced unrelated state or advanced dispatch");
    s.state()->draft = {};
    s.state()->date = now + 3;
    auto dispatch = s.prepareWorldUpdate();
    s.state()->draft = SessionDraft{"someone","Subject","Changed after dispatch",{}, {}};
    rejects([&] { s.commitSecurity(dispatch); });
    require(s.state()->draft.body == "Changed after dispatch" &&
                s.state()->worldNextUpdate == now + 2,
            "World dispatch ignored its complete captured state");
    s.state()->draft = {};
    s.state()->date = now;
    auto stale = s.prepareSecurity(SecurityEvent::Update);
    ++s.state()->worldNextUpdate;
    rejects([&] { s.commitSecurity(stale); });
    --s.state()->worldNextUpdate;
    rejects([&] { s.save(SessionStorage(f.home / "missing"), content); });
    require(s.state()->worldNextUpdate == now + 2, "Failed save changed the shared cursor");
    s.save(SessionStorage(f.home), content);
    const auto saved = disk(f.home);
    f.restore();
    require(s.state()->worldNextUpdate == now + 2 && disk(f.home) == saved,
            "Restore reset the world gate or wrote files");
    s.state()->date = now + 2;
    f.event(SecurityEvent::Update);
    require(s.state()->worldNextUpdate == now + 2, "Reload replayed a sweep at the strict boundary");
    ++s.state()->date;
    f.event(SecurityEvent::Update);
    require(s.state()->worldNextUpdate == now + 5, "Reload lost the next eligible world sweep");
}
void acceleratedIdleWorld(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root);
    auto &s = f.session;
    auto &state = *s.state();
    state.speed = 3;
    const auto start = state.date;
    auto &logs = *state.companyWorld->computers.front().logs;
    for (unsigned i = 0; i < 2048; ++i)
        logs.append({start, "127.0.0.1", "PLAYER", 2, 0, {}});
    state.worldSchedule->events.front().date = start + 2 * 86400;
    state.loanInterestNext = state.worldSchedule->events.front().date;
    state.validate(content);
    const auto files = disk(f.home);
    std::chrono::steady_clock::duration elapsed{};
    for (unsigned i = 1; i <= 12; ++i) {
        s.updateClock(i * 151);
        require(state.date == start + i * 3903, "Very Fast lost its native clock step");
        auto reference = s.prepareWorldUpdate();
        const auto expected = reference.state();
        const auto began = std::chrono::steady_clock::now();
        require(!s.updateWorld(), "Empty sweep requested world/view replacement");
        elapsed += std::chrono::steady_clock::now() - began;
        require(state.sameWorld(expected), "Empty accelerated sweep differs from captured world dispatch");
    }
    const auto due = state.date + 1;
    state.worldSchedule->events.front().date = due;
    state.loanInterestNext = due;
    s.updateClock(13 * 151);
    require(state.date == due + 2, "Very Fast crossed the scheduled head without its native clamp");
    auto scheduled = s.updateWorld();
    require(scheduled && scheduled->dispatchesWorld() && scheduled->state().loanInterestNext > state.date,
            "An empty inbox suppressed a due event");
    require(state.loanInterestNext == due + 1, "Due event changed live state during preparation");
    s.commitSecurity(*scheduled);
    require(state.loanInterestNext > state.date && state.worldSchedule->events.front().date == state.loanInterestNext,
            "Active accelerated sweep lost its recurring successor");
    require(disk(f.home) == files, "Accelerated world ticks wrote storage");
    std::cout << "Twelve empty Very Fast sweeps: "
              << std::chrono::duration<double, std::milli>(elapsed).count() << " ms\n";
}
void invalidScheduledContext(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "npc-events");
    auto &s = f.session;
    // A known cohort is captured explicitly; an ordinary person can still carry status.
    s.state()->population = SessionPopulation{2, {{1, "Saved investigator", "127.0.0.1", "128.185.0.4",
        "127.0.0.1", 30, 0, 0, true, {}}}, {}};
    s.state()->npcWorld = SessionNpcWorld{0, {}};
    for (const auto &person : s.state()->population->people)
        s.state()->npcWorld->people.push_back({person.id, 0, {}, {}, {}});
    const auto now = s.state()->date;
    auto stale = s.prepareWorldUpdate();
    s.state()->npcWorld->people[0].status = -1;
    rejects([&] { s.commitSecurity(stale); });
    require(s.state()->worldNextUpdate == 0, "NPC status changes did not invalidate prepared world authority");
    s.state()->npcWorld->people[0].status = 0;
    s.state()->worldSchedule->events[0].date = now - 2;
    s.state()->loanInterestNext = now - 2;
    // Dispatch is implemented, but it cannot invent a missing canonical actor cohort.
    const auto actors = s.state()->actorWorld;
    s.state()->actorWorld.reset();
    s.state()->worldSchedule->insert(WorldEventKind::NpcMissionDispatch, now - 1);
    s.state()->worldNextUpdate = 0;
    s.state()->validate(content);
    const auto before = *s.state();
    const auto files = disk(f.home);
    rejects([&] { s.prepareWorldUpdate(); }, "NPC mission dispatch failed: world-history");
    require(s.state()->sameWorld(before) && disk(f.home) == files && !s.security(),
            "Invalid NPC history consumed a queue or published earlier world/RNG effects");
    std::erase_if(s.state()->worldSchedule->events, [](const auto &event) {
        return isStatelessPackEvent(event, "hacker-elite", "npc-dispatch");
    });
    s.state()->actorWorld = actors;
    for (const auto kind : {WorldEventKind::GatewaySeizure, WorldEventKind::GatewaySeizureWarning}) {
        GatewaySeizureEventData payload{"Missing seizure person", -1, s.state()->missions.front().description};
        if (kind == WorldEventKind::GatewaySeizureWarning) payload.wrappedDate = now + 1;
        const auto proximity = s.state()->gateway.proximity;
        if (kind == WorldEventKind::GatewaySeizureWarning) s.state()->gateway.proximity.reset();
        s.state()->worldSchedule->insertSeizure(kind, now - 1, payload);
        s.state()->worldNextUpdate = 0;
        s.state()->validate(content);
        const auto before = *s.state();
        const auto files = disk(f.home);
        rejects([&] { s.prepareWorldUpdate(); }, "Scheduled world event evaluation failed");
        require(s.state()->sameWorld(before) && disk(f.home) == files && !s.security(),
            "Unsupported seizure execution published earlier due work or consumed saved evidence");
        std::erase_if(s.state()->worldSchedule->events, [&](const auto &event) { return worldEventKind(event) == kind; });
        s.state()->gateway.proximity = proximity;
    }
}
void lifecycle(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "lifetime");
    auto &s = f.session;
    f.connect({"127.0.0.1", "128.185.0.8", "458.615.48.651", "128.185.0.4"});
    auto connected = s.prepareSecurity(SecurityEvent::Update);
    require(connected.accounts() == std::vector<std::int32_t>{-1, 5, -1, -1} && !s.remotePrincipal(),
            "Relay query did not use initialized registered account authority");
    s.commitSecurity(connected);
    f.event(SecurityEvent::PasswordTarget);
    s.state()->date += 3;
    auto pending = s.prepareSecurity(SecurityEvent::Update);
    const auto prior = s.security()->progress;
    const auto random = s.state()->randomSeed;
    rejects([&] { s.save(SessionStorage(f.home / "missing"), content); });
    require(s.security()->progress == prior && s.state()->randomSeed == random, "Failed save changed live trace");
    s.save(SessionStorage(f.home), content);
    const auto generation = s.state()->generation;
    ++s.state()->account.balance;
    const auto balance = s.state()->account.balance;
    s.commitSecurity(pending);
    require(s.security()->progress.cursor == 1 && s.state()->generation == generation &&
                s.state()->account.balance == balance,
            "Save invalidated work or trace commit overwrote unrelated accepted state");
    auto old = s.prepareSecurity(SecurityEvent::Update);
    f.restore();
    rejects([&] { s.commitSecurity(old); });
    require(!s.security(), "Restore retained transient timing");
    f.arm();
    auto reused = s.prepareSecurity(SecurityEvent::Update);
    f.connect();
    rejects([&] { s.commitSecurity(reused); });
    require(s.security() && !s.security()->progress.tracing, "Same-route reconnect retained trace scope");
    f.event(SecurityEvent::PasswordTarget);
    s.state()->date += 3;
    auto changedCodes = s.prepareSecurity(SecurityEvent::Update);
    s.state()->codes.push_back({"128.185.0.4", "changed"});
    rejects([&] { s.commitSecurity(changedCodes); });
    s.state()->codes.pop_back();
    auto changedTime = s.prepareSecurity(SecurityEvent::Update);
    ++s.state()->date;
    rejects([&] { s.commitSecurity(changedTime); });
    auto changedRandom = s.prepareSecurity(SecurityEvent::Update);
    SessionRandom advanced(s.state()->randomSeed);
    advanced.draw(0, 0);
    s.state()->randomSeed = advanced.state();
    rejects([&] { s.commitSecurity(changedRandom); });
    auto changedCounters = s.prepareSecurity(SecurityEvent::Update);
    testHost(s).recentHacks = {7, 6, 5};
    rejects([&] { s.commitSecurity(changedCounters); });
    auto moved = s.prepareSecurity(SecurityEvent::Update);
    auto transferred = std::move(moved);
    rejects([&] { s.commitSecurity(moved); });
    s.commitSecurity(transferred);
    f.connect({"127.0.0.1", "128.185.0.8"});
    f.event(SecurityEvent::PasswordTarget);
    s.state()->date += 3;
    const auto before = encodeSessionRecord(*s.state(), content);
    rejects([&] { s.prepareSecurity(SecurityEvent::Update); }, "Active caught target history");
    require(encodeSessionRecord(*s.state(), content) == before,
            "Unsupported consequence published a partial world/RNG");
}
void custom(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "custom");
    auto &s = f.session;
    f.connect();
    s.state()->codes.push_back({"128.185.0.4", userIdAccessCode("guest", "valid")});
    s.state()->codes.push_back({"128.185.0.4", userIdAccessCode("root", "valid")});
    s.state()->codes.push_back({"128.185.0.4", userIdAccessCode("missing", "stale")});
    s.state()->codes.push_back({"128.185.0.4", "CODE:'rosebud'"});
    auto known = s.prepareSecurity(SecurityEvent::Update);
    require(known.accounts() == std::vector<std::int32_t>{-1, 1} && !s.remotePrincipal(),
            "Selected accounts did not choose lowest valid Security without granting access");
    s.commitSecurity(known);
    f.event(SecurityEvent::PasswordTarget);
    s.state()->date += 91;
    const auto seed = s.state()->randomSeed;
    auto change = s.prepareSecurity(SecurityEvent::Update);
    s.commitSecurity(change);
    require(!s.state()->connected && s.state()->randomSeed == seed && testHost(s).recentHacks == RecentHacks{2, 2, 0},
            "Custom trace/caught policy fell back to default timing/RNG/counters");
    s.save(SessionStorage(f.home), content);
    f.restore();
    require(testHost(s).recentHacks == RecentHacks{2, 2, 0}, "Custom counters did not survive restore");
    // Two quotes supply the same name/code to HasAccount, not the prefill admin fallback.
    s.state()->codes.erase(
        std::remove_if(s.state()->codes.begin(), s.state()->codes.end(),
                       [](const auto &c) { return c.address == "128.185.0.4" && c.value != "CODE:'rosebud'"; }),
        s.state()->codes.end());
    f.connect();
    auto single = s.prepareSecurity(SecurityEvent::Update);
    require(single.accounts() == std::vector<std::int32_t>{-1, 9},
            "Single-field code did not preserve native query semantics");
}
void failures(const ContentSet &base, const fs::path &pack, const IcuData &data, const fs::path &root) {
    const auto auth = ContentSet::load({pack, root / "auth-error"}, &data);
    Fixture a(auth, root / "auth-failure");
    a.connect();
    a.session.state()->codes.push_back({"128.185.0.4", userIdAccessCode("explode", "security-owner-private-key")});
    const auto original = encodeSessionRecord(*a.session.state(), auth);
    rejects([&] { a.session.prepareSecurity(SecurityEvent::Update); }, "Authentication policy evaluation failed");
    require(encodeSessionRecord(*a.session.state(), auth) == original && !a.session.remotePrincipal(),
            "Failed account authority published state or granted access");
    for (const auto name : {"caught-error", "caught-invalid"}) {
        const auto selected = ContentSet::load({pack, root / name}, &data);
        Fixture f(selected, root / (std::string(name) + "-profile"));
        f.arm();
        ++f.session.state()->date;
        const auto before = encodeSessionRecord(*f.session.state(), selected);
        rejects([&] { f.session.prepareSecurity(SecurityEvent::Update); }, "Caught immediate policy failed");
        require(encodeSessionRecord(*f.session.state(), selected) == before,
                "Caught provider published counters/RNG before failure");
        rejects([&] { f.session.prepareSecurity(SecurityEvent::Update); });
    }
    Fixture f(base, root / "cancelled-open");
    f.arm();
    auto live = f.session.prepareSecurity(SecurityEvent::Update);
    const auto invalid = ContentSet::load({pack, root / "description-error"}, &data);
    rejects([&] { auto opening = prepareSession(SessionStorage(f.home), invalid, f.profile, {}); },
            "Security description failed");
    f.session.commitSecurity(live);
    require(f.session.security(), "Failed restore cancelled previous security owner");
    auto discarded = f.session.prepareSecurity(SecurityEvent::Update);
    f.session.reset();
    rejects([&] { f.session.commitSecurity(discarded); });
}
void traceLogging(const ContentSet &content, const fs::path &root, const char *provider) {
    Fixture f(content, root / provider);
    auto &s = f.session;
    const auto mark = [&](const char *phase) { std::fprintf(stderr, "TRACE_CHECK %s %s\n", provider, phase); };
    const auto observe = [&](const char *phase) {
        const auto bytes = encodeSessionRecord(*s.state(), content);
        std::string value(bytes.begin(), bytes.end());
        if (const auto *security = s.security()) {
            const auto &p = security->progress;
            for (const auto field : {std::int64_t(p.tracing), std::int64_t(p.cursor), std::int64_t(p.deadline),
                                    std::int64_t(p.monitor), std::int64_t(p.index), std::int64_t(p.monitorDeadline),
                                    std::int64_t(p.flagged), std::int64_t(p.nextUpdate), std::int64_t(security->remaining)})
                value += ":" + std::to_string(field);
        }
        std::cout << provider << ' ' << phase << ' ' << ContentDetail::sha256(value) << '\n';
    };
    const auto due = [&] {
        const auto &progress = s.security()->progress;
        s.state()->date = std::max(progress.deadline, progress.nextUpdate) + 1;
    };
    mark("connect");
    f.connect({"127.0.0.1", "128.185.0.8", "458.615.48.651", "128.185.0.4"});
    observe("connect");
    mark("start"); f.event(SecurityEvent::PasswordTarget); observe("start");
    mark("repeat"); f.event(SecurityEvent::PasswordTarget); observe("repeat");
    mark("prepared");
    due();
    auto discarded = s.prepareSecurity(SecurityEvent::Update);
    auto stale = s.prepareSecurity(SecurityEvent::Update);
    auto first = s.prepareSecurity(SecurityEvent::Update);
    observe("prepared");
    mark("hop"); s.commitSecurity(first); observe("hop");
    require(s.security()->progress.cursor == 1, "Diagnostic scenario skipped its first hop");
    mark("stale"); rejects([&] { s.commitSecurity(stale); }); observe("stale");
    mark("boundary");
    s.state()->date = std::max(s.security()->progress.deadline, s.security()->progress.nextUpdate);
    f.event(SecurityEvent::Update); observe("boundary");
    require(s.security()->progress.cursor == 1, "Diagnostic scenario advanced at an equal deadline");
    mark("second-hop"); due(); f.event(SecurityEvent::Update); observe("second-hop");
    require(s.security()->progress.cursor == 2, "Diagnostic scenario lost its second hop");
    mark("terminal-prepared");
    due();
    auto terminalDiscarded = s.prepareSecurity(SecurityEvent::Update);
    auto terminal = s.prepareSecurity(SecurityEvent::Update);
    require(terminal.caught() && s.security()->progress.cursor == 2 && s.state()->connected,
            "Diagnostic preparation published terminal effects");
    observe("terminal-prepared");
    mark("caught"); s.commitSecurity(terminal); observe("caught");
    mark("arm"); f.arm(); observe("arm");
    mark("stop"); f.event(SecurityEvent::EndTrace); observe("stop");
    mark("stop-repeat"); f.event(SecurityEvent::EndTrace); observe("stop-repeat");
    mark("restart"); f.event(SecurityEvent::PasswordTarget); observe("restart");
    mark("replace"); f.connect(); observe("replace");
    mark("manual-start"); f.event(SecurityEvent::PasswordTarget); observe("manual-start");
    mark("disconnect");
    auto disconnected = s.prepareConnection({"127.0.0.1"}, false, content);
    s.commitConnection(disconnected); observe("disconnect");
    mark("restore-start"); f.arm(); s.save(SessionStorage(f.home), content); observe("restore-start");
    mark("restore"); f.restore(); observe("restore");
    mark("reset-start"); f.arm(); observe("reset-start");
    mark("reset"); s.reset();
    require(!s.state(), "Diagnostic reset retained the session");
}
void refusedTrace(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "refused");
    std::fprintf(stderr, "TRACE_CHECK refused connect\n");
    auto connection = f.session.prepareConnection({"127.0.0.1", "128.185.0.4"}, true, content);
    require(connection.outcome() == ConnectionOutcome::Offline, "Custom refusal was not selected");
    f.session.commitConnection(connection);
    require(!f.session.state()->connected && !f.session.security(), "Refusal retained prepared trace authority");
    const auto bytes = encodeSessionRecord(*f.session.state(), content);
    std::cout << "refused " << ContentDetail::sha256(std::string(bytes.begin(), bytes.end())) << '\n';
}
} // namespace
int main(int argc, char *argv[]) {
    try {
        auto arguments = Debug::parseArguments(std::vector<std::string>(argv, argv + argc));
        Debug::configure(arguments.configuration);
        const bool logging = arguments.remaining.size() == 6 && arguments.remaining.back() == "--trace-logging";
        if (logging) arguments.remaining.pop_back();
        if (arguments.remaining.size() != 5) return 2;
        const auto path = [](const char *s) {
            const std::string_view v(s);
            return fs::path(std::u8string(v.begin(), v.end()));
        };
        const IcuData data(path(arguments.remaining[1].c_str()));
        const auto pack = path(arguments.remaining[2].c_str()), root = path(arguments.remaining[3].c_str()),
                   example = path(arguments.remaining[4].c_str());
        const auto base = ContentSet::load({pack}, &data);
        if (logging) {
            traceLogging(base, root, "default");
            const auto selected = ContentSet::load({pack, root / "logged-security", root / "accounts"}, &data);
            traceLogging(selected, root, "custom");
            const auto refused = ContentSet::load({pack, root / "refused-connection", root / "trace-on-connect"}, &data);
            refusedTrace(refused, root);
            return 0;
        }
        defaults(base, root);
        savedWorldGate(base, root);
        acceleratedIdleWorld(base, root / "accelerated-idle-default");
        invalidScheduledContext(base, root);
        lifecycle(base, root);
        const auto selected = ContentSet::load({pack, example, root / "accounts"}, &data);
        custom(selected, root);
        acceleratedIdleWorld(selected, root / "accelerated-idle-custom");
        failures(base, pack, data, root);
        std::cout << "Session security authority, publication, lifetime, failure and durable default/custom counters "
                     "passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
