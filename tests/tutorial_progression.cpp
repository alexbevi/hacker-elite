// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/tutorial_progression.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "resources/gateway_definitions.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
template <class F> void rejects(F operation, std::string_view expected = {}) {
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find(expected) != std::string_view::npos, "Unexpected tutorial error");
        return;
    }
    throw std::runtime_error("Expected tutorial rejection");
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files files(const fs::path &root) {
    Files result;
    for (const auto &entry : fs::directory_iterator(root)) {
        require(entry.is_regular_file(), "Tutorial left staging entries");
        result.emplace(entry.path().filename(), std::pair{Detail::readFile(entry.path(), maxSessionRecordBytes), entry.last_write_time()});
    }
    return result;
}
struct Fixture {
    const ContentSet &content;
    fs::path home;
    GameSession session;
    OnboardingProfile profile;
    Fixture(const ContentSet &selected, fs::path path) : content(selected), home(std::move(path)) {
        fs::create_directory(home);
        profile = {{{"Agent"}, {"tutorial-private-key"}}, {3, true}, OnboardingProfile::Stage::GatewaySelected,
                   captureOnboardingIdentity(content)};
        const OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Tutorial fixture checkpoint failed");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const Image mask{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)};
        auto opening = prepareSession(SessionStorage(home), content, profile, [&](ScriptCancellation token) {
            return createSession(content, profile, mask, SessionRandom(12345), std::move(token));
        });
        session.publish(opening, content);
        session.state()->bootComplete = true;
    }
};
struct IdleTask final : Task {
    void tick(std::int32_t) override {}
    void cancel() noexcept override {}
};
std::string lesson(const TutorialProgression &rule) {
    return rule.snapshot().lesson ? rule.snapshot().lesson->id : std::string{};
}
bool at(const TutorialProgression &rule, std::string_view id) {
    return lesson(rule) == "org.hackerelite.base:tutorial." + std::string(id);
}
void next(TutorialProgression &rule, TutorialObservation observation = {}) {
    const auto before = rule.snapshot().revision;
    rule.update(TutorialEvent::Continue, observation);
    require(rule.snapshot().revision == before, "Next emitted a lesson or advanced immediately");
    rule.update(TutorialEvent::Tick, observation);
    require(rule.snapshot().revision == before + 1, "Eligible Tick did not publish exactly one lesson");
}
// Follow the public lesson/outcome contract, stopping at an observable checkpoint.
// No test-side numeric cursor or copy of the Lua graph is used.
void reach(TutorialProgression &rule, std::string_view destination) {
    for (unsigned n = 0; n < 40; ++n) {
        if (at(rule, destination)) return;
        require(rule.snapshot().lesson.has_value(), "Tutorial suspended before checkpoint");
        if (rule.snapshot().lesson->canContinue) { next(rule); continue; }
        TutorialObservation observation;
        if (at(rule, "desktop.hardware.open")) observation.pane = TutorialPane::Hardware;
        else if (at(rule, "desktop.memory.open")) observation.pane = TutorialPane::Memory;
        else if (at(rule, "desktop.status.open")) observation.pane = TutorialPane::Status;
        else if (at(rule, "desktop.finance.open")) observation.pane = TutorialPane::Finance;
        else if (at(rule, "desktop.map.open")) observation.map = TutorialMap::Expanded;
        else if (at(rule, "desktop.mail.open")) observation.pane = TutorialPane::Mail;
        else if (at(rule, "desktop.mission.open")) observation.pane = TutorialPane::Mission;
        else require(at(rule, "desktop.map.close") || at(rule, "desktop.mission.close"), "Unknown tutorial objective");
        const auto before = rule.snapshot().revision;
        rule.update(TutorialEvent::Tick, observation);
        require(rule.snapshot().revision == before + 1, "Real semantic observation did not satisfy objective");
    }
    throw std::runtime_error("Tutorial checkpoint was not reached");
}
bool same(const TutorialSnapshot &a, const TutorialSnapshot &b) {
    return a.state == b.state && a.revision == b.revision && a.lesson.has_value() == b.lesson.has_value() &&
        (!a.lesson || (a.lesson->id == b.lesson->id && a.lesson->narrativeId == b.lesson->narrativeId &&
                      a.lesson->narrative.message.text == b.lesson->narrative.message.text && a.lesson->canContinue == b.lesson->canContinue &&
                      a.lesson->hints == b.lesson->hints));
}
struct CopierCommit final : FileCopierPresentationCommit {
    void publish() noexcept override {}
};
struct CopierView final : FileCopierPresentation {
    bool visible = true;
    bool active() const noexcept override { return visible; }
    std::unique_ptr<FileCopierPresentationCommit> prepare(const FileCopierChange &) override {
        return std::make_unique<CopierCommit>();
    }
};
void chapterTwo(const ContentSet &content, const fs::path &home, std::string locale) {
    Fixture fixture(content, home);
    auto &session = fixture.session;
    auto &state = *session.state();
    const auto stored = files(home);
    const auto account = state.account;
    const auto random = state.randomSeed;
    const auto missionCount = state.missions.size(), messageCount = state.messages.size();
    state.connected = true;
    state.route = {"127.0.0.1", "128.185.0.8"};
    state.speed = 1;
    const auto source = state.gateway.files.insert({"Copy source", 1, 1, 0, 0, 1, 0});
    require(source.has_value(), "Cannot prepare copier source");
    GatewayDefinitions definitions;
    const auto text = "Header\nnumgateways 1\n" + state.gateway.definition +
                      "\n0 4 4 0 2 200 200 200 Synthetic\ncpu 1 2 3 4 5 6 7 8\nmem 1 2 3 4 5 6 7 8\nsec 1 2 3 4\nmodem "
                      "1 2\npower 3 4\n";
    definitions.load({reinterpret_cast<const std::uint8_t *>(text.data()), text.size()});
    TutorialProgression rule(content, session, locale);
    TutorialObservation observation;
    std::uint32_t now = 0;
    TaskHandle copier, second;
    auto firstView = std::make_shared<CopierView>(), secondView = std::make_shared<CopierView>();
    const auto cpu = [&] {
        now += 101;
        session.updateTasks([&] { return now; });
    };
    const auto launch = [&](std::string title, float version) {
        const auto task = session.runInstalledSoftware(title, version, content, locale, &definitions);
        require(task.has_value(), "Cannot launch the real installed task for the chapter predicate");
        return *task;
    };
    const auto bind = [&](TaskHandle task) {
        session.tasks()->select(task);
        const auto index = std::ranges::find_if(state.gateway.files.entries(),
                                                [&](const auto &entry) { return entry && entry->id == *source; }) -
                           state.gateway.files.entries().begin();
        const auto slot = state.gateway.files.memoryIndex(static_cast<std::int32_t>(index));
        auto target = session.prepareGatewayFileTarget({*source, slot});
        session.commitFileTarget(target);
    };
    const auto advance = [&] {
        if (rule.snapshot().lesson->canContinue) {
            next(rule, observation);
            return;
        }
        const auto id = lesson(rule);
        const auto expectedHint = id.ends_with("connection.disconnect") || id.ends_with("software.disconnect") ||
                                          id.ends_with("route.disconnect")
                                      ? TutorialHint::Disconnect
                                  : id.ends_with("connection.opening") ? TutorialHint::WelcomeContinue
                                  : id.ends_with("files.copying")      ? TutorialHint::ThirdTaskIncrease
                                  : id.ends_with("mission.reply")      ? TutorialHint::MissionReply
                                  : id.ends_with("mission.attach")     ? TutorialHint::AttachFile
                                  : id.ends_with("mission.send")       ? TutorialHint::SendMail
                                                                       : TutorialHint::Body;
        if (expectedHint != TutorialHint::Body)
            require(rule.snapshot().lesson->hints == std::vector{expectedHint},
                    "Chapter-two lesson lost its semantic hint");
        if (id.ends_with("mission.open") || id.ends_with("mission.reopen")) observation.pane = TutorialPane::Mission;
        else if (id.ends_with("connection.disconnect") || id.ends_with("software.disconnect") ||
                 id.ends_with("password.target") || id.ends_with("route.disconnect") ||
                 id.ends_with("connection.leave")) {
            state.connected = false;
            state.route = {"127.0.0.1"};
        } else if (id.ends_with("connection.test")) {
            state.connected = true;
            state.route = {"127.0.0.1", "128.185.0.4"};
        } else if (id.ends_with("connection.opening") || id.ends_with("connection.return") ||
                   id.ends_with("connection.bypass")) {
            state.connected = true;
            state.route.back() = "128.185.0.4";
            observation.remotePage = TutorialRemotePage::UserId;
        } else if (id.ends_with("software.internal")) {
            state.connected = true;
            state.route = {"127.0.0.1", "128.185.0.8"};
        } else if (id.ends_with("internal.login")) observation.remotePage = TutorialRemotePage::MainMenu;
        else if (id.ends_with("software.upgrades") || id.ends_with("trace.shop")) {
            state.connected = true;
            state.route = {"127.0.0.1", "128.185.0.8"};
            observation.remotePage = TutorialRemotePage::SoftwareSales;
        } else if (id.ends_with("software.buy-password")) {
            require(state.gateway.files.insert({"Password_Breaker", 2, 0, 0, 0, 1, 3}).has_value(),
                    "Cannot prepare installed breaker");
        } else if (id.ends_with("software.open-menu")) observation.softwareMenuOpen = true;
        else if (id.ends_with("software.launch-password") || id.ends_with("password.start"))
            launch("Password_Breaker", 1);
        else if (id.ends_with("trace.launch")) launch("Trace_Tracker", 1);
        else if (id.ends_with("route.map")) observation.map = TutorialMap::Expanded;
        else if (id.ends_with("route.internic")) state.route.push_back("458.615.48.651");
        else if (id.ends_with("route.public")) state.route.push_back("234.773.0.666");
        else if (id.ends_with("route.internal")) state.route.push_back("128.185.0.8");
        else if (id.ends_with("route.target")) state.route.push_back("128.185.0.4");
        else if (id.ends_with("route.connect")) state.connected = true;
        else if (id.ends_with("password.target-again")) observation.remotePage = TutorialRemotePage::MainMenu;
        else if (id.ends_with("files.open")) observation.remotePage = TutorialRemotePage::FileServer;
        else if (id.ends_with("files.copier-start")) {
            copier = launch("File_Copier", 1);
            session.attachFileCopier(copier, firstView);
        } else if (id.ends_with("files.target")) {
            bind(copier);
            cpu();
        } else if (id.ends_with("files.copying")) {
            for (unsigned n = 0; n < 1000 && session.fileCopier(copier)->phase != FileCopierPhase::Destination; ++n)
                cpu();
        } else if (id.ends_with("files.memory")) observation.pane = TutorialPane::Memory;
        else if (id.ends_with("files.pickup")) session.tasks()->select(second);
        else if (id.ends_with("files.store")) {
            require(state.gateway.files.insert({"Uplink test data", 1, 0, 0, 0, 1, 0}).has_value(),
                    "Cannot prepare committed possession");
        } else if (id.ends_with("mission.reply")) observation.pane = TutorialPane::Composer;
        else if (id.ends_with("mission.attach")) observation.attachmentTitle = "Uplink test data";
        else if (id.ends_with("mission.send")) {
            observation.pane = TutorialPane::None;
            observation.attachmentTitle.clear();
        } else throw std::runtime_error("Unhandled chapter-two objective: " + id);
        const auto revision = rule.snapshot().revision;
        rule.update(TutorialEvent::Tick, observation);
        require(rule.snapshot().revision == revision + 1,
                "Chapter predicate failed or cascaded through multiple lessons");
    };
    const auto reachHack = [&](std::string_view destination) {
        for (unsigned n = 0; n < 90 && !at(rule, destination); ++n) {
            require(rule.snapshot().lesson.has_value(), "Chapter suspended before checkpoint");
            advance();
        }
        require(at(rule, destination), "Chapter-two checkpoint was not reached");
    };
    rule.update(TutorialEvent::SelectHack);
    require(at(rule, "hack.welcome"), "Chapter two required completion of chapter one");
    reachHack("hack.connection.test");
    state.connected = true;
    state.route = {"127.0.0.1", "128.185.0.8"};
    rule.update(TutorialEvent::Tick, observation);
    require(at(rule, "hack.connection.wrong-site") && rule.snapshot().lesson->canContinue,
            "Wrong site did not offer the native retry");
    advance();
    require(at(rule, "hack.connection.disconnect"), "Wrong-site retry did not rewind through disconnect");
    rule.update(TutorialEvent::SelectHack);
    reachHack("hack.mission.aim");
    state.connected = false;
    state.route = {"127.0.0.1"};
    const auto silent = rule.snapshot().revision;
    rule.update(TutorialEvent::Continue, observation);
    rule.update(TutorialEvent::Tick, observation);
    require(at(rule, "hack.mission.aim") && rule.snapshot().revision == silent,
            "Disconnected entry invented a caption or flag outcome");
    rule.update(TutorialEvent::Tick, observation);
    require(at(rule, "hack.connection.test"), "Silent entry cascaded or lost its actual completion predicate");
    reachHack("hack.password.target");
    rule.update(TutorialEvent::Tick, observation);
    require(at(rule, "hack.password.target"), "Inherited Next latch bypassed the actual disconnect predicate");
    reachHack("hack.trace.buy");
    require(state.gateway.files.insert({"Trace_Tracker", 2, 0, 0, 0, 1, 2}).has_value(), "Cannot prepare low tracker");
    rule.update(TutorialEvent::Tick, observation);
    require(at(rule, "hack.trace.buy"), "Tracker below the minimum satisfied the purchase gate");
    require(state.gateway.files.insert({"Trace_Tracker", 2, 0, 0, 0, 3, 2}).has_value(),
            "Cannot prepare higher duplicate tracker");
    rule.update(TutorialEvent::Tick, observation);
    require(at(rule, "hack.trace.launch"), "Higher duplicate version did not satisfy the native minimum");
    for (const auto reset : {"hack.route.public", "hack.route.internal", "hack.route.target"}) {
        reachHack(reset);
        state.route = {"127.0.0.1"};
        rule.update(TutorialEvent::Tick, observation);
        require(at(rule, "hack.route.explain"), "Size-one reset did not re-enter the route explanation");
    }
    reachHack("hack.files.target");
    second = launch("File_Copier", 1);
    session.attachFileCopier(second, secondView);
    firstView->visible = false;
    bind(second);
    cpu();
    require(session.fileCopier(second)->phase == FileCopierPhase::Downloading, "Second copier did not begin work");
    rule.update(TutorialEvent::Tick, observation);
    require(at(rule, "hack.files.target"), "A later copier satisfied the first copier's phase predicate");
    firstView->visible = true;
    reachHack("hack.files.store");
    rule.update(TutorialEvent::Tick, observation);
    require(at(rule, "hack.files.store"), "Download/selection impersonated committed file possession");
    reachHack("hack.mission.attach");
    observation.attachmentTitle = "Other";
    rule.update(TutorialEvent::Tick, observation);
    require(at(rule, "hack.mission.attach"), "An unrelated attachment satisfied the exact-title gate");
    reachHack("hack.mission.complete");
    require(rule.snapshot().lesson->hints.empty(), "Composer removal left a Send hint in later narration");
    require(state.missions.size() == missionCount && state.messages.size() == messageCount &&
                state.account == account && state.randomSeed == random,
            "Optimistic narration completed a mission, sent mail, paid or changed RNG");
    reachHack("hack.complete");
    advance();
    require(!rule.snapshot().lesson && files(home) == stored,
            "Chapter two failed to return to the menu or wrote storage");
    rule.update(TutorialEvent::SelectHack);
    session.save(SessionStorage(home), content);
    const auto saved = files(home);
    auto opening = prepareSession(SessionStorage(home), content, fixture.profile, {});
    session.publish(opening, content);
    require(!rule.checkActive() && files(home) == saved, "Restore retained chapter-two state or rewrote the profile");
    TutorialProgression restarted(content, session, locale);
    require(at(restarted, "desktop.welcome") && !session.tasks()->first("File_Copier"),
            "Restore resumed a chapter/task bookmark");
}
void chapterThree(const ContentSet &content, const fs::path &home, std::string locale) {
    Fixture fixture(content, home);
    auto &state = *fixture.session.state();
    const auto stored = files(home);
    const auto initial = encodeSessionRecord(state, content);
    TutorialProgression rule(content, fixture.session, locale);
    rule.update(TutorialEvent::SelectFuture);
    require(at(rule, "future.welcome"), "Chapter three required an earlier chapter");
    unsigned narrated = 0;
    for (unsigned guard = 0; rule.snapshot().lesson && guard < 32; ++guard) {
        ++narrated;
        const auto id = lesson(rule);
        require(id.starts_with("org.hackerelite.base:tutorial.future."), "Chapter three crossed chapters");
        require(rule.snapshot().lesson->narrative.message.locale == "en" &&
                    rule.snapshot().lesson->narrative.message.usedFallback == (locale != "en"),
                "Future narrative lost English selection or missing-locale fallback");
        constexpr std::array<std::string_view, 7> objectives{
            "future.internal.connect", "future.internal.login", "future.missions.open", "future.missions.close",
            "future.help.open", "future.help.close", "future.gateway.open"};
        const bool objective = std::ranges::any_of(objectives, [&](auto suffix) { return at(rule, suffix); });
        require(rule.snapshot().lesson->canContinue == !objective,
                "Chapter-three Next eligibility differs from the native entry flags");
        const auto before = encodeSessionRecord(state, content);
        if (rule.snapshot().lesson->canContinue) {
            if (at(rule, "future.missions.available"))
                require(!state.missionBoard || state.missionBoard->offers.empty(), "Tour invented available missions");
            if (at(rule, "future.clock.accelerate"))
                require(rule.snapshot().lesson->hints == std::vector{TutorialHint::Pause, TutorialHint::NormalSpeed,
                                                                     TutorialHint::FastSpeed,
                                                                     TutorialHint::FastestSpeed},
                        "Future speed hints differ");
            else
                require(rule.snapshot().lesson->hints.empty(), "Future retained unrelated hints");
            next(rule);
        } else {
            const auto blocked = rule.snapshot();
            TutorialObservation view;
            view.remotePage = TutorialRemotePage::Other;
            rule.update(TutorialEvent::Continue, view);
            rule.update(TutorialEvent::Tick, view);
            require(same(blocked, rule.snapshot()), "Disabled Next or wrong page satisfied a future gate");
            state.connected = true;
            state.route = {"127.0.0.1", "128.185.0.4"};
            view.remotePage = at(rule, "future.missions.open")  ? TutorialRemotePage::MissionBoard
                              : at(rule, "future.help.open")    ? TutorialRemotePage::HelpRoot
                              : at(rule, "future.gateway.open") ? TutorialRemotePage::GatewayCatalogue
                                                                : TutorialRemotePage::MainMenu;
            rule.update(TutorialEvent::Tick, view);
            require(same(blocked, rule.snapshot()), "Wrong host satisfied a chapter-three page gate");
            state.route = {"127.0.0.1", "128.185.0.8"};
            if (at(rule, "future.internal.connect"))
                view.remotePage = TutorialRemotePage::UserId;
            else if (at(rule, "future.internal.login") || at(rule, "future.missions.close")) {
                view.remotePage = TutorialRemotePage::HelpDocument;
                rule.update(TutorialEvent::Tick, view);
                require(same(blocked, rule.snapshot()), "Help document satisfied MenuScreen type 33");
                view.remotePage = TutorialRemotePage::HelpMenu;
            } else if (at(rule, "future.help.open") || at(rule, "future.help.close")) {
                view.remotePage = TutorialRemotePage::HelpMenu;
                rule.update(TutorialEvent::Tick, view);
                require(same(blocked, rule.snapshot()), "Help category satisfied an exact root/main-menu gate");
                view.remotePage =
                    at(rule, "future.help.open") ? TutorialRemotePage::HelpRoot : TutorialRemotePage::MainMenu;
            }
            rule.update(TutorialEvent::Tick, view);
            require(rule.snapshot().revision == blocked.revision + 1,
                    "Correct future observation did not advance once");
            // Restore only the connection facts supplied by this policy fixture.
            state.connected = false;
            state.route = {"127.0.0.1"};
        }
        require(encodeSessionRecord(state, content) == before && files(home) == stored,
                "Tutorial narrative changed world, RNG or stored state");
    }
    require(narrated == 28 && !rule.snapshot().lesson && encodeSessionRecord(state, content) == initial,
            "Chapter three did not return to the shared menu after all native captions");
    rule.update(TutorialEvent::SelectFuture);
    rule.update(TutorialEvent::Skip);
    require(!rule.snapshot().lesson, "Future Skip did not suspend");
    rule.update(TutorialEvent::SelectFuture);
    fixture.session.save(SessionStorage(home), content);
    const auto saved = files(home);
    auto opening = prepareSession(SessionStorage(home), content, fixture.profile, {});
    fixture.session.publish(opening, content);
    require(!rule.checkActive() && files(home) == saved, "Restore retained chapter three or rewrote storage");
    TutorialProgression restarted(content, fixture.session, locale);
    require(at(restarted, "desktop.welcome"), "Restore resumed a future chapter bookmark");
}
void run(const fs::path &dataPath, const fs::path &base, const fs::path &root, const fs::path &example) {
    const IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    chapterTwo(content, root / "hack-en", "en");
    chapterTwo(content, root / "hack-fallback", "fr");
    chapterThree(content, root / "future-en", "en");
    chapterThree(content, root / "future-fallback", "fr");
    Fixture fixture(content, root / "active");
    auto &session = fixture.session;
    const auto disk = files(fixture.home);
    const auto world = encodeSessionRecord(*session.state(), content);
    TutorialProgression rule(content, session, "en");
    require(rule.provider() == "org.hackerelite.base:tutorial.progression" && at(rule, "desktop.welcome"), "Wrong initial selected lesson");
    require(rule.snapshot().lesson->hints == std::vector{TutorialHint::Body}, "Welcome omitted its body hint");
    rule.update(TutorialEvent::Tick);
    require(rule.snapshot().revision == 1, "Unlatched Tick advanced");
    rule.update(TutorialEvent::Continue);
    rule.update(TutorialEvent::Continue);
    require(at(rule, "desktop.welcome") && rule.snapshot().revision == 1, "Repeated Next skipped lessons");
    rule.update(TutorialEvent::Tick, {TutorialPane::Hardware});
    require(at(rule, "desktop.move"), "One Tick cascaded through satisfied objectives");
    require(rule.snapshot().lesson->hints.empty(), "Move lesson retained welcome hint");
    next(rule, {TutorialPane::Hardware});
    require(rule.snapshot().lesson->hints == std::vector{TutorialHint::Hardware}, "Hardware objective omitted its hint");
    require(at(rule, "desktop.hardware.open") && !rule.snapshot().lesson->canContinue, "Hardware objective entry changed");
    rule.update(TutorialEvent::Continue);
    rule.update(TutorialEvent::Tick);
    require(at(rule, "desktop.hardware.open"), "Disabled Next/inherited latch bypassed Hardware");
    rule.update(TutorialEvent::Tick, {TutorialPane::Hardware});
    require(at(rule, "desktop.hardware.gateway"), "Already-open pane did not satisfy next eligible Tick");
    rule.update(TutorialEvent::Tick, {TutorialPane::Hardware});
    require(at(rule, "desktop.hardware.gateway"), "New narrative inherited a stale latch");
    reach(rule, "desktop.clock.speed");
    require(rule.snapshot().lesson->hints == std::vector{TutorialHint::Pause, TutorialHint::NormalSpeed,
        TutorialHint::FastSpeed, TutorialHint::FastestSpeed}, "Clock lesson lost its four native hints");
    reach(rule, "desktop.map.close");
    rule.update(TutorialEvent::Tick, {TutorialPane::None, TutorialMap::Hidden});
    require(at(rule, "desktop.map.close"), "Hidden map was treated as compact");
    rule.update(TutorialEvent::Tick);
    require(rule.snapshot().lesson->hints == std::vector{TutorialHint::FirstMail}, "Welcome mail omitted its hint");
    require(at(rule, "desktop.mail.open") && !rule.snapshot().lesson->canContinue, "Welcome mail branch lost inherited Next flag");
    rule.update(TutorialEvent::Continue);
    rule.update(TutorialEvent::Tick);
    require(at(rule, "desktop.mail.open"), "Welcome mail accepted disabled Next");
    reach(rule, "desktop.mission.open");
    rule.update(TutorialEvent::Continue);
    rule.update(TutorialEvent::Tick);
    require(at(rule, "desktop.mission.open"), "Mission gate accepted the inherited Next latch");
    reach(rule, "desktop.mission.close");
    rule.update(TutorialEvent::Tick, {TutorialPane::Mission});
    require(at(rule, "desktop.mission.close"), "Mission-close gate ignored pane state");
    reach(rule, "desktop.complete");
    next(rule);
    require(!rule.snapshot().lesson, "Chapter did not suspend at its native endpoint");
    const auto suspended = rule.snapshot();
    rule.update(TutorialEvent::Continue);
    rule.update(TutorialEvent::Tick, {TutorialPane::Mission});
    require(same(suspended, rule.snapshot()), "Suspended tutorial advanced");
    rule.update(TutorialEvent::SelectDesktop);
    next(rule);
    rule.update(TutorialEvent::Skip);
    require(!rule.snapshot().lesson, "Skip did not suspend");
    rule.update(TutorialEvent::Recreate);
    require(at(rule, "desktop.welcome"), "Recreation did not clear menu mode/restart");
    rule.update(TutorialEvent::Tick);
    require(at(rule, "desktop.welcome"), "Recreation retained Next latch");
    const auto valid = rule.snapshot();
    rejects([&] { rule.update(static_cast<TutorialEvent>(99)); }, "Invalid tutorial");
    rejects([&] { rule.update(TutorialEvent::Tick, {static_cast<TutorialPane>(99)}); }, "Invalid tutorial");
    rejects([&] { rule.update(TutorialEvent::Tick, {TutorialPane::None, static_cast<TutorialMap>(99)}); }, "Invalid tutorial");
    require(rule.checkActive() && same(valid, rule.snapshot()), "Bad caller observations poisoned the rule");
    require(encodeSessionRecord(*session.state(), content) == world && files(fixture.home) == disk,
            "Tutorial changed world, RNG, profile or storage");

    const auto mail = session.state()->messages;
    const auto missions = session.state()->missions;
    {
        const auto selected = ContentSet::load({base, root / "sender-input"}, &data);
        Fixture input(selected, root / "sender-input-active");
        TutorialProgression rule(selected, input.session, "en");
        require(rule.snapshot().lesson->narrativeId == input.session.state()->messages.front().from.key,
                "Custom provider did not receive the actual first sender reference");
        input.session.state()->messages.front().from.key = "org.hackerelite.base:session.owner.uplink";
        rule.update(TutorialEvent::Tick);
        require(rule.snapshot().lesson->narrativeId == "org.hackerelite.base:session.owner.uplink",
                "Sender input was cached or classified by C++ instead of passed to the provider");
    }
    for (const bool missing : {false, true}) {
        session.state()->messages = mail;
        if (missing) session.state()->messages.clear();
        else session.state()->messages.front().from.key = "org.hackerelite.base:session.mail.welcome.subject";
        rule.update(TutorialEvent::Recreate);
        reach(rule, "desktop.mail.open");
        require(rule.snapshot().lesson->canContinue && rule.snapshot().lesson->narrativeId.ends_with("mail.none.prompt"), "Missing/other mail branch changed");
        require(rule.snapshot().lesson->hints.empty(), "Generic mail lesson hinted at a welcome message");
        next(rule);
        require(at(rule, missing ? "desktop.missions.queue" : "desktop.mail.welcome"), "Mail entry redirect changed");
    }
    session.state()->messages = mail;
    session.state()->messages.front().subject.key = "org.hackerelite.base:session.mail.welcome.from";
    rule.update(TutorialEvent::Recreate);
    reach(rule, "desktop.mail.open");
    require(!rule.snapshot().lesson->canContinue &&
                rule.snapshot().lesson->hints == std::vector{TutorialHint::FirstMail},
            "A changed subject bypassed the welcome sender gate");
    session.state()->messages = mail;
    rule.update(TutorialEvent::Recreate);
    reach(rule, "desktop.mail.open");
    session.state()->messages.clear();
    rule.update(TutorialEvent::Tick, {TutorialPane::Mail});
    require(at(rule, "desktop.missions.queue"), "Mail deleted during the lesson did not redirect on entry");
    session.state()->messages = mail;
    for (const bool missing : {false, true}) {
        session.state()->missions = missions;
        if (missing) session.state()->missions.clear();
        else session.state()->missions.front().employer.key = "org.hackerelite.base:session.mail.welcome.from";
        rule.update(TutorialEvent::Recreate);
        reach(rule, "desktop.missions.queue");
        next(rule);
        require(at(rule, "desktop.complete"), "Missing/other mission did not redirect to the ending");
    }
    session.state()->missions = missions;

    const auto translated = ContentSet::load({base, root / "translation"}, &data);
    require(translated.sha256() == content.sha256(), "Translation changed gameplay identity");
    require(formatSessionText(translated, "en", session.state()->messages.front().from) == "Localized sender" &&
            formatSessionText(translated, "en", session.state()->messages.front().subject) == "Localized welcome" &&
            formatSessionText(translated, "en", session.state()->missions.front().employer) == "Localized employer", "Translation fixture was not active");
    TutorialProgression localized(translated, session, "en");
    require(localized.snapshot().lesson->narrative.message.text == "A\u0301 translated lesson", "Rule bypassed translation selection");
    reach(localized, "desktop.mail.open");
    require(!localized.snapshot().lesson->canContinue, "Translated sender changed objective identity");
    reach(localized, "desktop.mission.open");
    TutorialProgression fallback(content, session, "fr");
    require(fallback.snapshot().lesson->narrative.message.locale == "en" && fallback.snapshot().lesson->narrative.message.usedFallback, "Fallback narrative was not selected");
    reach(fallback, "desktop.complete");

    const auto custom = ContentSet::load({base, example}, &data);
    rejects([&] { TutorialProgression wrong(custom, session, "en"); }, "gameplay identity");
    Fixture customFixture(custom, root / "custom-active");
    const auto customWorld = encodeSessionRecord(*customFixture.session.state(), custom);
    TutorialProgression replacement(custom, customFixture.session, "en");
    require(replacement.provider() == "org.example.tutorial:tutorial" && lesson(replacement) == "org.example.tutorial:inspect-finance", "Custom provider was not selected");
    require(replacement.snapshot().lesson->hints == std::vector{TutorialHint::Finance}, "Custom provider did not choose Finance hint");
    require(replacement.snapshot().lesson->narrative.provider == "org.example.tutorial", "Custom narrative ownership changed");
    replacement.update(TutorialEvent::SelectFuture);
    require(lesson(replacement) == "org.example.tutorial:inspect-finance", "Future selection bypassed custom tutorial");
    replacement.update(TutorialEvent::Tick, {TutorialPane::Hardware});
    replacement.update(TutorialEvent::Continue);
    require(replacement.snapshot().lesson.has_value(), "Custom objective fell back to native Next/Hardware");
    replacement.update(TutorialEvent::Tick, {TutorialPane::Finance});
    require(!replacement.snapshot().lesson && encodeSessionRecord(*customFixture.session.state(), custom) == customWorld, "Custom observation/effect contract failed");

    {
        const auto selected = ContentSet::load({base, root / "observations"}, &data);
        Fixture observed(selected, root / "observed-active");
        auto &world = *observed.session.state();
        const auto stored = files(observed.home);
        TutorialProgression facts(selected, observed.session, "en");
        const auto sample = [&](TutorialObservation input = {}) {
            const auto before = encodeSessionRecord(world, selected);
            facts.update(TutorialEvent::Tick, input);
            require(encodeSessionRecord(world, selected) == before && files(observed.home) == stored,
                    "Read-only tutorial facts changed world/RNG/storage");
            return facts.snapshot().state;
        };
        world.connected = false;
        world.route = {"127.0.0.1", "458.615.48.651", "128.185.0.4"};
        require((sample() & (1 | 2 | 64 | 8192)) == 64,
                "Disconnected prospective route impersonated an established remote host");
        world.connected = true;
        require((sample() & (1 | 2 | 64)) == (1 | 2 | 64), "Accepted connection/route facts were not refreshed");
        const auto file = world.gateway.files.insert({"Uplink test data", 1, 0, 0, 0, 1, 0});
        const auto low = world.gateway.files.insert({"Trace_Tracker", 2, 0, 0, 0, 1, 0});
        const auto high = world.gateway.files.insert({"Trace_Tracker", 2, 0, 0, 0, 3, 0});
        require(file && low && high && (sample() & (32 | 16384)) == (32 | 16384),
                "Lua could not inspect duplicate file titles and choose its own version threshold");
        world.gateway.files.erase(*high);
        require((sample() & 16384) == 0, "File snapshot cached an erased higher version");
        world.gateway.files.erase(*file);
        TutorialObservation input{TutorialPane::Composer, TutorialMap::Compact, TutorialRemotePage::FileServer, true,
                                  "Uplink test data"};
        require((sample(input) & (4 | 8 | 16 | 32 | 2048)) == (4 | 8 | 16 | 2048),
                "Live presentation facts were replaced by gateway possession or cached draft state");
        const auto accepted = facts.snapshot();
        input.remotePage = static_cast<TutorialRemotePage>(99);
        rejects([&] { facts.update(TutorialEvent::Tick, input); }, "Invalid tutorial");
        input.remotePage = TutorialRemotePage::None;
        input.pane = TutorialPane::None;
        rejects([&] { facts.update(TutorialEvent::Tick, input); }, "open composer");
        require(facts.checkActive() && same(accepted, facts.snapshot()), "Bad presentation facts poisoned the rule");
        input = {TutorialPane::Composer};
        input.attachmentTitle = std::string(64, 'x');
        rejects([&] { facts.update(TutorialEvent::Tick, input); }, "Invalid tutorial attachment");
        input.attachmentTitle = "\xff";
        rejects([&] { facts.update(TutorialEvent::Tick, input); }, "Invalid tutorial attachment");
        const auto task = observed.session.tasks()->add("File_Copier", 1, std::make_unique<IdleTask>());
        require((sample() & (128 | 256 | 512 | 4096)) == (512 | 4096),
                "A task title fabricated copier phases or lost current selection");
        observed.session.tasks()->completeTarget(task);
        require(observed.session.tasks()->isLastTarget(task) && (sample() & (512 | 1024)) == 1024,
                "Remembered last-target eligibility impersonated a current selected task");
        observed.session.tasks()->remove(task);
        while (world.gateway.files.entries().size() < FileBank::maxFiles)
            require(world.gateway.files.insert({"Other", 1, 0, 0, 0, 1, 0}).has_value(),
                    "Cannot fill observation bank");
        require((sample() & 16384) == 0, "Bounded full-bank enumeration exceeded the selected host budget");
        observed.session.reset();
        rejects([&] { facts.update(TutorialEvent::Tick); }, "inactive");
    }
    for (const auto variant :
         {"error",         "negative",    "fraction",       "wrong",          "duplicate",   "missing-text",
          "foreign-text",  "invalid-id",  "oversized-id",   "formatted-text", "host",        "budget",
          "unknown-hint",  "orphan-hint", "duplicate-hint", "hint-failure",   "hint-limit",  "file-zero",
          "file-fraction", "task-high",   "phase-missing",  "route-negative", "query-budget"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        Fixture invalid(selected, root / (std::string(variant) + "-active"));
        const auto beforeDisk = files(invalid.home);
        const auto beforeWorld = encodeSessionRecord(*invalid.session.state(), selected);
        TutorialProgression broken(selected, invalid.session, "en");
        const auto accepted = broken.snapshot();
        rejects([&] { broken.update(TutorialEvent::Tick); }, "org.example.flow:tutorial");
        require(!broken.checkActive() && same(accepted, broken.snapshot()), "Failed provider published partial state/outcome");
        rejects([&] { broken.update(TutorialEvent::Recreate); }, "inactive");
        require(encodeSessionRecord(*invalid.session.state(), selected) == beforeWorld && files(invalid.home) == beforeDisk, "Provider failure mutated world/storage");
    }
    rejects([&] { ContentSet::load({base, root / "signature"}, &data); }, "incompatible public contract");
    for (const auto variant : {"retired-v1", "retired-v2", "retired-v3", "retired-v4", "retired-v5"})
        rejects([&] { ContentSet::load({base, root / variant}, &data); }, "unsupported or duplicate required feature");
    for (const auto variant : {"feature", "module", "module-host", "module-query", "no-start"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        Fixture invalid(selected, root / (std::string(variant) + "-active"));
        rejects([&] { TutorialProgression broken(selected, invalid.session, "en"); });
    }
    const auto withState = ContentSet::load({base, root / "schema"}, &data);
    rejects([&] { decodeSessionRecord(world, fixture.profile, withState); },
            "unsupported-provider-state");
    rejects([&] { ContentSet::load({base, root / "requires"}, &data); }, "requires behaviors-v1");
    require(encodeSessionRecord(*session.state(), content) == world && files(fixture.home) == disk, "Rejected activation changed session/storage");

    auto token = std::make_shared<std::atomic_bool>(false);
    TutorialProgression cancelled(content, session, "en", {}, token);
    const auto accepted = cancelled.snapshot();
    token->store(true);
    rejects([&] { cancelled.update(TutorialEvent::Continue); }, "inactive");
    token->store(false);
    require(!cancelled.checkActive() && same(accepted, cancelled.snapshot()), "Cancellation did not latch");
    rejects([&] { cancelled.update(TutorialEvent::Recreate); }, "inactive");
    token->store(true);
    rejects([&] { TutorialProgression invalid(content, session, "en", {}, token); });
    token->store(false);
    session.state()->bootComplete = false;
    rejects([&] { TutorialProgression invalid(content, session, "en"); }, "booted session");
    session.state()->bootComplete = true;

    TutorialProgression live(content, session, "en");
    reach(live, "desktop.hardware.open");
    const SessionStorage storage(fixture.home);
    const auto beforeSave = live.snapshot();
    session.save(storage, content);
    require(live.checkActive() && same(beforeSave, live.snapshot()), "Ordinary save stopped or restarted live tutorial");
    const auto saved = files(fixture.home);
    auto opening = prepareSession(storage, content, fixture.profile, {});
    session.publish(opening, content);
    require(!live.checkActive(), "Restored session kept old task context active");
    rejects([&] { live.update(TutorialEvent::Tick, {TutorialPane::Hardware}); }, "inactive");
    TutorialProgression restarted(content, session, "en");
    require(at(restarted, "desktop.welcome") && restarted.snapshot().revision == 1 && files(fixture.home) == saved, "Restored relaunch resumed a bookmark or wrote storage");
    session.reset();
    require(!restarted.checkActive(), "Reset retained tutorial ownership");
    rejects([&] { TutorialProgression invalid(content, session, "en"); }, "booted session");
    std::cout << "Tutorial default/custom lessons, branches, catalogs, transactions, cancellation and transient restore passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5) return 2;
        run(fs::path(argv[1]), fs::path(argv[2]), fs::path(argv[3]), fs::path(argv[4]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
