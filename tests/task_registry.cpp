// SPDX-License-Identifier: GPL-3.0-or-later
#include "file_bank_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <cmath>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template <class F> void rejects(F operation, std::string_view expected = {}) {
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find(expected) != std::string_view::npos, "Unexpected task error");
        return;
    }
    throw std::runtime_error("Expected task rejection: " + std::string(expected));
}
struct Calls {
    std::vector<std::int32_t> units;
    unsigned cancelled = 0;
    bool running = false, destroyed = false, destroyedDuringTick = false;
};
class CallbackTask final : public Task {
public:
    CallbackTask(std::shared_ptr<Calls> calls, std::function<void()> callback)
        : _calls(std::move(calls)), _callback(std::move(callback)) {}
    ~CallbackTask() override { _calls->destroyed = true; _calls->destroyedDuringTick = _calls->running; }
    void tick(std::int32_t units) override {
        _calls->units.push_back(units);
        _calls->running = true;
        struct Leave { bool &flag; ~Leave() { flag = false; } } leave{_calls->running};
        if (_callback) _callback();
    }
    void cancel() noexcept override { ++_calls->cancelled; }
private:
    std::shared_ptr<Calls> _calls;
    std::function<void()> _callback;
};
std::unique_ptr<Task> task(const std::shared_ptr<Calls> &calls, std::function<void()> callback = {}) {
    return std::make_unique<CallbackTask>(calls, std::move(callback));
}
void dispatch(TaskRegistry &registry, std::uint32_t now, std::int32_t cpu = 60, unsigned speed = 1) {
    registry.update(cpu, speed, [=] { return now; });
}
void targetingContracts(const ContentSet &content) {
    TaskRegistry registry(content), foreign(content);
    const auto first = registry.add("A", 1, task(std::make_shared<Calls>()));
    const auto second = registry.add("B", 1, task(std::make_shared<Calls>()));
    const auto other = foreign.add("Other", 1, task(std::make_shared<Calls>()));
    require(!registry.isLastTarget(first) && !registry.isLastTarget(second),
            "Launching a task fabricated a completed target");
    for (const auto handle : {TaskHandle{}, first, other})
        rejects([&] { registry.completeTarget(handle); }, "currently selected live task");
    require(registry.selected() == second, "Invalid target completion consumed another selection");
    registry.completeTarget(second);
    require(!registry.selected() && registry.isLastTarget(second) && !registry.isLastTarget(first),
            "Completed target did not retain its exact originating task");
    rejects([&] { registry.select(other); }, "stale or foreign");
    rejects([&] { registry.completeTarget(second); }, "currently selected live task");
    require(registry.isLastTarget(second), "Rejected target or foreign selection changed last-target eligibility");
    registry.deselect();
    require(!registry.isLastTarget(second), "Explicit empty-selection drop retained automatic pickup");
    registry.select(first);
    registry.deselect();
    registry.deselect();
    require(!registry.isLastTarget(first), "Manual drop fabricated completed-target eligibility");
    const auto complete = [&](TaskHandle handle) {
        registry.select(handle);
        registry.completeTarget(handle);
    };
    complete(first);
    registry.select(second);
    registry.deselect();
    require(!registry.isLastTarget(first) && !registry.isLastTarget(second),
            "Selecting another task allowed an older tool to steal selection");
    complete(first);
    registry.select(first);
    registry.deselect();
    require(!registry.isLastTarget(first), "Explicit reselection preserved the earlier completed target");
    complete(first);
    registry.changePriority(second, TaskPriorityChange::Increase);
    dispatch(registry, 100);
    require(registry.isLastTarget(first), "CPU priority/work changed UI target ownership");
    const auto launched = registry.add("C", 1, task(std::make_shared<Calls>()));
    registry.deselect();
    require(!registry.isLastTarget(first), "A new launch preserved another task's pending pickup");
    complete(first);
    require(registry.remove(launched) && registry.isLastTarget(first), "Unrelated removal cleared a live target");
    require(registry.remove(first) && !registry.isLastTarget(first), "Removed task retained last-target eligibility");
    rejects([&] { registry.completeTarget(first); }, "currently selected live task");
    const auto replacement = registry.add("A", 1, task(std::make_shared<Calls>()));
    registry.deselect();
    require(replacement != first && !registry.isLastTarget(replacement), "Reused title inherited a retired target");
    complete(second);
    registry.cancel();
    require(!registry.selected() && !registry.isLastTarget(second),
            "Cancellation retained a selected or completed target");

    TaskRegistry selfRemoving(content);
    TaskHandle self;
    self = selfRemoving.add("Self", 1, task(std::make_shared<Calls>(), [&] { selfRemoving.remove(self); }));
    selfRemoving.completeTarget(self);
    dispatch(selfRemoving, 100);
    require(!selfRemoving.record(self) && !selfRemoving.isLastTarget(self),
            "Self-removal during work retained completed-target ownership");

    auto token = std::make_shared<std::atomic_bool>(false);
    TaskRegistry cancelled(content, token);
    const auto pending = cancelled.add("Pending", 1, task(std::make_shared<Calls>()));
    cancelled.completeTarget(pending);
    token->store(true);
    require(!cancelled.isLastTarget(pending), "Cancelled provider still granted target ownership");
    token->store(false);
    require(!cancelled.isLastTarget(pending), "Clearing cancellation revived completed target ownership");
    token = std::make_shared<std::atomic_bool>(false);
    TaskRegistry interrupted(content, token);
    const auto selected = interrupted.add("Selected", 1, task(std::make_shared<Calls>()));
    token->store(true);
    rejects([&] { interrupted.completeTarget(selected); }, "inactive");
    require(interrupted.selected() == selected && !interrupted.isLastTarget(selected),
            "Inactive completion published target ownership");
}
void traversalContracts(const fs::path &base, const fs::path &fixtures, const IcuData &data) {
    for (const bool repeated : {false, true}) {
        const auto invalid = ContentSet::load({base, fixtures / (repeated ? "repeated" : "out-of-range")}, &data);
        TaskRegistry frozen(invalid);
        const auto first = std::make_shared<Calls>(), later = std::make_shared<Calls>();
        frozen.add("A", 1, task(first));
        frozen.add("B", 1, task(later));
        rejects([&] { dispatch(frozen, 100); }, "org.example.flow:traversal");
        dispatch(frozen, 200);
        const auto expected = repeated ? std::vector<std::int32_t>{3} : std::vector<std::int32_t>{};
        require(!frozen.active() && first->units == expected && later->units.empty(),
                "Invalid traversal changed committed work or resumed dispatch");
    }
}
void cycleFlowContracts(const fs::path &base, const fs::path &fixtures, const IcuData &data) {
    const auto limited = ContentSet::load({base, fixtures / "cycle-single"}, &data);
    TaskRegistry paced(limited);
    const auto first = std::make_shared<Calls>(), second = std::make_shared<Calls>();
    paced.add("First", 1, task(first));
    paced.add("Second", 1, task(second));
    unsigned samples = 0;
    paced.update(120, 1, [&] { return samples++ ? 137u : 100u; });
    dispatch(paced, 236, 120);
    require(samples == 2 && first->units.size() == 1 && second->units.empty(),
            "Flow changed task limits or the post-cycle clock");
    dispatch(paced, 237, 120);
    require(first->units.size() == 2 && second->units.empty(), "Flow did not restart at the first task");

    const auto invalid = ContentSet::load({base, fixtures / "cycle-repeat-index"}, &data);
    TaskRegistry stopped(invalid);
    const auto visited = std::make_shared<Calls>(), untouched = std::make_shared<Calls>();
    stopped.add("First", 1, task(visited));
    stopped.add("Second", 1, task(untouched));
    rejects([&] { dispatch(stopped, 100, 120); }, "org.example.cycle-repeat-index:cycle");
    require(!stopped.active() && visited->units.size() == 1 && untouched->units.empty(),
            "Invalid flow replayed committed work or reached another task");

    const auto content = ContentSet::load({base}, &data);
    const auto token = std::make_shared<std::atomic_bool>(false);
    TaskRegistry cancelled(content, token);
    const auto last = std::make_shared<Calls>(), waiting = std::make_shared<Calls>();
    cancelled.add("Cancel", 1, task(last, [&] { token->store(true); }));
    cancelled.add("Waiting", 1, task(waiting));
    unsigned reads = 0;
    cancelled.update(120, 1, [&] { ++reads; return 100u; });
    require(reads == 1 && !cancelled.active() && last->units.size() == 1 && waiting->units.empty(),
            "Cancellation during a task resumed the cycle or sampled the retired clock");
}
void selectionContracts(const ContentSet &content) {
    TaskRegistry registry(content);
    const auto first = registry.add("Foreground", 1, task(std::make_shared<Calls>()));
    const auto background = registry.add("Background", 2, task(std::make_shared<Calls>()));
    require(registry.selected() == first, "Background launch stole selection");
    registry.completeTarget(first);
    require(registry.isLastTarget(first), "Launch policy changed an eligible completed target");
    registry.select(background);
    registry.completeTarget(background);
    require(!registry.selected() && !registry.isLastTarget(background), "Second version unexpectedly retained pickup");

    const auto closing = registry.add("Clear_On_Close", 1, task(std::make_shared<Calls>()));
    registry.select(first);
    require(registry.remove(closing) && !registry.selected(), "Replacement retirement did not clear selection");

    registry.select(first);
    const auto prior = registry.record(first)->cpu;
    rejects([&] { registry.add("Invalid", 1, task(std::make_shared<Calls>())); }, "org.example.flow:selection");
    require(!registry.active() && !registry.first("Invalid") && registry.selected() == first &&
                registry.record(first)->cpu == prior && registry.snapshot().size() == 2,
            "Invalid selection published a task or CPU state");
}
void registryContracts(const ContentSet &content, const ContentSet &custom, const fs::path &base,
                       const fs::path &root, const IcuData &data) {
    targetingContracts(content);
    targetingContracts(custom);
    traversalContracts(base, root / "traversal", data);
    selectionContracts(ContentSet::load({base, root / "selection"}, &data));
    TaskRegistry registry(content);
    const auto a = std::make_shared<Calls>(), b = std::make_shared<Calls>();
    TaskHandle second;
    const auto first = registry.add("Tutorial", 1, task(a, [&] {
        require(registry.record(registry.first("Tutorial"))->cpu.accumulator == 3.0, "Tick did not observe pre-work publication");
        registry.changePriority(second, TaskPriorityChange::Increase);
    }));
    second = registry.add("Tutorial", 2, task(b));
    require(registry.first("Tutorial") == first && registry.selected() == second, "Duplicate names lost instance/order identity");
    dispatch(registry, 100);
    require(a->units == std::vector<std::int32_t>{3} && b->units == std::vector<std::int32_t>{4}, "Later work ignored callback priority changes");
    require(registry.record(first)->cpu.accumulator == 0.0 && registry.record(second)->cpu.accumulator > 0.19,
            "Post-Tick work state was lost or precomputed for the whole list");
    registry.select(first);
    require(registry.remove(second) && registry.selected() == first && b->cancelled == 1 && b->destroyed, "Removal did not retain another selected task");
    require(registry.remove(first) && !registry.selected() && a->cancelled == 1 && a->destroyed, "Selected task removal retained ownership");
    const auto replacement = registry.add("Tutorial", 1, task(std::make_shared<Calls>()));
    require(replacement != first && !registry.record(first) && !registry.remove(first), "A removed handle addressed a new task");
    TaskRegistry foreign(content);
    rejects([&] { foreign.changePriority(replacement, TaskPriorityChange::Increase); }, "stale or foreign");
    rejects([&] { foreign.select(replacement); }, "stale or foreign");
    require(!foreign.remove(replacement) && foreign.active(), "Foreign handle poisoned another registry");
    rejects([&] { registry.add("bad title", 1, task(std::make_shared<Calls>())); });
    require(registry.active() && registry.snapshot().size() == 1, "Invalid admission mutated or poisoned the registry");

    for (const bool earlier : {false, true}) {
        TaskRegistry live(content);
        const auto ac = std::make_shared<Calls>(), bc = std::make_shared<Calls>(), cc = std::make_shared<Calls>();
        std::vector<int> order;
        TaskHandle ah;
        ah = live.add("A", 1, task(ac, [&] {
            order.push_back(1);
            if (!earlier) {
                live.remove(ah);
                require(!ac->destroyed && ac->cancelled == 1, "Self-removal destroyed an executing task");
            }
        }));
        live.add("B", 1, task(bc, [&] { order.push_back(2); if (earlier) live.remove(ah); }));
        live.add("C", 1, task(cc, [&] { order.push_back(3); }));
        dispatch(live, 100, 120);
        require(order == (earlier ? std::vector{1, 2} : std::vector{1, 3}), "Live index mutation order changed");
        require(ac->destroyed && !ac->destroyedDuringTick, "Removed payload outlived or died inside its callback");
    }
    TaskRegistry appending(content);
    std::vector<int> order;
    const auto appended = std::make_shared<Calls>();
    appending.add("A", 1, task(std::make_shared<Calls>(), [&] {
        order.push_back(1);
        appending.add("B", 1, task(appended, [&] { order.push_back(2); }));
    }));
    dispatch(appending, 100);
    require(order == std::vector{1, 2} && appended->units == std::vector<std::int32_t>{3}, "Appended task was not visited in the same cycle");

    TaskRegistry timed(content);
    unsigned reads = 0;
    timed.update(10, 1, [&] { return reads++ ? 137u : 100u; });
    require(reads == 2, "Empty due list did not resample the shared timestamp");
    const auto count = std::make_shared<Calls>();
    const auto handle = timed.add("Tutorial", 1, task(count));
    dispatch(timed, 236, 10);
    require(timed.record(handle)->cpu.accumulator == 0, "Launch reset or bypassed the shared timestamp");
    dispatch(timed, 237, 10);
    require(timed.record(handle)->cpu.accumulator == 1 && count->units.empty(), "Exact-one work dispatched");
    dispatch(timed, 1000, 10, 0);
    dispatch(timed, 2000, 10);
    require(count->units == std::vector<std::int32_t>{2}, "Pause/resume accumulated missed cycle budgets");
    dispatch(timed, 10000, 20);
    require(count->units == std::vector<std::int32_t>({2, 2}), "Long stall caught up multiple times");
    TaskRegistry wrapped(content);
    const auto wrappedCalls = std::make_shared<Calls>();
    const auto wh = wrapped.add("A", 1, task(wrappedCalls));
    dispatch(wrapped, UINT32_MAX - 50, 10);
    dispatch(wrapped, 49, 10);
    require(wrappedCalls->units == std::vector<std::int32_t>{2}, "Clock wrap lost elapsed time");
    dispatch(wrapped, 40, 10);
    dispatch(wrapped, 139, 10);
    require(wrapped.record(wh)->cpu.accumulator == 0, "Backward clock jump granted work");
    dispatch(wrapped, 140, 10);
    require(wrapped.record(wh)->cpu.accumulator == 1, "Clock rebase did not resume normal cadence");

    TaskRegistry fault(content);
    const auto bad = std::make_shared<Calls>(), survivor = std::make_shared<Calls>();
    const auto bh = fault.add("Bad", 1, task(bad, [] { throw std::runtime_error("task fault"); }));
    const auto sh = fault.add("Survivor", 1, task(survivor));
    rejects([&] { dispatch(fault, 100); }, "task fault");
    require(!fault.record(bh) && bad->cancelled == 1 && bad->destroyed && !bad->destroyedDuringTick &&
            fault.active() && survivor->units.empty(), "Task failure was retried or poisoned independent tasks");
    dispatch(fault, 199);
    require(survivor->units.empty(), "Failed cycle timestamp was not consumed");
    dispatch(fault, 200);
    require(fault.record(sh) && survivor->units.size() == 1, "Surviving task did not resume");

    TaskRegistry reentrant(content);
    const auto rh = reentrant.add("Recursive", 1, task(std::make_shared<Calls>(), [&] { dispatch(reentrant, 100); }));
    rejects([&] { dispatch(reentrant, 100); }, "cannot be reentered");
    require(!reentrant.record(rh) && reentrant.active(), "Recursive update changed traversal or poisoned policy");
    TaskRegistry clockFailure(content);
    const auto committed = std::make_shared<Calls>();
    clockFailure.add("A", 1, task(committed));
    unsigned samples = 0;
    rejects([&] { clockFailure.update(20, 1, [&]() -> std::uint32_t {
        if (samples++) throw std::runtime_error("post-dispatch clock failure");
        return 100;
    }); }, "post-dispatch clock failure");
    dispatch(clockFailure, 200, 20);
    require(!clockFailure.active() && committed->units == std::vector<std::int32_t>{2}, "Failed timestamp publication replayed committed work");

    TaskRegistry altered(custom);
    const auto customCalls = std::make_shared<Calls>();
    altered.add("A", 1, task(customCalls));
    dispatch(altered, 4, 95);
    require(customCalls->units.empty(), "Custom cadence was bypassed");
    dispatch(altered, 5, 95);
    require(customCalls->units == std::vector<std::int32_t>{38}, "Custom rate/work did not reach the actual task");
    for (const auto variant : {"partial", "work-partial", "cycle-result"}) {
        const auto brokenContent = ContentSet::load({base, root / "cpu" / variant}, &data);
        TaskRegistry broken(brokenContent);
        const auto calls = std::make_shared<Calls>();
        if (std::string_view(variant) == "partial") {
            rejects([&] { broken.add("A", 1, task(calls)); }, "org.example.flow:cpu");
            require(broken.snapshot().empty(), "Failed add published a task");
        } else {
            const auto h = broken.add("A", 1, task(calls));
            rejects([&] { dispatch(broken, 100); }, "org.example.flow:cpu");
            require(broken.record(h)->cpu.accumulator == 0 && calls->units.empty(), "Failed work/cycle published candidates");
        }
        require(!broken.active(), "Failed CPU rule stayed active");
        broken.update(10, 1, []() -> std::uint32_t { throw std::runtime_error("retried"); });
        broken.cancel();
    }
    auto token = std::make_shared<std::atomic_bool>(false);
    TaskRegistry cancelled(content, token);
    const auto cancelledCalls = std::make_shared<Calls>();
    cancelled.add("A", 1, task(cancelledCalls));
    token->store(true);
    dispatch(cancelled, 100);
    token->store(false);
    require(!cancelled.active() && cancelledCalls->units.empty(), "Cleared token revived dispatch");
    cancelled.cancel(); cancelled.cancel();
    require(cancelledCalls->cancelled == 1 && cancelledCalls->destroyed, "Cancellation did not retire all payloads once");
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
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Task fixture checkpoint failed");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const Image mask{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)};
        auto opening = prepareSession(SessionStorage(home), content, profile, [&](ScriptCancellation token) {
            return createSession(content, profile, mask, SessionRandom(12345), std::move(token));
        });
        session.publish(opening, content);
        session.state()->bootComplete = true;
        session.state()->gateway.cpus = {10};
        session.state()->speed = 1;
    }
};
void selectedRegistryPolicies(const fs::path &base, const fs::path &root, const IcuData &data, bool customWork) {
    const auto name = customWork ? "selected-work" : "reverse";
    const auto content = ContentSet::load({base, root / "traversal" / name}, &data);
    Fixture f(content, root / (std::string(name) + "-session"));
    f.session.state()->gateway.cpus = {120};
    auto &registry = *f.session.tasks();
    std::string order, work;
    const auto add = [&](std::string name, std::shared_ptr<Calls> calls, std::function<void()> callback = {}) {
        return registry.add(name, 1, task(calls, [&, name, calls, callback = std::move(callback)] {
            order += name;
            if (!work.empty()) work += ' ';
            work += std::to_string(calls->units.back());
            if (callback) callback();
        }));
    };
    const auto first = add("A", std::make_shared<Calls>());
    const auto retired = std::make_shared<Calls>();
    const auto removed = add("B", retired);
    add("C", std::make_shared<Calls>(), [&] {
        if (registry.remove(removed))
            add("D", std::make_shared<Calls>());
    });

    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    const auto source = Detail::readFile(root / "task_registry_policy.lua", maxScriptSourceBytes);
    ScriptProgram scenario(std::string_view(reinterpret_cast<const char *>(source.data()), source.size()),
                           "session task registry policies", {
        {"selected_first", {}, Boolean, [&](Args) { return registry.selected() == first; }},
        {"dispatch", {Integer}, String, [&](Args args) {
            const auto tick = static_cast<std::uint32_t>(std::get<std::int64_t>(args[0]));
            order.clear();
            work.clear();
            f.session.updateTasks([=] { return tick; });
            return order;
        }},
        {"work", {}, String, [&](Args) {
            return work;
        }},
        {"change_priority", {}, Boolean, [&](Args) {
            try {
                registry.changePriority(first, TaskPriorityChange::Increase);
                return true;
            } catch (const std::runtime_error &) {
                return false;
            }
        }},
        {"priority", {}, Number, [&](Args) { return registry.record(first)->cpu.priority; }},
        {"active", {}, Boolean, [&](Args) { return registry.active(); }},
        {"retired", {}, Boolean, [&](Args) {
            return !registry.record(removed) && retired->cancelled == 1 && retired->destroyed &&
                   !retired->destroyedDuringTick;
        }},
    });
    const std::array<ScriptValue, 1> args{customWork};
    scenario.invoke("run", args);
}

bool at(const GameSession &session, TaskHandle handle, std::string_view id) {
    const auto *snapshot = session.tutorial(handle);
    return snapshot && snapshot->lesson && snapshot->lesson->id == "hacker-elite:tutorial." + std::string(id);
}
void sessionContracts(const ContentSet &content, const ContentSet &custom, const fs::path &root,
                      const fs::path &base, const IcuData &data) {
    Fixture f(content, root / "session");
    auto &session = f.session;
    require(session.state()->gateway.files.insert({"Unsupported_Test_Tool", 2, 1, 0, 0, 1.f, 1}).has_value(),
            "Cannot install unsupported test tool");
    const auto world = encodeSessionRecord(*session.state(), content);
    require(!session.runInstalledSoftware("Unsupported_Test_Tool", 1, content, "en") &&
                !session.runInstalledSoftware("Tutorial", 2, content, "en"),
            "Unsupported/uninstalled tool succeeded");
    const auto h = session.runInstalledSoftware("Tutorial", 1, content, "en");
    require(h && at(session, *h, "desktop.welcome") && session.tasks()->selected() == *h, "Installed Tutorial did not initialize/select");
    session.tutorialEvent(*h, TutorialEvent::Continue);
    session.tutorialEvent(*h, TutorialEvent::Continue);
    rejects([&] { session.tutorialEvent(*h, TutorialEvent::Tick); });
    rejects([&] { session.updateTasks([] { return 100u; }, {static_cast<TutorialPane>(99)}); });
    auto update = [&](std::uint32_t now, TutorialObservation observation = {}) { session.updateTasks([=] { return now; }, observation); };
    update(99); update(100);
    require(at(session, *h, "desktop.welcome"), "Tutorial bypassed CPU work boundary");
    update(200);
    require(at(session, *h, "desktop.move") && session.tutorial(*h)->revision == 2, "Work units dispatched multiple tutorial transitions");
    session.tutorialEvent(*h, TutorialEvent::Continue);
    update(300); update(400, {TutorialPane::Hardware});
    require(at(session, *h, "desktop.hardware.open"), "One Tick cascaded through a satisfied pane");
    update(500); update(600, {TutorialPane::Hardware});
    require(at(session, *h, "desktop.hardware.gateway"), "Task did not observe current typed pane state");
    require(encodeSessionRecord(*session.state(), content) == world, "Transient tasks changed saved world/RNG state");
    session.state()->speed = 0;
    session.tutorialEvent(*h, TutorialEvent::Continue);
    const auto revision = session.tutorial(*h)->revision;
    update(1000);
    require(session.tutorial(*h)->revision == revision, "Paused tutorial dispatched");
    session.state()->speed = 4;
    session.state()->gateway.cpus = {20};
    update(2000);
    require(session.tutorial(*h)->revision == revision + 1, "Resume caught up multiple tutorial steps");
    const auto duplicate = session.startTutorial(content, "en");
    require(duplicate != *h && session.tasks()->first("Tutorial") == *h && at(session, duplicate, "desktop.welcome"), "Tutorial launches were deduplicated or shared cursors");
    const auto liveRevision = session.tutorial(*h)->revision;
    const auto beforeSave = session.tasks()->snapshot();
    const SessionStorage storage(f.home);
    fs::create_directory(f.home / "Agent.state1");
    rejects([&] { session.save(storage, content); });
    require(session.tutorial(*h)->revision == liveRevision && session.tasks()->snapshot().size() == 2, "Failed save retired tasks");
    fs::remove(f.home / "Agent.state1");
    session.save(storage, content);
    require(session.tutorial(*h)->revision == liveRevision && session.tasks()->record(*h)->cpu == beforeSave[0].cpu, "Save reset live tutorial/work");
    auto restoring = prepareSession(storage, content, f.profile, {});
    require(session.tutorial(*h), "Restore preparation retired live tasks early");
    auto stop = std::make_shared<std::atomic_bool>(true);
    rejects([&] { session.publish(restoring, content, stop); });
    require(session.tutorial(*h), "Cancelled publication retired old tasks");
    const auto removed = std::make_shared<Calls>();
    session.tasks()->add("Owned", 1, task(removed));
    session.publish(restoring, content);
    require(!session.tutorial(*h) && session.tasks()->snapshot().empty() && removed->cancelled == 1 && removed->destroyed, "Restore retained transient task ownership");
    const auto restarted = session.startTutorial(content, "en");
    require(at(session, restarted, "desktop.welcome") && restarted.owner != h->owner && !session.tasks()->remove(*h), "Restore reused handles or resumed a bookmark");
    rejects([&] { session.tutorialEvent(*h, TutorialEvent::Continue); }, "stale or foreign");
    session.tutorialEvent(restarted, TutorialEvent::Skip);
    require(!session.tutorial(restarted)->lesson, "Skip removed a task instead of suspending progression");
    session.tutorialEvent(restarted, TutorialEvent::Recreate);
    require(at(session, restarted, "desktop.welcome"), "Recreation did not restart transient rule");
    const auto resetCalls = std::make_shared<Calls>();
    session.state()->gateway.cpus = {60};
    session.tasks()->add("Reset", 1, task(resetCalls, [&] {
        session.reset();
        require(resetCalls->cancelled == 1 && !resetCalls->destroyed, "Reset destroyed the current callback");
    }));
    session.updateTasks([] { return 3000u; });
    require(!session.state() && !session.tasks() && resetCalls->destroyed && !resetCalls->destroyedDuringTick,
            "Session reset during dispatch retained or prematurely destroyed tasks");

    Fixture direct(content, root / "direct-session");
    for (const auto &file : direct.session.state()->gateway.files.entries())
        if (file && file->data.title == "Tutorial") direct.session.state()->gateway.files.erase(file->id);
    require(!direct.session.runInstalledSoftware("Tutorial", 1, content, "en"), "Installed admission ignored a removed file");
    const auto directHandle = direct.session.startTutorial(content, "en");
    require(at(direct.session, directHandle, "desktop.welcome"), "Direct Script43 path incorrectly required an installed file");
    Fixture replaced(custom, root / "custom-session");
    const auto ch = replaced.session.startTutorial(custom, "en");
    require(replaced.session.tutorial(ch)->lesson->id == "org.example.tutorial:inspect-finance", "Custom tutorial was bypassed");
    replaced.session.updateTasks([] { return 4u; }, {TutorialPane::Finance});
    require(replaced.session.tutorial(ch)->lesson.has_value(), "Custom CPU cadence was bypassed in session");
    replaced.session.updateTasks([] { return 5u; }, {TutorialPane::Finance});
    require(!replaced.session.tutorial(ch)->lesson, "Selected CPU work did not reach selected tutorial observation");

    const auto broken = ContentSet::load({base, root / "tutorial" / "error"}, &data);
    Fixture failing(broken, root / "failing-session");
    failing.session.state()->gateway.cpus = {20};
    const auto bad = failing.session.startTutorial(broken, "en");
    rejects([&] { failing.session.updateTasks([] { return 100u; }); }, "org.example.flow:tutorial");
    require(!failing.session.tutorial(bad) && failing.session.tasks()->active(), "Failed selected tutorial was retried or poisoned CPU policy");
    const auto cpuBroken = ContentSet::load({base, root / "cpu" / "work-partial"}, &data);
    Fixture frozen(cpuBroken, root / "frozen-session");
    const auto frozenHandle = frozen.session.startTutorial(cpuBroken, "en");
    const auto frozenState = frozen.session.tutorial(frozenHandle)->state;
    rejects([&] { frozen.session.updateTasks([] { return 100u; }); }, "org.example.flow:cpu");
    rejects([&] { frozen.session.tutorialEvent(frozenHandle, TutorialEvent::Continue); }, "registry is inactive");
    rejects([&] { frozen.session.startTutorial(cpuBroken, "en"); }, "registry is inactive");
    rejects([&] { frozen.session.runInstalledSoftware("Tutorial", 1, cpuBroken, "en"); }, "registry is inactive");
    require(frozen.session.tutorial(frozenHandle)->state == frozenState && frozen.session.tasks()->snapshot().size() == 1,
            "Frozen CPU owner accepted tutorial intents or a new task");
    Fixture loggingOff(content, root / "logoff-session");
    const auto lh = loggingOff.session.startTutorial(content, "en");
    fs::create_directory(loggingOff.home / "Agent.state1");
    rejects([&] { loggingOff.session.logoff(SessionStorage(loggingOff.home), content); });
    require(loggingOff.session.tutorial(lh), "Failed logoff dropped tasks");
    fs::remove(loggingOff.home / "Agent.state1");
    loggingOff.session.logoff(SessionStorage(loggingOff.home), content);
    require(!loggingOff.session.tasks() && !loggingOff.session.tutorial(lh), "Successful logoff retained tasks");
}
void run(const fs::path &dataPath, const fs::path &base, const fs::path &root,
         const fs::path &cpuExample, const fs::path &tutorialExample) {
    const IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    const auto custom = ContentSet::load({base, cpuExample, tutorialExample}, &data);
    registryContracts(content, custom, base, root, data);
    cycleFlowContracts(base, root, data);
    selectedRegistryPolicies(base, root, data, false);
    selectedRegistryPolicies(base, root, data, true);
    sessionContracts(content, custom, root, base, data);
    std::cout << "Shared task ownership/dispatch, live mutations, clocks, selected tutorial/CPU, session save/restore and cancellation passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 6) return 2;
        run(fs::path(argv[1]), fs::path(argv[2]), fs::path(argv[3]), fs::path(argv[4]), fs::path(argv[5]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
