// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/access_codes.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "company_world_fixture.h"
#include <functional>
#include <iostream>

using namespace HackerElite;
namespace fs = std::filesystem;
namespace {
void require(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
}
template <class F> void rejects(F operation, std::string_view message = {}) {
    try {
        operation();
    } catch (const std::exception &error) {
        require(message.empty() || std::string_view(error.what()).find(message) != std::string_view::npos,
                "Unexpected password task rejection");
        return;
    }
    throw std::runtime_error("Expected password task rejection");
}
struct Commit final : PasswordPresentationCommit {
    std::function<void()> apply;
    explicit Commit(std::function<void()> operation) : apply(std::move(operation)) {}
    void publish() noexcept override { apply(); }
};
struct Window final : PasswordTaskPresentation {
    bool visible = true;
    unsigned publications = 0, events = 0;
    PasswordTaskSnapshot snapshot;
    PasswordBreakerStatus status = PasswordBreakerStatus::Idle;
    std::function<void(const PasswordTaskChange &)> preflight;
    bool active() const noexcept override { return visible; }
    std::unique_ptr<PasswordPresentationCommit> prepare(const PasswordTaskChange &change) override {
        if (preflight) preflight(change);
        return std::make_unique<Commit>([this, value = change]() mutable {
            snapshot = std::move(value.snapshot);
            status = value.status;
            events += value.lockedEvents;
            ++publications;
        });
    }
};
struct Field final : PasswordTargetPresentation {
    bool live = true;
    std::string name, code;
    unsigned publications = 0;
    std::function<void(bool)> preflight;
    bool active() const noexcept override { return live; }
    std::unique_ptr<PasswordPresentationCommit> prepare(std::optional<std::string_view> newName,
                                                        std::optional<std::string_view> newCode) override {
        if (preflight) preflight(newCode.has_value());
        std::optional<std::string> n, c;
        if (newName) n = *newName;
        if (newCode) c = *newCode;
        return std::make_unique<Commit>([this, n = std::move(n), c = std::move(c)]() mutable {
            if (n) name.swap(*n);
            if (c) code.swap(*c);
            ++publications;
        });
    }
};
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
    std::uint32_t now = 0;
    Fixture(const ContentSet &selected, fs::path directory, bool company = false)
        : content(selected), home(std::move(directory)), profile{{"Agent", "task-private-key"},
                                                                 {3, true},
                                                                 OnboardingProfile::Stage::GatewaySelected,
                                                                 captureOnboardingIdentity(content)} {
        fs::create_directory(home);
        const OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Profile setup failed");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(SessionStorage(home), content, profile, [&](ScriptCancellation token) {
            auto state = createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                       SessionRandom(12345), token);
            if (company) Test::addCompanyWorld(state);
            return state;
        });
        session.publish(opening, content);
        session.state()->bootComplete = true;
        session.state()->speed = 1;
        connect("128.185.0.8");
        auto login = session.prepareAuthentication("Agent", "task-private-key");
        require(bool(login), "Market login failed");
        session.commitAuthentication(*login);
        auto purchase = session.prepareSoftwarePurchase("password-breaker", 1, content);
        require(purchase.outcome() == SoftwarePurchaseOutcome::Purchased, "Real Password Breaker purchase failed");
        session.commitSoftwarePurchase(purchase, content);
        connect("128.185.0.4");
        session.updateTasks([&] { return now; });
    }
    void connect(std::string address) {
        auto connection = session.prepareConnection({"127.0.0.1", std::move(address)}, true, content);
        session.commitConnection(connection);
    }
    TaskHandle launch() {
        const auto handle = session.runInstalledSoftware("Password_Breaker", 1, content, "en");
        require(bool(handle), "Installed Password Breaker was rejected");
        return *handle;
    }
    void step() {
        now += 100;
        session.updateTasks([&] { return now; });
    }
    void finish(TaskHandle handle) {
        for (int i = 0; i < 200 && session.passwordBreaker(handle); ++i)
            step();
        require(!session.passwordBreaker(handle), "Password task did not finish");
    }
};
void defaults(const ContentSet &content, const fs::path &root) {
    {
        Fixture ordinary(content, root / "ordinary", true);
        ordinary.connect(Test::companyInternal);
        auto &session = ordinary.session;
        auto window = std::make_shared<Window>();
        auto field = std::make_shared<Field>();
        auto target = session.openUserIdPasswordTarget(field);
        const auto handle = ordinary.launch();
        const auto seed = session.state()->randomSeed;
        session.attachPasswordBreaker(handle, window);
        require(session.targetPasswordBreaker(handle, target, ""), "Ordinary target rejected its stored admin record");
        PasswordBreakerRule expected(content);
        const auto reference = expected.target("ordinary-private-key", 45, 1, 0, SessionRandom(seed));
        require(session.passwordBreaker(handle)->progress == reference.progress &&
                    session.state()->randomSeed == reference.random.state() && session.security()->progress.tracing,
                "Ordinary target ignored canonical password/difficulty/security or trace setup");
        const std::vector<std::size_t> monitor{0};
        auto disabled = session.prepareSystemDisable({.systems=monitor});
        session.commitSecurity(disabled);
        require(!session.state()->findComputer(Test::companyInternal)->security.systems[0].enabled &&
                    !session.securityComputer()->systems[0].enabled &&
                    session.state()->randomSeed == reference.random.state(),
                "System publication changed password RNG or left detached security facts");
        for (int i = 0; i < 5000 && session.passwordBreaker(handle); ++i) ordinary.step();
        require(!session.passwordBreaker(handle) && field->code == "ordinary-private-key" && !session.remotePrincipal(),
                "Ordinary Password Breaker failed to discover its captured credential");
        auto login = session.prepareAuthentication("admin", field->code);
        require(bool(login), "Discovered ordinary credential did not authenticate");
        session.commitAuthentication(*login);
    }
    {
        Fixture ordinary(content, root / "ordinary-stale", true);
        ordinary.connect(Test::companyInternal);
        auto &session = ordinary.session;
        auto window = std::make_shared<Window>();
        auto field = std::make_shared<Field>();
        auto target = session.openUserIdPasswordTarget(field);
        const auto handle = ordinary.launch();
        session.attachPasswordBreaker(handle, window);
        session.targetPasswordBreaker(handle, target, "admin");
        const auto seed = session.state()->randomSeed;
        session.state()->companyWorld->computers[1].records.setField(1, "Password", "changed");
        ordinary.step();
        require(!session.passwordBreaker(handle) && field->code.empty() && session.state()->randomSeed == seed,
                "Changed canonical account facts kept password work or published a stale credential");
    }
    Fixture f(content, root / "default");
    auto &s = f.session;
    require(!s.runInstalledSoftware("Password_Breaker", 2, content, "en") &&
                !s.runInstalledSoftware("password_breaker", 1, content, "en"),
            "Admission ignored installed title/version");
    const auto h = f.launch(), duplicate = f.launch();
    require(h != duplicate && s.tasks()->selected() == duplicate && s.tasks()->record(h)->version == 1,
            "Task instances/version/selection differ");
    s.tasks()->remove(duplicate);
    require(s.security() && !s.security()->progress.tracing, "Waiting connection already traced a password task");
    const auto seed = s.state()->randomSeed;
    f.step();
    require(s.state()->randomSeed == seed && !s.passwordBreaker(h)->targeted, "Waiting task consumed RNG");
    auto w = std::make_shared<Window>();
    auto field = std::make_shared<Field>();
    auto target = s.openUserIdPasswordTarget(field);
    rejects([&] { s.targetPasswordBreaker(h, target, "admin"); });
    s.attachPasswordBreaker(h, w);
    s.tasks()->select(h);
    require(s.targetPasswordBreaker(h, target, ""), "Empty name did not resolve admin");
    require(field->name == "admin" && !s.tasks()->selected() && s.tasks()->isLastTarget(h) && !s.remotePrincipal() &&
                s.security()->progress.tracing,
            "Target granted access or stayed selected");
    PasswordBreakerRule reference(content);
    auto expected = reference.target("rosebud", 30, 1, 0, SessionRandom(seed));
    require(s.passwordBreaker(h)->progress == expected.progress && s.state()->randomSeed == expected.random.state(),
            "Target did not publish selected progress/RNG");
    w->visible = false;
    f.step();
    require(s.passwordBreaker(h)->progress == expected.progress && s.state()->randomSeed == expected.random.state(),
            "Hidden task performed work");
    w->visible = true;
    field->name = "edited-after-target";
    const auto codes = s.state()->codes;
    for (int i = 0; i < 200 && s.passwordBreaker(h); ++i) {
        expected = reference.advance("rosebud", expected.progress, {6, true, true}, expected.random);
        f.step();
        require(s.state()->randomSeed == expected.random.state(), "Dispatch RNG differs from selected rule");
        if (expected.status == PasswordBreakerStatus::Complete)
            require(!s.passwordBreaker(h), "Completed task retained");
        else
            require(s.passwordBreaker(h) && s.passwordBreaker(h)->progress == expected.progress,
                    "Shared CPU work differs from selected rule");
    }
    require(!s.passwordBreaker(h) && w->status == PasswordBreakerStatus::Complete && w->events == 7 &&
                field->code == "rosebud" && field->name == "edited-after-target" && !s.remotePrincipal(),
            "Completion did not reveal captured code without changing name/access");
    auto candidate = *s.state();
    candidate.codes = codes;
    candidate.rememberCode({"128.185.0.4", userIdAccessCode("admin", "rosebud")});
    require(s.state()->codes == candidate.codes, "Completion did not remember actual captured account");
    auto grant = s.prepareAuthentication("admin", field->code);
    require(bool(grant) && !s.remotePrincipal(), "Proceed preparation granted access early");
    s.commitAuthentication(*grant);
    require(s.remotePrincipal(), "Proceed did not authenticate discovered code");
}
void lifetimes(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "lifetimes");
    auto &s = f.session;
    const auto begin = [&] {
        const auto h = f.launch();
        auto w = std::make_shared<Window>();
        s.attachPasswordBreaker(h, w);
        return std::pair(h, w);
    };
    auto field = std::make_shared<Field>();
    auto target = s.openUserIdPasswordTarget(field);
    auto [h, w] = begin();
    const auto seed = s.state()->randomSeed;
    require(!s.targetPasswordBreaker(h, target, "unknown") && !s.passwordBreaker(h) && s.state()->randomSeed == seed &&
                field->code.empty(),
            "Missing account fabricated work");
    auto [retarget, rw] = begin();
    s.targetPasswordBreaker(retarget, target, "admin");
    for (int i = 0; i < 30 && s.passwordBreaker(retarget)->progress.locked == 0; ++i)
        f.step();
    const auto locked = s.passwordBreaker(retarget)->progress.locked;
    require(locked > 0, "Retarget fixture did not lock a byte");
    s.tasks()->select(retarget);
    s.targetPasswordBreaker(retarget, target, "admin");
    require(s.passwordBreaker(retarget)->progress.locked == locked &&
                s.passwordBreaker(retarget)->progress.counter == 0 &&
                s.passwordBreaker(retarget)->progress.guess == "xxxxxxx",
            "Retarget reset cursor or retained old mask");
    const auto before = s.state()->randomSeed;
    target.close();
    f.step();
    require(!s.passwordBreaker(retarget) && s.state()->randomSeed == before, "Closed form accepted work");
    for (int mode = 0; mode < 4; ++mode) {
        auto current = s.openUserIdPasswordTarget(field);
        auto [task, view] = begin();
        s.targetPasswordBreaker(task, current, "admin");
        const auto random = s.state()->randomSeed;
        if (mode == 0) field->live = false;
        if (mode == 1) f.connect("128.185.0.4");
        if (mode == 2) f.connect("128.185.0.8");
        if (mode == 3) s.state()->profile.registration.password = "changed";
        f.step();
        require(!s.passwordBreaker(task) && s.state()->randomSeed == random,
                "Stale control/connection/profile target survived");
        field->live = true;
        s.state()->profile.registration.password = "task-private-key";
        f.connect("128.185.0.4");
    }
    auto current = s.openUserIdPasswordTarget(field);
    auto [task, view] = begin();
    s.targetPasswordBreaker(task, current, "admin");
    view.reset();
    const auto random = s.state()->randomSeed;
    f.step();
    require(s.passwordBreaker(task) && s.state()->randomSeed == random, "Lost view did not hide work");
    auto replacement = std::make_shared<Window>();
    s.attachPasswordBreaker(task, replacement);
    f.step();
    require(s.state()->randomSeed != random, "Reattached task did not resume");
    s.tasks()->remove(task);
    auto [unselected, uw] = begin();
    s.tasks()->deselect();
    rejects([&] { s.targetPasswordBreaker(unselected, current, "admin"); });
    require(s.passwordBreaker(unselected), "Unselected intent retired valid task");
    s.tasks()->select(unselected);
    rejects([&] { s.targetPasswordBreaker(unselected, current, std::string(128, 'x')); });
    require(s.passwordBreaker(unselected), "Invalid name retired task before evaluation");
}
void failures(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "failures");
    auto &s = f.session;
    const auto other = s.startTutorial(content, "en");
    for (int mode = 0; mode < 6; ++mode) {
        auto field = std::make_shared<Field>();
        auto target = s.openUserIdPasswordTarget(field);
        auto view = std::make_shared<Window>();
        const auto h = f.launch();
        s.attachPasswordBreaker(h, view);
        auto expectedRandom = s.state()->randomSeed;
        const auto codes = s.state()->codes;
        if (mode == 0) field->preflight = [](bool) { throw std::runtime_error("field preparation failed"); };
        else
            view->preflight = [&](const PasswordTaskChange &) {
                if (mode == 1) throw std::runtime_error("window preparation failed");
                if (mode == 2) target.close();
                if (mode == 3) f.connect("128.185.0.4");
                if (mode == 4) s.attachPasswordBreaker(h, view);
                if (mode == 5) {
                    SessionRandom advanced(s.state()->randomSeed);
                    advanced.draw(0, 0);
                    expectedRandom = advanced.state();
                    s.state()->randomSeed = expectedRandom;
                }
            };
        rejects([&] { s.targetPasswordBreaker(h, target, ""); });
        require(!s.passwordBreaker(h) && s.tutorial(other) && s.tasks()->active() && view->publications == 0 &&
                    field->publications == 0 && s.state()->codes == codes &&
                    s.state()->randomSeed == expectedRandom,
                "Failed target leaked publication or killed unrelated task");
        require(s.security() && !s.security()->progress.tracing,
                "Failed target presentation published the security trigger");
    }
    s.tasks()->remove(other);
    for (int mode = 0; mode < 5; ++mode) {
        auto field = std::make_shared<Field>();
        auto target = s.openUserIdPasswordTarget(field);
        auto view = std::make_shared<Window>();
        const auto h = f.launch();
        s.attachPasswordBreaker(h, view);
        s.targetPasswordBreaker(h, target, "admin");
        const auto codes = s.state()->codes;
        SessionRandomState before;
        unsigned publications = 0;
        field->preflight = [&](bool complete) {
            if (!complete) return;
            before = s.state()->randomSeed;
            publications = view->publications;
            if (mode == 0) throw std::runtime_error("completion preparation failed");
            if (mode == 1) target.close();
            if (mode == 2) field->live = false;
            if (mode == 3) f.connect("128.185.0.4");
            if (mode == 4) s.state()->codes.push_back({"128.185.0.4", "external change"});
        };
        rejects([&] { f.finish(h); });
        require(before.valid() && !s.passwordBreaker(h) && s.state()->randomSeed == before && field->code.empty() &&
                    view->publications == publications && s.state()->codes.size() == codes.size() + (mode == 4 ? 1 : 0),
                "Stale/failed completion published progress/RNG/code");
        s.state()->codes = codes;
    }
}
void ownerChanges(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "owners"), foreign(content, root / "foreign");
    auto field = std::make_shared<Field>();
    auto target = f.session.openUserIdPasswordTarget(field);
    auto foreignTarget = foreign.session.openUserIdPasswordTarget(field);
    const auto h = f.launch(), other = foreign.launch();
    auto view = std::make_shared<Window>();
    f.session.attachPasswordBreaker(h, view);
    rejects([&] { f.session.targetPasswordBreaker(h, foreignTarget, "admin"); });
    rejects([&] { f.session.targetPasswordBreaker(other, target, "admin"); });
    require(f.session.passwordBreaker(h) && foreign.session.passwordBreaker(other),
            "Foreign intent retired a live task");
    view->preflight = [&](const PasswordTaskChange &) { f.session.reset(); };
    rejects([&] { f.session.targetPasswordBreaker(h, target, "admin"); });
    require(!f.session.state() && view->publications == 0 && field->publications == 0,
            "Reset during target published a stale view");
    for (bool restore : {false, true}) {
        Fixture active(content, root / (restore ? "restore-in-work" : "reset-in-work"));
        auto currentField = std::make_shared<Field>();
        auto currentTarget = active.session.openUserIdPasswordTarget(currentField);
        auto currentView = std::make_shared<Window>();
        const auto task = active.launch();
        active.session.attachPasswordBreaker(task, currentView);
        active.session.targetPasswordBreaker(task, currentTarget, "admin");
        active.session.save(SessionStorage(active.home), content);
        const auto seed = active.session.state()->randomSeed;
        const auto codes = active.session.state()->codes;
        const auto publications = currentView->publications;
        currentView->preflight = [&](const PasswordTaskChange &) {
            if (restore) {
                auto opening = prepareSession(SessionStorage(active.home), content, active.profile, {});
                active.session.publish(opening, content);
            } else active.session.reset();
        };
        rejects([&] { active.step(); });
        require(currentView->publications == publications && currentField->code.empty(),
                "Replaced owner accepted old work");
        if (restore)
            require(active.session.state()->randomSeed == seed && active.session.state()->codes == codes &&
                        active.session.tasks()->snapshot().empty(),
                    "Old cleanup mutated restored owner");
        else require(!active.session.state() && !active.session.tasks(), "Old callback revived reset owner");
    }
}
void persistence(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "persistence");
    auto &s = f.session;
    auto field = std::make_shared<Field>();
    auto target = s.openUserIdPasswordTarget(field);
    auto view = std::make_shared<Window>();
    auto h = f.launch();
    s.attachPasswordBreaker(h, view);
    s.targetPasswordBreaker(h, target, "admin");
    f.step();
    const auto progress = s.passwordBreaker(h)->progress;
    const SessionStorage storage(f.home);
    fs::create_directory(f.home / "Agent.state1");
    rejects([&] { s.save(storage, content); });
    require(s.passwordBreaker(h)->progress == progress, "Failed save stopped live work");
    fs::remove(f.home / "Agent.state1");
    s.save(storage, content);
    require(s.passwordBreaker(h)->progress == progress, "Save changed transient work");
    f.finish(h);
    const auto codes = s.state()->codes;
    h = f.launch();
    s.attachPasswordBreaker(h, view);
    s.targetPasswordBreaker(h, target, "admin");
    const auto random = s.state()->randomSeed;
    s.save(storage, content);
    auto restoring = prepareSession(storage, content, f.profile, {});
    auto stopped = std::make_shared<std::atomic_bool>(true);
    rejects([&] { s.publish(restoring, content, stopped); });
    require(s.passwordBreaker(h), "Cancelled restore removed live work");
    s.publish(restoring, content);
    require(s.tasks()->snapshot().empty() && !s.passwordBreaker(h) && s.state()->codes == codes &&
                s.state()->randomSeed == random,
            "Restore retained work or lost durable codes/RNG");
    const auto fresh = f.launch();
    require(fresh.owner != h.owner && !s.passwordBreaker(fresh)->targeted, "Restore resumed cracking cursor");
    s.attachPasswordBreaker(fresh, view);
    rejects([&] { s.targetPasswordBreaker(fresh, target, "admin"); });
    s.logoff(storage, content);
    require(!s.state() && !s.tasks(), "Logoff retained task owner");
}
void custom(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "custom");
    auto field = std::make_shared<Field>();
    auto target = f.session.openUserIdPasswordTarget(field);
    auto view = std::make_shared<Window>();
    const auto denied = f.launch();
    f.session.attachPasswordBreaker(denied, view);
    require(!f.session.targetPasswordBreaker(denied, target, "admin"), "Custom account silently fell back to default");
    const auto h = f.launch();
    f.session.attachPasswordBreaker(h, view);
    const auto seed = f.session.state()->randomSeed;
    f.session.targetPasswordBreaker(h, target, "tester");
    f.finish(h);
    require(field->code == "practice" && f.session.state()->randomSeed == seed && !f.session.remotePrincipal(),
            "Custom work/account rule was bypassed");
}
void providers(const fs::path &base, const IcuData &data, const fs::path &root) {
    for (const auto variant :
         {"instant", "retired", "target-error", "advance-error", "remove-error", "work-cleanup-errors"}) {
        const auto content = ContentSet::load({base, root / variant}, &data);
        Fixture f(content, root / (std::string(variant) + "-session"));
        auto &s = f.session;
        auto field = std::make_shared<Field>();
        auto target = s.openUserIdPasswordTarget(field);
        auto view = std::make_shared<Window>();
        const auto h = f.launch();
        s.attachPasswordBreaker(h, view);
        const auto seed = s.state()->randomSeed;
        const auto codes = s.state()->codes;
        if (std::string_view(variant) == "target-error") {
            rejects([&] { s.targetPasswordBreaker(h, target, "admin"); }, "org.example.flow");
        } else {
            s.targetPasswordBreaker(h, target, "admin");
            if (std::string_view(variant) == "instant")
                require(!s.passwordBreaker(h) && field->code == "rosebud" && s.state()->codes != codes,
                        "Immediate custom completion was ignored");
            else if (std::string_view(variant) == "retired")
                require(!s.passwordBreaker(h) && field->code.empty() && s.state()->codes == codes,
                        "Immediate retirement fabricated completion");
            else {
                SessionRandomState before;
                unsigned publications = 0;
                rejects(
                    [&] {
                        for (int i = 0; i < 200 && s.passwordBreaker(h); ++i) {
                            before = s.state()->randomSeed;
                            publications = view->publications;
                            f.step();
                        }
                    },
                    std::string_view(variant) == "work-cleanup-errors" ? "Password breaker evaluation failed"
                                                                       : "org.example.flow");
                require(!s.passwordBreaker(h) && field->code.empty() && s.state()->codes == codes &&
                            s.state()->randomSeed == before && view->publications == publications,
                        "Provider failure published completion");
                if (std::string_view(variant) == "work-cleanup-errors") {
                    // The work failure must survive a second failure in selected CPU cleanup.
                    require(!s.tasks()->active() && s.tasks()->snapshot().empty(), "Failed cleanup retained payloads");
                }
                if (std::string_view(variant) == "remove-error")
                    require(!s.tasks()->active() && s.tasks()->snapshot().empty(),
                            "Failed CPU cleanup retained payloads");
            }
        }
        if (std::string_view(variant) == "target-error" || std::string_view(variant) == "retired")
            require(s.state()->randomSeed == seed && !s.passwordBreaker(h) && !s.security()->progress.tracing,
                    "Rejected or retired target consumed RNG or began tracing");
    }
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5) return 2;
        const fs::path root(argv[1]), base(argv[3]), examples(argv[4]);
        const IcuData data{fs::path(argv[2])};
        const auto content = ContentSet::load({base}, &data);
        defaults(content, root);
        lifetimes(content, root);
        failures(content, root);
        ownerChanges(content, root);
        persistence(content, root);
        const auto selected = ContentSet::load(
            {base, examples / "org.example.password-breaker", examples / "org.example.authentication"}, &data);
        custom(selected, root);
        providers(base, data, root);
        std::cout << "Installed password tasks, shared CPU work, scoped targets, checked publication, selected "
                     "replacements and save/restart passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
