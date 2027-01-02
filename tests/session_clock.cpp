// SPDX-License-Identifier: GPL-3.0-or-later
#include "lua_json_scenario.h"
#include "scheduled_event_fixture.h"
#include "session_record_frame.h"
#include "npc_trace_fixture.h"
#include "game/game_date.h"
#include "game/game_session.h"
#include "game/plot.h"
#include "game/session_command.h"
#include "game/session_creation.h"
#include "game/session_random.h"
#include "game/session_record_codec.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <set>
#include <sstream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *message) {
    if (!value)
        throw std::runtime_error(message);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected clock rejection");
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files files;
    for (const auto &entry : fs::directory_iterator(root)) {
        require(entry.is_regular_file(), "Clock left staging entries");
        files.emplace(entry.path().filename(),
                      std::pair{Detail::readFile(entry.path(), 4 * 1024 * 1024), entry.last_write_time()});
    }
    return files;
}
void runSelectedScene(const fs::path &root, const fs::path &base, const fs::path &checkpoint,
                      const IcuData &data, const OnboardingProfile &profile, std::string_view journey) {
    const auto home = root / ("scene-rule-" + std::string(journey));
    fs::copy(checkpoint, home, fs::copy_options::recursive);
    const SessionStorage storage(home);
    auto saved = snapshot(home);
    std::unique_ptr<ContentSet> content;
    std::unique_ptr<GameSession> game;
    std::vector<std::uint8_t> before;
    std::optional<SessionRandomState> random;
    const auto world = [&]() -> SessionState & { return *game->state(); };
    const auto bytes = Detail::readFile(root / "plot_scene_selection.lua", maxScriptSourceBytes);
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    const auto sceneEntry = [&](Args args) -> PlotSceneEvent {
        const PlotScene scene{static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])),
                              static_cast<std::uint32_t>(std::get<std::int64_t>(args[1]))};
        const auto &queue = world().worldSchedule.value();
        if (std::get<bool>(args[2])) {
            const auto entry = std::ranges::find_if(queue.pendingPlots, [&](const auto &event) {
                return event.act == scene.act && event.scene == scene.scene;
            });
            return entry == queue.pendingPlots.end() ? PlotSceneEvent{} : *entry;
        }
        const auto entry = std::ranges::find_if(queue.events, [&](const auto &event) { return event.plotScene() == scene; });
        if (entry == queue.events.end()) return {};
        return {entry->date, entry->sequence, scene.act, scene.scene};
    };
    ScriptProgram scenario(std::string(bytes.begin(), bytes.end()), "plot_scene_selection.lua", {
        {"restore", {String, String}, Nil, [&](Args args) -> ScriptValue {
            const auto &variant = std::get<std::string>(args[0]);
            require(variant == "selected-scene" || variant == "selected-scene-error" ||
                        variant == "selected-scene-foreign" || variant == "compat-scene-apply" ||
                        variant == "target-order-default" || variant == "target-order-reversed" ||
                        variant == "target-order-incomplete" ||
                        variant == "compat-scene-immediate" || variant == "compat-scene-staged" ||
                        variant == "compat-scene-error" || variant == "compat-scene-flow-error" ||
                        variant == "scene-admission-selected" ||
                        variant == "scene-admission-authored" || variant == "scene-admission-foreign" ||
                        variant == "scene-completion-authored" || variant == "scene-completion-foreign" ||
                        variant == "scene-admission-missing" || variant == "scene-admission-default", "Unknown scene fixture");
            const auto &admission = std::get<std::string>(args[1]);
            require(admission.empty() || admission == "selected-admission" || admission == "selected-admission-error" ||
                        admission == "admit-all" || admission == "defer-all" || admission == "replaced-admit-all" ||
                        admission == "completion-selected" || admission == "completion-invalid",
                    "Unknown admission fixture");
            std::vector packs{base, root / variant};
            if (!admission.empty()) packs.push_back(root / admission);
            auto selected = std::make_unique<ContentSet>(ContentSet::load(packs, &data));
            auto opening = prepareSession(storage, *selected, profile, {});
            auto next = std::make_unique<GameSession>();
            next->publish(opening, *selected);
            game = std::move(next);
            content = std::move(selected);
            return {};
        }},
        {"rename_opening_scene", {}, Nil, [&](Args) -> ScriptValue {
            auto &events = world().worldSchedule->events;
            const auto entry = std::ranges::find_if(events, [](const auto &event) {
                return event.plotScene() == PlotScene{1, 2};
            });
            require(entry != events.end(), "Missing saved scene to rename");
            entry->pack.owner = "org.example.scene-rules";
            entry->pack.name = "copied-scene";
            return {};
        }},
        {"remember", {}, Nil, [&](Args) -> ScriptValue {
            before = encodeSessionRecord(world(), *content);
            random = world().randomSeed;
            return {};
        }},
        {"same_rng", {}, Boolean, [&](Args) { return random == world().randomSeed; }},
        {"unchanged", {}, Boolean, [&](Args) { return encodeSessionRecord(world(), *content) == before; }},
        {"storage_unchanged", {}, Boolean, [&](Args) { return snapshot(home) == saved; }},
        {"dispatch", {}, Boolean, [&](Args) -> ScriptValue {
            try {
                auto update = game->prepareLiveWorldUpdate();
                game->commitSecurity(update);
                return true;
            } catch (const std::runtime_error &failure) {
                if (std::string_view(failure.what()) != "Scheduled world event evaluation failed") throw;
                return false;
            }
        }},
        {"date", {}, Integer, [&](Args) -> std::int64_t { return world().date; }},
        {"at", {Integer}, Nil, [&](Args args) -> ScriptValue {
            world().date = static_cast<std::uint32_t>(std::get<std::int64_t>(args[0]));
            world().worldNextUpdate = 0;
            return {};
        }},
        {"deadline", {Integer, Integer, Boolean}, Integer, [&](Args args) -> std::int64_t {
            return sceneEntry(args).date;
        }},
        {"sequence", {Integer, Integer, Boolean}, Integer, [&](Args args) -> std::int64_t {
            return sceneEntry(args).sequence;
        }},
        {"headline", {}, String, [&](Args) {
            require(world().news && !world().news->empty(), "Expected a published headline");
            return formatSessionText(*content, "en", std::get<SessionText>(world().news->front().headline));
        }},
        {"count", {}, Integer, [&](Args) {
            return world().campaignState.get("org.example.scene-rules", "observatory-count").value_or(0);
        }},
        {"save", {}, Nil, [&](Args) -> ScriptValue {
            game->save(storage, *content);
            saved = snapshot(home);
            return {};
        }},
    });
    scenario.invoke(journey);
}

void verifyDefaultSceneAdmission(const ContentSet &content, const fs::path &root) {
    const auto source = Detail::readFile(root / "plot_scene_selection.lua", maxScriptSourceBytes);
    std::ifstream fixture(root / "campaign-scene-admission.txt");
    std::set<std::pair<std::uint32_t, std::uint32_t>> nativeScenes;
    for (std::uint32_t act, scene; fixture >> act >> scene;)
        require(nativeScenes.emplace(act, scene).second, "Duplicate scene in native fixture");
    require(fixture.eof(), "Invalid native scene fixture");
    constexpr std::uint32_t deadline = 100;
    WorldSchedule schedule;
    schedule.insertPack(deadline, Test::basePackEvent("offer-expiry"));
    for (std::uint32_t act = 1; act <= 14; ++act)
        for (std::uint32_t scene = 1; scene <= 16; ++scene)
            schedule.insertPlotScene(deadline, {act, scene});
    schedule.selectPlotScenes([](PlotScene) { return false; });

    using enum ScriptKind;
    ScriptProgram scenario(std::string(source.begin(), source.end()), "plot_scene_selection.lua", {
        {"native_admits", {Integer, Integer}, Boolean, [&](auto args) {
            return nativeScenes.contains({static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])),
                                          static_cast<std::uint32_t>(std::get<std::int64_t>(args[1]))});
        }},
        {"admit_scenes", {}, Nil, [&](auto) -> ScriptValue {
            selectPlotSceneDispatch(content, schedule);
            return {};
        }},
        {"next_sequence", {}, Integer, [&](auto) { return std::int64_t(schedule.nextSequence); }},
        {"rows", {Boolean}, String, [&](auto args) {
            std::ostringstream rows;
            if (std::get<bool>(args[0])) {
                for (const auto &row : schedule.pendingPlots)
                    rows << row.act << ' ' << row.scene << ' ' << row.date << ' ' << row.sequence << '\n';
            } else {
                for (const auto &row : schedule.events) {
                    const auto scene = row.plotScene().value_or(PlotScene{});
                    const auto event = row.pack.stateless
                        ? row.pack.owner + ":" + row.pack.name : std::string("pack");
                    rows << event << ' ' << scene.act << ' ' << scene.scene << ' ' << row.date << ' ' << row.sequence << '\n';
                }
            }
            return rows.str();
        }},
    });
    scenario.invoke("defaults");
}

void run(const fs::path &dataPath, const fs::path &base, const fs::path &root) {
    const IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    {
        const auto selected = ContentSet::load({base, root / "reserved-event"}, &data);
        WorldSchedule full;
        for (unsigned i = 0; i < 256; ++i)
            full.insertPack(400, Test::basePackEvent("security-reset"));
        auto bundled = full;
        bundled.selectInsertion(content);
        for (const auto *name : {"recent-hack-check", "membership-fee", "company-growth"})
            bundled.insertPack(400, Test::basePackEvent(name));
        bundled.retainPlotScene(400, 1, 2);
        bundled.validate();
        require(bundled.events.size() + bundled.pendingPlots.size() == 260,
                "Bundled reservations did not coexist with the full ordinary queue");
        const auto fullSequence = bundled.nextSequence;
        rejects([&] { bundled.insertPack(401, Test::basePackEvent("security-reset")); });
        require(bundled.nextSequence == fullSequence, "Capacity rejection consumed a sequence ID");

        WorldSchedule named;
        named.selectInsertion(content);
        rejects([&] { named.insertPack(100, Test::basePackEvent("mission-deadline", "0")); });
        require(named.events.empty() && named.nextSequence == 1,
                "An invalid named event changed the live queue");

        const PackEvent notice{"org.example.reservations", "notice", "", true};
        auto detached = full;
        detached.insertPack(400, notice);
        detached.validate();

        full.selectInsertion(selected);
        const auto unreserved = ContentSet::load({base, root / "unreserved-event"}, &data);
        full.selectInsertion(unreserved);
        rejects([&] { full.insertPack(400, notice); });
        full.selectInsertion(selected);
        full.insertPack(400, notice);
        rejects([&] { full.selectInsertion(unreserved); });
        full.validate();
        require(full.events.size() == 257 && full.events.back().pack == notice && full == detached,
                "Detached and selected queues disagreed on valid reserved entries");
        rejects([&] { full.insertPack(400, notice); });
        rejects([&] { full.insertPack(400, Test::basePackEvent("membership-fee")); });
        for (const auto name : {"duplicate-reservation", "excess-reservations", "missing-queue-policy",
                                "duplicate-queue-policy", "foreign-queue-policy"}) {
            const auto invalid = ContentSet::load({base, root / name, root / "unrelated-queue"}, &data);
            rejects([&] { full.selectInsertion(invalid); });
            full.validate();
        }

        using namespace SessionRecordCodec;
        const auto wire = scheduleJson(full);
        auto restored = scheduleValue(wire, statelessEventRecordVersion);
        require(restored == full, "Reservation-dependent queue changed while decoding");
        rejects([&] { restored.selectInsertion(content); });
        restored.selectInsertion(selected);
        require(restored.detachDue(400).empty(), "Restored event ran at its deadline");
        const auto due = restored.detachDue(401);
        require(due == full.events && restored.nextSequence == full.nextSequence,
                "Reserved queue lost saved event order or consumed an insertion sequence");
    }
    verifyDefaultSceneAdmission(content, root);
    std::uint32_t date = GameDate::fromFields({2010, 2, 30, 23, 59, 59})->seconds();
    SessionClock clock(content);
    const auto start = date;
    clock.update(date, 1, 1000);
    require(date == start, "Normal equality threshold advanced");
    clock.update(date, 1, 1001);
    require(date == start + 1, "Normal strict threshold did not advance");
    require(GameDate(date).fields() == GameDateFields{2010, 3, 1, 0, 0, 0}, "Clock broke the 30-day calendar carry");
    clock.update(date, 1, 1000000);
    require(date == start + 2, "Late update caught up more than once");
    constexpr std::uint32_t increments[]{0, 0, 303, 3903, 86583};
    for (unsigned speed = 2; speed <= 4; ++speed) {
        const auto before = date, last = 1000000 + (speed - 2) * 151;
        clock.update(date, speed, last + 150);
        require(date == before, "Fast equality threshold advanced");
        clock.update(date, speed, last + 151);
        require(date == before + increments[speed], "Fast step changed");
    }
    const auto paused = date;
    clock.update(date, 0, 2000000);
    require(date == paused, "Default pause advanced time");
    clock.update(date, 1, 2000000);
    require(date == paused + 1, "Pause/resume reset elapsed time");
    date = std::numeric_limits<std::uint32_t>::max() - 1;
    clock.update(date, 4, 2000151);
    require(date == UINT32_MAX, "Date wrapped instead of saturating");
    clock.update(date, 4, 2000302);
    date = 100;
    clock.update(date, 4, 2000452);
    require(date == 100, "Saturated tick failed to consume its boundary");
    clock.update(date, 4, 2000453);
    require(date == 100 + 86583, "Saturated clock did not resume strict timing");
    SessionClock wrapping(content);
    date = 100;
    wrapping.update(date, 1, UINT32_MAX - 500);
    wrapping.update(date, 1, 499);
    require(date == 101, "Wrapped equality advanced");
    wrapping.update(date, 1, 500);
    require(date == 102, "Unsigned millisecond wrap lost a step");
    rejects([&] { clock.update(date, 5, 0); });

    for (const auto variant :
         {"custom", "silent", "negative", "large", "fraction", "wrong", "budget", "failure", "host", "late-head", "duplicate"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        SessionClock custom(selected);
        date = 100;
        if (std::string_view(variant) == "custom") {
            custom.update(date, 0, 11);
            require(date == 107, "Custom policy was bypassed while paused");
            custom.update(date, 3, 21);
            require(date == 107, "Custom equality threshold advanced");
            custom.update(date, 3, 22);
            require(date == 114, "Custom policy did not consume its own boundary");
        } else if (std::string_view(variant) == "silent") {
            custom.update(date, 4, 1000000);
            require(date == 100, "Silent provider fell back to default");
        } else {
            if (std::string_view(variant) == "failure")
                custom.update(date, 1, 1001);
            const auto before = date;
            rejects([&] { custom.update(date, 1, 2002); });
            require(date == before && custom.failed(), "Invalid provider changed time or stayed active");
            custom.update(date, 4, 1000000);
            require(date == before, "Failed clock retried or fell back");
        }
    }
    for (const auto owner : {"hacker-elite", "org.example.other"}) {
        SessionClock clock(content);
        SessionState state;
        state.date = 100;
        state.speed = 4;
        auto &queue = state.worldSchedule.emplace();
        queue.insertPack(110, {owner, "loan-interest", "", true});
        queue.insertPack(120, {"hacker-elite", "loan-interest", "", true});
        state.loanInterestNext = queue.firstLoanInterestDeadline();

        clock.update(state, 151);
        const auto expected = std::string_view(owner) == "hacker-elite" ? 111u : 120u;
        require(queue.events.front().date == 111 && state.loanInterestNext == expected &&
                    state.loanInterestNext == queue.firstLoanInterestDeadline(),
                "Fast clock lost the first pending built-in interest deadline");
    }
    for (const auto variant : {"late-head", "offset-late-failure", "offset-underflow",
                               "offset-overflow", "offset-inversion"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        SessionClock clock(selected);
        SessionState state;
        state.date = 100; state.speed = 4; state.worldNextUpdate = 900;
        state.worldSchedule.emplace();
        state.worldSchedule->insertPack(110, Test::basePackEvent("loan-interest"));
        state.worldSchedule->insertPack(110, Test::basePackEvent("offer-expiry"));
        state.loanInterestNext = 110;
        const auto before = state.worldSchedule;
        rejects([&] { clock.update(state, 151); });
        require(state.date == 100 && state.worldSchedule == before && state.loanInterestNext == 110 &&
                    state.worldNextUpdate == 900 && clock.failed(),
                "Rejected clock step published a head, mirror or world cursor");
    }
    for (const auto variant : {"feature", "signature", "module"}) {
        rejects([&] {
            const auto selected = ContentSet::load({base, root / variant}, &data);
            SessionClock invalid(selected);
        });
    }
    {
        WorldSchedule full;
        for (int i = 0; i < 255; ++i) full.insertPack(110, Test::basePackEvent("npc-attempt", "Investigator"));
        full.insertPack(110, Test::basePackEvent("company-growth"));
        full.insertPack(110, Test::basePackEvent("recent-hack-check"));
        full.insertPack(110, Test::basePackEvent("membership-fee"));
        full.retainPlotScene(110, 1, 2);
        full.insertPlotScene(110, {1, 3});
        full.validate();
        for (bool runnable : {false, true}) {
            full.selectPlotScenes([runnable](PlotScene) { return runnable; });
            full.validate();
            const auto before = full;
            rejects([&] { full.insertPlotScene(110, {1, 4}); });
            rejects([&] { full.insertPack(110, Test::basePackEvent("loan-interest")); });
            require(full == before, "A scene over capacity changed the queue or consumed its insertion ID");
        }
    }
    {
        SessionClock npcClock(content);
        SessionState state;
        state.date = 100; state.speed = 4;
        state.worldSchedule.emplace();
        state.worldSchedule->retainPlotScene(105, 1, 2);
        state.worldSchedule->insertPack(110, Test::basePackEvent("npc-attempt", "Saved investigator é"));
        state.worldSchedule->insertPack(110, Test::basePackEvent("npc-attempt", "Saved investigator é"));
        npcClock.update(state, 151);
        require(state.date == 112 && state.worldSchedule->events[0].date == 111 &&
                    state.worldSchedule->events[1].date == 110 &&
                    npcAttemptInvestigator(state.worldSchedule->events[0]) == "Saved investigator é" &&
                    npcAttemptInvestigator(state.worldSchedule->events[1]) == "Saved investigator é",
                "Fast clock sorted tied NPC attempts or dropped the captured identity");
        state.worldSchedule->validate();
        const auto before = *state.worldSchedule;
        for (const auto &event : {
                 Test::basePackEvent("npc-attempt"),
                 Test::basePackEvent("npc-attempt", std::string(128, 'x')),
                 Test::basePackEvent("npc-attempt", std::string(1, char(0xff))),
                 Test::basePackEvent("npc-attempt", std::string("bad\0name", 8)),
                 Test::basePackEvent(""),
             }) {
            rejects([&] { state.worldSchedule->insertPack(120, event); });
            require(*state.worldSchedule == before, "Invalid event insertion consumed an identity or changed the queue");
        }
        auto inserted = before;
        inserted.insertPack(110, Test::basePackEvent("mission-due-check"));
        const WorldEvent newTie{.date = 110, .sequence = before.nextSequence,
                 .pack = PackEvent{"hacker-elite", "mission-due-check", "", true}};
        inserted.validate();
        require(inserted.events == std::vector{newTie, before.events[0], before.events[1]},
                "A new event did not stop at the first later date or moved an existing row");
        require(inserted.detachDue(110).empty(), "Insertion ran at deadline equality");
        inserted.insertPack(109, Test::basePackEvent("offer-expiry"));
        inserted.validate();
        const auto earlier = inserted.detachDue(110);
        require(earlier == std::vector{WorldEvent{.date = 109,
                    .sequence = before.nextSequence + 1, .pack = PackEvent{"hacker-elite", "offer-expiry", "", true}}},
                "An earlier insertion failed to become due before the shifted group");
        require(inserted.detachDue(111) == std::vector{newTie} && inserted.detachDue(111).empty() &&
                    inserted.events == before.events,
                "The shifted event did not hold the old tied attempt behind it");
        require(inserted.detachDue(112) == before.events, "The old attempts ran in a different order");
        require(state.worldSchedule->detachDue(111).empty(), "NPC attempts ignored the strict head boundary");
        const auto due = state.worldSchedule->detachDue(112);
        require(due == before.events && state.worldSchedule->events.empty(),
                "Due NPC attempts lost head order, multiplicity or payload");
        require(state.worldSchedule->pendingPlots == std::vector{PlotSceneEvent{105, 1, 1, 2}},
                "The unhandled plot scene interrupted clock movement or was consumed by due processing");
    }
    auto cancelled = std::make_shared<std::atomic_bool>(false);
    SessionClock stopped(content, cancelled);
    date = 100;
    cancelled->store(true);
    rejects([&] { stopped.update(date, 1, 1001); });
    require(date == 100 && stopped.failed(), "Cancelled clock advanced date");

    const Image mask{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)};
    const auto checkpoint = [&](const ContentSet &selected, const fs::path &path) {
        fs::create_directory(path);
        const OnboardingProfiles profiles(path);
        OnboardingProfile profile{{"Agent", "clock-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(selected)};
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
                "Could not publish clock fixture");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        return profile;
    };
    for (const bool custom : {false, true}) {
        const auto packs = custom ? std::vector{base, root / "offsets"} : std::vector{base};
        const auto selected = ContentSet::load(packs, &data);
        const auto home = root / (custom ? "custom-recurring-clock" : "default-recurring-clock");
        const auto profile = checkpoint(selected, home);
        const SessionStorage storage(home);
        auto opening = prepareSession(storage, selected, profile, [&](ScriptCancellation cancellation) {
            return createSession(selected, profile, mask, SessionRandom(12345), std::move(cancellation));
        });
        GameSession session;
        session.publish(opening, selected);
        auto &state = *session.state();
        state.bootComplete = true;
        state.speed = 4;
        const auto first = state.date + 10;
        state.loanInterestNext = first;
        state.worldSchedule.emplace();
        state.worldSchedule->insertPack(first, Test::basePackEvent("loan-interest"));

        using enum ScriptKind;
        std::uint32_t wall = 0;
        const auto source = Detail::readFile(root / "recurring_clock.lua", maxScriptSourceBytes);
        ScriptProgram scenario(std::string_view(reinterpret_cast<const char *>(source.data()), source.size()),
                               "recurring clock continuation", {
            {"deadline", {}, Integer, [&](auto) { return std::int64_t(*session.state()->loanInterestNext); }},
            {"date", {}, Integer, [&](auto) { return std::int64_t(session.state()->date); }},
            {"cursor", {}, Integer, [&](auto) { return std::int64_t(session.state()->worldNextUpdate); }},
            {"loan", {}, Integer, [&](auto) { return std::int64_t(session.state()->account.loan); }},
            {"tick", {}, Nil, [&](auto) -> ScriptValue {
                wall += 151;
                session.updateClock(wall);
                return {};
            }},
            {"restore", {}, Nil, [&](auto) -> ScriptValue {
                session.save(storage, selected);
                auto reopened = prepareSession(storage, selected, profile, {});
                session.publish(reopened, selected);
                session.state()->bootComplete = true;
                wall = 0;
                return {};
            }},
            {"dispatch", {}, Nil, [&](auto) -> ScriptValue {
                auto change = session.prepareWorldUpdate();
                session.commitSecurity(change);
                return {};
            }},
        }, {.hostCalls = 4096});
        const std::array<ScriptValue, 1> args{custom};
        scenario.invoke("run", args);
    }
    {
        const auto selected = ContentSet::load({base, root / "retained-first-on-tie"}, &data);
        const auto sceneHome = root / "retained-order-profile";
        const auto profile = checkpoint(selected, sceneHome);
        const SessionStorage storage(sceneHome);
        auto opening = prepareSession(storage, selected, profile, [&](ScriptCancellation cancellation) {
            return createSession(selected, profile, mask, SessionRandom(12345), std::move(cancellation));
        });
        GameSession game;
        game.publish(opening, selected);
        auto &state = *game.state();
        state.setCampaignProgramVersion("revelation", 0.1f);
        auto queue = *state.worldSchedule;
        Files saved;
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        const auto accepted = [](auto operation) {
            try {
                operation();
                return true;
            } catch (const std::exception &) {
                return false;
            }
        };
        const auto restoreQueue = [&](const ContentSet &active) {
            return accepted([&] {
                auto reopened = prepareSession(storage, active, profile, {});
                queue = *reopened.state()->worldSchedule;
            });
        };
        const auto argument = [](Args args, std::size_t index) { return std::get<std::int64_t>(args[index]); };
        const auto file = root / "world_queue.lua";
        const auto source = Detail::readFile(file, maxScriptSourceBytes);
        ScriptProgram scenario(std::string_view(reinterpret_cast<const char *>(source.data()), source.size()),
                               "world queue selection", {
            {"date", {}, Integer, [&](Args) { return std::int64_t(state.date); }},
            {"next_sequence", {}, Integer, [&](Args) { return std::int64_t(queue.nextSequence); }},
            {"count", {}, Integer, [&](Args) { return std::int64_t(queue.events.size() + queue.pendingPlots.size()); }},
            {"insert", {String, Integer}, Boolean, [&](Args args) {
                return accepted([&] { queue.insertPack(argument(args, 1), Test::basePackEvent(std::get<std::string>(args[0]))); });
            }},
            {"scene", {Integer, Integer, Integer}, Boolean, [&](Args args) {
                const auto date = static_cast<std::uint32_t>(argument(args, 0));
                const PlotScene scene{static_cast<std::uint32_t>(argument(args, 1)),
                                      static_cast<std::uint32_t>(argument(args, 2))};
                return accepted([&] {
                    if (queue.pendingPlots.empty()) queue.retainPlotScene(date, scene.act, scene.scene);
                    else queue.insertPlotScene(date, scene);
                });
            }},
            {"active", {Integer}, String, [&](Args args) {
                std::string rows;
                for (const auto &event : queue.events) {
                    if (event.date != argument(args, 0)) continue;
                    if (!rows.empty()) rows += ' ';
                    rows += event.pack.name + ":" + std::to_string(event.sequence);
                }
                return rows;
            }},
            {"retained", {Integer}, String, [&](Args args) {
                std::string rows;
                for (const auto &scene : queue.pendingPlots) {
                    if (scene.date != argument(args, 0)) continue;
                    if (!rows.empty()) rows += ' ';
                    rows += std::to_string(scene.act) + ":" + std::to_string(scene.scene) + ":" + std::to_string(scene.sequence);
                }
                return rows;
            }},
            {"save", {}, Nil, [&](Args) -> ScriptValue {
                state.worldSchedule = queue;
                game.save(storage, selected);
                saved = snapshot(sceneHome);
                return {};
            }},
            {"restore", {String}, Nil, [&](Args args) -> ScriptValue {
                const auto &id = std::get<std::string>(args[0]);
                auto reopened = prepareSession(storage, id == "bundled" ? content : selected, profile, {});
                queue = *reopened.state()->worldSchedule;
                return {};
            }},
            {"restore_placement", {String}, Boolean, [&](Args args) {
                const auto &id = std::get<std::string>(args[0]);
                const auto placement = ContentSet::load({base, root / "retained-first-on-tie", root / id}, &data);
                return restoreQueue(placement);
            }},
            {"restore_capacity", {String}, Boolean, [&](Args args) {
                const auto &id = std::get<std::string>(args[0]);
                const auto policy = ContentSet::load({base, root / id}, &data);
                return restoreQueue(policy);
            }},
            {"restore_unavailable", {}, Boolean, [&](Args) {
                const auto invalid = ContentSet::load({base, root / "unavailable-named-policy"}, &data);
                return restoreQueue(invalid);
            }},
            {"dispatch_interest", {}, Integer, [&](Args) {
                state.bootComplete = true;
                state.worldNextUpdate = state.date - 1;
                state.loanInterestNext = state.date - 1;
                state.worldSchedule.emplace();
                state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
                auto update = game.prepareWorldUpdate();
                game.commitSecurity(update);
                queue = *state.worldSchedule;
                return std::int64_t(state.loanInterestNext.value());
            }},
            {"storage_unchanged", {}, Boolean, [&](Args) { return snapshot(sceneHome) == saved; }},
            {"invalid_retained_policy", {}, Nil, [&](Args) -> ScriptValue {
                const auto invalid = ContentSet::load({base, root / "retained-invalid-position"}, &data);
                queue.selectInsertion(invalid);
                return {};
            }},
        }, {.hostCalls = 4096});
        scenario.invoke("run");
    }
    const auto home = root / "active";
    {
        const auto orderHome = root / "plot-target-order-profile";
        const auto orderProfile = checkpoint(content, orderHome);
        auto state = createSession(content, orderProfile, mask, SessionRandom(12345));
        Test::addNpcTraceWorld(state);
        state.population->people.front().agent = SessionAgentFacts{"Other Agent"};
        state.setCampaignProgramVersion("revelation", 0.1f);
        state.worldSchedule->insertPlotScene(state.date - 1, {1, 2});
        state.generation = 0;
        SessionStorage(orderHome).save(state, content);
        runSelectedScene(root, base, orderHome, data, orderProfile, "target_order");
    }
    for (const auto variant : {"scene", "scene-error"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        const auto sceneHome = root / (std::string(variant) + "-profile");
        const auto sceneProfile = checkpoint(selected, sceneHome);
        const SessionStorage sceneStorage(sceneHome);
        const auto createScene = [&](ScriptCancellation cancellation) {
            return createSession(selected, sceneProfile, mask, SessionRandom(12345), std::move(cancellation));
        };
        GameSession running;
        auto initialScene = prepareSession(sceneStorage, selected, sceneProfile, createScene);
        running.publish(initialScene, selected);
        auto &captured = *running.state();
        captured.setCampaignProgramVersion("revelation", 0.1f);
        captured.worldSchedule.emplace();
        captured.worldSchedule->missionDueEnabled = false;
        captured.worldSchedule->retainPlotScene(captured.date + 10, 1, 2);
        captured.worldSchedule->insertPack(captured.date + 10, Test::basePackEvent("offer-expiry"));
        captured.worldSchedule->insertPlotScene(captured.date + 900, {9, 1});
        captured.worldSchedule->insertPack(*captured.loanInterestNext, Test::basePackEvent("loan-interest"));
        captured.worldSchedule->insertPack(captured.date + 1000, Test::basePackEvent("security-reset"));
        running.save(sceneStorage, selected);
        auto sceneOpening = prepareSession(sceneStorage, selected, sceneProfile, {});
        running.publish(sceneOpening, selected);
        auto &state = *running.state();
        state.bootComplete = true;
        state.speed = 4;
        const auto deadline = state.date + 10;
        require(state.worldSchedule->events[0].plotScene() == PlotScene{1, 2} &&
                    state.worldSchedule->events[0].sequence == 1 && state.worldSchedule->events[1].sequence == 2,
                "Scene activation lost the original tie order or sequence");
        running.updateClock(151);
        require(state.date == deadline + 2 && state.worldSchedule->events[0].date == deadline + 1 &&
                    state.worldSchedule->events[1].date == deadline,
                "Fast clock did not shift the real scene head");
        running.save(sceneStorage, selected);
        const auto savedScene = sceneStorage.load(sceneProfile, selected);
        require(savedScene.has_value(), "Missing campaign checkpoint");
        auto historical = nlohmann::json::parse(savedScene->record.begin() + 8, savedScene->record.end() - 4);
        Test::convertToLegacyPlotSceneRows(historical);
        Test::writeSessionWireFrame(sceneHome / ("Agent.state" + std::to_string(savedScene->slot)), historical);
        const auto savedFiles = snapshot(sceneHome);
        auto resumed = prepareSession(sceneStorage, selected, sceneProfile, {});
        require(resumed.state()->sameWorld(state) && snapshot(sceneHome) == savedFiles,
                "The scene or aliased clock head changed during restore");
        auto deferred = prepareSession(sceneStorage, content, sceneProfile, {});
        const auto &defaultQueue = *deferred.state()->worldSchedule;
        auto expectedEvents = state.worldSchedule->events;
        std::erase_if(expectedEvents, [](const auto &event) { return event.plotScene() == PlotScene{9, 1}; });
        require(defaultQueue.pendingPlots == std::vector{PlotSceneEvent{deadline + 890, 3, 9, 1}} &&
                    defaultQueue.events == expectedEvents && snapshot(sceneHome) == savedFiles,
                "The default selection lost the admitted scene or failed to retain the unrelated deadline");
        if (std::string_view(variant) == "scene") {
            nlohmann::json snapshots{
                {"saved_queue", SessionRecordCodec::scheduleJson(*state.worldSchedule)},
                {"deadline", deadline},
            };
            for (const std::string_view folder : {"without-scenes", "dormant-admission"}) {
                const bool replacement = folder == "dormant-admission";
                std::vector packs{root / (replacement ? "without-scene-event" : folder)};
                if (replacement) packs.push_back(root / folder);
                const auto withoutScenes = ContentSet::load(packs, &data);
                auto dormant = prepareSession(sceneStorage, withoutScenes, sceneProfile, {});
                auto &facts = snapshots[std::string(folder)];
                facts["restored_queue"] = SessionRecordCodec::scheduleJson(*dormant.state()->worldSchedule);
                GameSession waiting;
                waiting.publish(dormant, withoutScenes);
                auto update = waiting.prepareWorldUpdate();
                waiting.commitSecurity(update);
                facts["updated_queue"] = SessionRecordCodec::scheduleJson(*waiting.state()->worldSchedule);
                facts["phase_unchanged"] = waiting.state()->plotPhase == state.plotPhase;
                facts["save_unchanged"] = snapshot(sceneHome) == savedFiles;
            }
            const auto invalid = ContentSet::load({root / "without-scene-event", root / "dormant-admission",
                                                   root / "force-retained-placement"}, &data);
            auto rejectedQueue = *savedScene->state.worldSchedule;
            const auto beforeRejection = rejectedQueue;
            bool rejected = false;
            try {
                selectPlotSceneDispatch(invalid, rejectedQueue);
            } catch (const std::exception &failure) {
                require(std::string_view(failure.what()).find("Invalid plot scene placement") != std::string_view::npos,
                        "Unexpected dormant placement failure");
                rejected = true;
            }
            snapshots["forced_rejected"] = rejected;
            snapshots["rejected_queue_unchanged"] = rejectedQueue == beforeRejection;
            snapshots["rejected_save_unchanged"] = snapshot(sceneHome) == savedFiles;
            Test::checkJsonScenario(root / "plot_scene_dormant.lua", snapshots);
        }
        running.publish(resumed, selected);
        const auto beforeScene = *running.state();
        if (std::string_view(variant) == "scene-error") {
            rejects([&] { (void)running.prepareWorldUpdate(); });
            require(running.state()->sameWorld(beforeScene) && snapshot(sceneHome) == savedFiles,
                    "A failed scene published news, RNG or successor state");
            continue;
        }
        auto change = running.prepareLiveWorldUpdate();
        require(running.state()->sameWorld(beforeScene), "The prepared scene published early");
        runSelectedScene(root, base, sceneHome, data, sceneProfile, "execution");
        runSelectedScene(root, base, sceneHome, data, sceneProfile, "admission");
        runSelectedScene(root, base, sceneHome, data, sceneProfile, "handler_admission");
        runSelectedScene(root, base, sceneHome, data, sceneProfile, "handler_completion");
        runSelectedScene(root, base, sceneHome, data, sceneProfile, "compatibility");
        runSelectedScene(root, base, sceneHome, data, sceneProfile, "shared_completion");
        runSelectedScene(root, base, sceneHome, data, sceneProfile, "legacy_completion");
        for (const auto *handler : {"scene-handler-legacy", "scene-handler-mismatch", "scene-handler-duplicate",
                                    "scene-handler-successor", "scene-handler-omit", "scene-handler-incomplete"}) {
            const auto replacement = ContentSet::load({base, root / variant, root / handler}, &data);
            auto opened = prepareSession(sceneStorage, replacement, sceneProfile, {});
            GameSession replay;
            replay.publish(opened, replacement);
            const auto baseline = *replay.state();
            if (std::string_view(handler) == "scene-handler-legacy") {
                auto pending = replay.prepareLiveWorldUpdate();
                replay.commitSecurity(pending);
                require(replay.state()->sameWorld(change.state()), "Legacy scene handler diverged on the saved tie");
            } else {
                rejects([&] { (void)replay.prepareLiveWorldUpdate(); });
                require(replay.state()->sameWorld(baseline), "Rejected scene handler changed accepted state");
            }
            require(snapshot(sceneHome) == savedFiles, "Replacement scene handler wrote the checkpoint");
        }
        const auto unrelatedDate = beforeScene.date + 1200;
        running.state()->worldSchedule->insertPlotScene(unrelatedDate, {9, 1});
        const auto unrelatedEvent = running.state()->worldSchedule->events.back();
        const auto withUnrelatedEvent = *running.state();
        rejects([&] { running.commitSecurity(change); });
        require(running.state()->sameWorld(withUnrelatedEvent) && snapshot(sceneHome) == savedFiles,
                "A stale scene commit changed the live world or saved files");
        change = running.prepareLiveWorldUpdate();
        running.commitSecurity(change);
        const auto &after = *running.state();
        SessionRandom random(beforeScene.randomSeed);
        for (int i = 0; i < 2; ++i) random.draw(0, 9);
        require(after.randomSeed == random.state() && after.news->size() == 2 &&
                    formatSessionText(selected, "en", std::get<SessionText>(after.news->at(0).headline)) == "Weather service returns" &&
                    formatSessionText(selected, "en", std::get<SessionText>(after.news->at(1).headline)) == "Station opens" &&
                    after.worldSchedule->events.front().plotScene() == PlotScene{2, 4} &&
                    after.worldSchedule->events.front().date == after.date - 1 &&
                    after.worldSchedule->events[1].plotScene() == PlotScene{2, 2} &&
                    after.worldSchedule->events[1].date == after.date + 600 &&
                    after.worldSchedule->events[2].plotScene() == PlotScene{2, 3} &&
                    after.worldSchedule->events[2].date == after.date + 600 &&
                    after.worldSchedule->events[1].sequence < after.worldSchedule->events[2].sequence,
                "Scene queue lost its second-pass limit, news or successors");
        require(after.worldSchedule->events.back() == unrelatedEvent, "The fresh scene commit lost the added event");
        running.save(sceneStorage, selected);
        auto successor = prepareSession(sceneStorage, selected, sceneProfile, {});
        require(successor.state()->sameWorld(after), "Closing and reopening replayed a completed scene");
        const auto next = after.date + 600;
        running.publish(successor, selected);
        running.state()->date = next + 1;
        running.state()->worldNextUpdate = next;
        auto continued = running.prepareWorldUpdate();
        running.commitSecurity(continued);
        const auto &news = *running.state()->news;
        const auto &events = running.state()->worldSchedule->events;
        require(news.size() == 5 && news[0].type == 3 && news[1].type == 2 && news[2].type == 4 &&
                    events.front().plotScene() == PlotScene{9, 1} && events.back() == unrelatedEvent,
                "Saved overdue and tied successors ran out of order or consumed an unrelated future scene");
    }
    {
        const auto selected = ContentSet::load({base, root / "scene"}, &data);
        const auto path = root / "shifted-insertion-profile";
        const auto profile = checkpoint(selected, path);
        const SessionStorage storage(path);
        GameSession session;
        auto opening = prepareSession(storage, selected, profile, [&](ScriptCancellation cancellation) {
            return createSession(selected, profile, mask, SessionRandom(12345), std::move(cancellation));
        });
        session.publish(opening, selected);
        auto &captured = *session.state();
        captured.setCampaignProgramVersion("revelation", 0.1f);
        captured.worldSchedule.emplace();
        captured.worldSchedule->missionDueEnabled = false;
        const auto deadline = captured.date + 10;
        captured.worldSchedule->insertPlotScene(deadline, {2, 2});
        captured.worldSchedule->insertPlotScene(deadline, {2, 3});
        captured.worldSchedule->insertPack(*captured.loanInterestNext, Test::basePackEvent("loan-interest"));
        captured.worldSchedule->insertPack(deadline + 1000, Test::basePackEvent("security-reset"));
        session.save(storage, selected);
        auto staged = prepareSession(storage, selected, profile, {});
        session.publish(staged, selected);
        auto &state = *session.state();
        state.bootComplete = true;
        state.speed = 4;
        session.updateClock(151);
        require(state.worldSchedule->events[0].date == deadline + 1 &&
                    state.worldSchedule->events[1].date == deadline,
                "Fast clock did not shift the tied scene head");
        state.worldSchedule->insertPlotScene(deadline, {2, 4});
        const auto expected = state.worldSchedule->events;
        session.save(storage, selected);
        auto reopened = prepareSession(storage, selected, profile, {});
        require(reopened.state()->worldSchedule->events == expected,
                "Save and reopen changed the shifted insertion queue");
        session.publish(reopened, selected);
        const auto runAt = [&](auto date) {
            session.state()->date = date;
            session.state()->worldNextUpdate = date - 1;
            auto change = session.prepareWorldUpdate();
            session.commitSecurity(change);
        };
        runAt(deadline);
        require(session.state()->news->empty(), "Scene ran at deadline equality");
        runAt(deadline + 1);
        require(session.state()->news->size() == 1 && session.state()->news->at(0).type == 4,
                "Inserted scene did not run alone");
        runAt(deadline + 2);
        const auto &news = *session.state()->news;
        require(news.size() == 3 && news[0].type == 3 && news[1].type == 2 && news[2].type == 4,
                "Shifted scene and old tie ran out of order");
    }
    const auto profile = checkpoint(content, home);
    const SessionStorage storage(home);
    unsigned creations = 0;
    const auto create = [&](ScriptCancellation cancellation) {
        ++creations;
        return createSession(content, profile, mask, SessionRandom(12345), std::move(cancellation));
    };
    GameSession session;
    session.updateClock(1000000);
    auto opening = prepareSession(storage, content, profile, create);
    session.publish(opening, content);
    auto *active = session.state();
    const auto initial = active->date;
    const auto rng = active->randomSeed;
    auto files = snapshot(home);
    session.updateClock(5000000);
    require(active->date == initial, "Boot-incomplete session invoked the clock");
    active->bootComplete = true;
    session.updateClock(1000);
    require(active->date == initial, "Unbooted update consumed elapsed time");
    session.updateClock(1001);
    require(active->date == initial + 1 && active->randomSeed == rng, "Active clock lost date or RNG ownership");
    require(snapshot(home) == files && active->generation == 1 && active->messages.size() == 1,
            "Clock saved or redelivered content");
    auto rejectedSpeed = prepareSessionCommand(session, SetSessionSpeed{2});
    auto pause = prepareSessionCommand(session, SetSessionSpeed{0});
    require(active->speed == 1, "Speed preparation published before acceptance");
    GameSession other;
    rejects([&] { pause.commit(other); });
    pause.commit(session);
    require(active->speed == 0 && !prepareSessionCommand(session, UpdateSessionWorld{1100}).pending(),
            "Paused command ran a scheduled tick");
    rejects([&] { rejectedSpeed.commit(session); });
    rejects([&] { pause.commit(session); });

    auto veryFast = prepareSessionCommand(session, SetSessionSpeed{3});
    auto moved = std::move(veryFast);
    rejects([&] { veryFast.commit(session); });
    moved.commit(session);
    const auto beforeWorld = *active;
    auto startup = prepareSessionCommand(session, UpdateSessionWorld{1100});
    require(startup.pending() && startup.world() && active->sameWorld(beforeWorld),
            "World preparation published before acceptance");
    startup.commit(session);
    rejects([&] { startup.commit(session); });
    storage.save(*active, content);
    files = snapshot(home);
    auto restored = prepareSession(storage, content, profile, create);
    auto oldSpeed = prepareSessionCommand(session, SetSessionSpeed{1});
    session.publish(restored, content);
    rejects([&] { oldSpeed.commit(session); });
    active = session.state();
    session.updateClock(150);
    require(active->date == initial + 1, "Reload kept the old clock boundary");
    session.updateClock(151);
    require(active->date == initial + 1 + 3903 && active->speed == 3 && creations == 1,
            "Reload reset saved date/speed or ran initialization");
    require(snapshot(home) == files, "Clock restore/update rewrote storage");
    const auto old = active;
    const auto broken = ContentSet::load({base, root / "module"}, &data);
    const auto brokenHome = root / "broken";
    const auto brokenProfile = checkpoint(broken, brokenHome);
    const auto untouched = snapshot(brokenHome);
    rejects([&] {
        prepareSession(SessionStorage(brokenHome), broken, brokenProfile, [&](ScriptCancellation token) {
            return createSession(broken, brokenProfile, mask, SessionRandom(12345), std::move(token));
        });
    });
    require(session.state() == old && snapshot(brokenHome) == untouched,
            "Failed clock preparation replaced live state or saved a candidate");
    const auto gate = ContentSet::load({base, root / "boot-gate"}, &data);
    const auto gateHome = root / "gated";
    const auto gateProfile = checkpoint(gate, gateHome);
    auto gated = prepareSession(SessionStorage(gateHome), gate, gateProfile, [&](ScriptCancellation token) {
        return createSession(gate, gateProfile, mask, SessionRandom(12345), std::move(token));
    });
    session.publish(gated, gate);
    files = snapshot(gateHome);
    const auto gatedDate = session.state()->date;
    session.updateClock(1000000);
    session.state()->bootComplete = true;
    rejects([&] { session.updateClock(1001); });
    session.updateClock(2002);
    require(session.state()->date == gatedDate && snapshot(gateHome) == files, "Clock failure changed session/storage");
    session.reset();
    session.updateClock(1000000);
    require(!session.state(), "Reset retained clock state");
    std::cout << "Default/custom clock timing, ownership, restore and failures passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4)
            return 2;
        run(fs::path(argv[1]), fs::path(argv[2]), fs::path(argv[3]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
