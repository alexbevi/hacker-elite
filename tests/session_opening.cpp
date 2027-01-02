// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "game/company_world.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "content/content_set.h"
#include "debug/log.h"
#include "resources/detail.h"
#include "seizure_state_fixture.h"
#include "financial_world_fixture.h"
#include "npc_world_fixture.h"
#include "fine_objective_fixture.h"
#include <array>
#include <fstream>
#include <iostream>

using namespace HackerElite;
namespace {
namespace fs = std::filesystem;
void require(bool value, const char *message) { if (!value) throw std::runtime_error(message); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected session opening rejection");
}
template<class F> void storageRejects(F operation, SessionStorageCode code) {
    try { operation(); }
    catch (const SessionStorageError &error) { require(error.code() == code, "Wrong session opening storage error"); return; }
    throw std::runtime_error("Expected session opening storage rejection");
}
std::vector<char> bytes(const fs::path &path) {
    std::ifstream input(path, std::ios::binary);
    require(bool(input), "Cannot read fixture slot");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}
void write(const fs::path &path, const char *data, std::size_t size) {
    std::ofstream output(path, std::ios::binary);
    output.write(data, static_cast<std::streamsize>(size)); output.close();
    require(!output.fail(), "Cannot edit fixture slot");
}
void run(const ContentSet &content, const fs::path &liveRoot, const fs::path &newRoot, const IcuData &data, const fs::path &base) {
    OnboardingProfile profile;
    require(OnboardingProfiles(liveRoot).load("Agent", profile).succeeded(), "Cannot read connected fixture");
    const SessionStorage storage(liveRoot);
    const Image mask{594,315,std::vector<std::uint8_t>(594*315*4,255)};
    const auto warmUp = createOpeningSession(content, profile, mask, SessionRandom(12345), {});
    require(warmUp.state.winningCodeMask == 0x3882485cu,
            "Full opening did not scale the pre-world draws in mask byte order");
    require(warmUp.state.randomSeed == 1137195572, "Full opening did not consume exactly four mask draws");
    require(std::holds_alternative<SessionRandomState::Linux>(acquireSessionRandom().state().value()),
            "New sessions did not select the Linux draw stream");

    const auto root = liveRoot.parent_path();
    const auto dateOnly = ContentSet::load({base, root / "date-only-mode"}, &data);
    const auto unavailable = ContentSet::load({base, root / "unavailable-warmup"}, &data);
    const auto openingWith = [&](const ContentSet &selection) {
        return prepareSession(storage, selection, profile, [&](ScriptCancellation cancellation) {
            return createOpeningSession(selection, profile, mask, SessionRandom(12345), std::move(cancellation));
        });
    };
    require(!supportsOpeningBeforeGatewaySelection(dateOnly), "Date-only mode still opened the unregistered world");
    const auto dateOnlyOpening = openingWith(dateOnly);
    const auto direct = prepareSession(storage, dateOnly, profile, [&](ScriptCancellation cancellation) {
        return createSession(dateOnly, profile, mask, SessionRandom(12345), std::move(cancellation),
                             SessionCreationFacts::PendingWorld);
    });
    require(!dateOnlyOpening.state()->winningCodeMask && !dateOnlyOpening.state()->pendingPlayerBank &&
                dateOnlyOpening.state()->date == direct.state()->date &&
                dateOnlyOpening.state()->randomSeed == direct.state()->randomSeed,
            "Selected date-only opening consumed warm-up draws or deferred registration");
    bool modeRejected = false;
    try {
        (void)openingWith(unavailable);
    } catch (const std::runtime_error &error) {
        modeRejected = std::string_view(error.what()).find("Session opening policy selected an unavailable mode") !=
                       std::string_view::npos;
    }
    require(modeRejected && !storage.load(profile, content), "Unavailable warm-up published a new save");

    {
        const auto selected = ContentSet::load({base, root / "date-only-mode", root / "selected-new-world-data"}, &data);
        const auto legacy = ContentSet::load({root / "base-without-new-world-data", root / "date-only-mode"}, &data);
        const auto failureWith = [&](std::string_view name) -> std::string {
            const auto rejected = ContentSet::load({base, root / "date-only-mode", root / name}, &data);
            try {
                (void)openingWith(rejected);
                return {};
            } catch (const std::exception &error) {
                return error.what();
            }
        };
        const auto selectedOpening = openingWith(selected);
        const auto legacyOpening = openingWith(legacy);
        const auto &initial = *dateOnlyOpening.state();
        const auto incomplete = failureWith("incomplete-new-world-data");
        const auto unavailableStep = failureWith("unavailable-new-world-data");
        const auto featureless = failureWith("featureless-new-world-data");
        const auto source = Detail::readFile(root / "new_world_data.lua", maxScriptSourceBytes);
        ScriptProgram scenario(std::string(source.begin(), source.end()), "new_world_data.lua", {});
        const std::array<ScriptValue, 6> args{selectedOpening.state()->sameWorld(initial),
            legacyOpening.state()->sameWorld(initial), incomplete, unavailableStep, featureless,
            !storage.load(profile, content)};
        scenario.invoke("run", args);
    }

    {
        const auto selection = ContentSet::load({base, root / "date-only-mode", root / "selected-interest-opening"}, &data);
        const auto failed = ContentSet::load({base, root / "failed-interest-opening"}, &data);
        const auto script = Detail::readFile(root / "interest_opening.lua", maxScriptSourceBytes);
        ScriptProgram scenario(std::string(script.begin(), script.end()), "interest_opening.lua", {});
        const auto checkDeadline = [&](const SessionState &state, bool known) {
            const std::array<ScriptValue, 4> args{std::int64_t(state.date), std::int64_t(state.loanInterestNext.value()),
                std::int64_t(state.worldSchedule->firstLoanInterestDeadline().value()), known};
            scenario.invoke("check_deadline", args);
        };
        auto created = openingWith(selection);
        checkDeadline(*created.state(), false);
        GameSession cancelledSession;
        auto cancelled = std::make_shared<std::atomic_bool>(true);
        rejects([&] { cancelledSession.publish(created, selection, cancelled); });
        require(created.state() && !cancelledSession.state() && !fs::exists(liveRoot / "Agent.state0"),
                "Cancelled opening published a new save");

        const auto legacyRoot = root / "legacy-interest";
        const auto knownRoot = root / "known-interest";
        const auto beforeLegacy = bytes(legacyRoot / "Agent.state0");
        const auto beforeKnown = bytes(knownRoot / "Agent.state0");
        const NewSessionFactory noFactory = [](ScriptCancellation) -> SessionState {
            throw std::runtime_error("A saved interest deadline called the new-game factory");
        };
        const SessionStorage legacy(legacyRoot), known(knownRoot);
        bool selectorRejected = false;
        try {
            (void)prepareSession(legacy, failed, profile, noFactory);
        } catch (const ScriptError &error) {
            selectorRejected = std::string_view(error.what()).find("selected interest opening failed") != std::string_view::npos;
        }
        require(selectorRejected, "Missing deadline bypassed the failed selector");
        checkDeadline(*prepareSession(legacy, selection, profile, noFactory).state(), false);
        checkDeadline(*prepareSession(known, failed, profile, noFactory).state(), true);
        require(bytes(legacyRoot / "Agent.state0") == beforeLegacy && bytes(knownRoot / "Agent.state0") == beforeKnown &&
                    !fs::exists(legacyRoot / "Agent.state1") && !fs::exists(knownRoot / "Agent.state1"),
                "Interest opening rewrote saved state");
    }

    unsigned calls = 0;
    const auto makeNew = [&](ScriptCancellation cancellation) {
        ++calls;
        return createSession(content, profile, mask, SessionRandom::fromLinuxSeed(12345), std::move(cancellation));
    };
    Resources resources;
    resources.load(liveRoot.parent_path()/"assets", ResourceVariant::WindowsLinux);
    const auto reader = resources.reader();
    GameSession session;
    {
        auto abandoned = prepareSession(storage, content, profile, makeNew, {}, nullptr, reader);
        require(abandoned.state() && !session.state() && !fs::exists(liveRoot/"Agent.state0"), "Preparation changed live state or files");
    }
    auto opening = prepareSession(storage, content, profile, makeNew, {}, nullptr, reader);
    const auto prepared = opening.state();
    require(prepared->gateway.instanceId == 0 && prepared->gateway.proximity == 0 &&
            prepared->gateway.definitionValue == 15000 && prepared->progress == SessionProgress{0,0,0},
        "New opening did not capture selected player construction facts and mounted definition value");
    auto negativeValue = *prepared;
    fs::remove(liveRoot.parent_path()/"assets/data/gatewaydefs.txt");

    require(calls == 2 && prepared->generation == 0, "Unexpected factory calls before publication");
    fs::create_directory(liveRoot/"Agent.state0");
    storageRejects([&] { session.publish(opening, content); }, SessionStorageCode::NotRegular);
    require(!session.state() && opening.state() == prepared && calls == 2 && prepared->generation == 0,
        "Failed first save lost or recreated the prepared candidate");
    fs::remove(liveRoot/"Agent.state0");
    auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { session.publish(opening, content, cancelled); });
    require(opening.state() == prepared && !session.state() && !fs::exists(liveRoot/"Agent.state0"), "Cancelled publication saved or consumed state");
    const auto opened = session.publish(opening, content);
    require(opened.origin == SessionOrigin::Created && !opened.recovered && !opened.cleanup && !opening.state()
        && session.state() == prepared && session.state()->generation == 1 && calls == 2, "Retry did not publish the original candidate once");
    const auto active = session.state();
    rejects([&] { session.publish(opening, content); });
    require(session.state() == active, "Consumed preparation replaced live state again");
    active->bootComplete = true; active->connected = true; active->route.push_back("128.185.0.8");
    active->savedRoute = {"127.0.0.1", "128.185.0.4"}; active->account.balance = 731;
    active->worldNextUpdate = active->date + 300;
    storage.save(*active, content);
    const auto first = bytes(liveRoot/"Agent.state0"), second = bytes(liveRoot/"Agent.state1");
    const NewSessionFactory forbidden = [&](ScriptCancellation)->SessionState { ++calls; throw std::runtime_error("Restore called the factory"); };
    auto loaded = storage.load(profile, content);
    auto restoring = prepareLoadedSession(storage, content, profile, std::move(loaded), forbidden, {}, nullptr, reader);
    {
        const auto script = Detail::readFile(root / "session_restore.lua", maxScriptSourceBytes);
        ScriptProgram scenario(std::string(script.begin(), script.end()), "session_restore.lua", {});
        const auto checkRoute = [&](const SessionState &candidate) {
            const std::array<ScriptValue, 5> args{active->connected, candidate.connected,
                std::int64_t(candidate.route.size()), candidate.route.empty() ? std::string{} : candidate.route.front(),
                candidate.savedRoute == active->savedRoute};
            scenario.invoke("check_route", args);
        };
        checkRoute(*restoring.state());

        const auto original = *active;
        const auto revision = session.revision();
        const auto firstModified = fs::last_write_time(liveRoot / "Agent.state0");
        const auto secondModified = fs::last_write_time(liveRoot / "Agent.state1");
        const auto verifyReadOnly = [&] {
            require(session.state() == active && session.revision() == revision &&
                        active->generation == original.generation && active->sameWorld(original) && calls == 2 &&
                        bytes(liveRoot / "Agent.state0") == first && bytes(liveRoot / "Agent.state1") == second &&
                        fs::last_write_time(liveRoot / "Agent.state0") == firstModified &&
                        fs::last_write_time(liveRoot / "Agent.state1") == secondModified,
                    "Restore preparation changed the active world, called the factory or wrote a save");
        };

        const auto checkLogin = [&](const ContentSet &selected, bool replacement) {
            auto candidate = prepareSession(storage, selected, profile, forbidden, {}, nullptr, reader);
            const auto before = *candidate.state();
            GameSession loggedIn;
            loggedIn.publishLogin(candidate, selected);
            auto after = *loggedIn.state();
            const auto cursor = after.worldNextUpdate;
            after.worldNextUpdate = before.worldNextUpdate;
            const std::array<ScriptValue, 4> facts{replacement, std::int64_t(before.worldNextUpdate),
                std::int64_t(cursor), after.sameWorld(before)};
            scenario.invoke("check_login_cursor", facts);
            verifyReadOnly();
        };
        checkLogin(content, false);
        const auto retainedCursor = ContentSet::load({base, root / "retained-login-cursor"}, &data);
        checkLogin(retainedCursor, true);

        const auto invalidCursor = ContentSet::load({base, root / "invalid-login-cursor"}, &data);
        auto rejectedLogin = prepareSession(storage, invalidCursor, profile, forbidden, {}, nullptr, reader);
        const auto before = *rejectedLogin.state();
        bool refusedCursor = false;
        try {
            session.publishLogin(rejectedLogin, invalidCursor);
        } catch (const std::runtime_error &error) {
            refusedCursor = std::string_view(error.what()) == "Invalid Login world cursor";
        }
        const std::array<ScriptValue, 2> rejection{refusedCursor,
            rejectedLogin.state() && rejectedLogin.state()->sameWorld(before)};
        scenario.invoke("check_failed_login_cursor", rejection);
        GameSession resumed;
        resumed.publish(rejectedLogin, invalidCursor);
        const std::array<ScriptValue, 1> direct{resumed.state()->sameWorld(before)};
        scenario.invoke("check_direct_restore_cursor", direct);
        verifyReadOnly();

        const auto reordered = ContentSet::load({base, root / "reordered-restore"}, &data);
        auto alternate = prepareSession(storage, reordered, profile, forbidden, {}, nullptr, reader);
        checkRoute(*alternate.state());
        require(alternate.state()->sameWorld(*restoring.state()), "Reordered restore changed the saved world");
        verifyReadOnly();

        for (const auto &[folder, expected] : std::array{
                 std::pair{"failed-restore", "restore failed after schedule"},
                 std::pair{"omitted-restore", "flow omitted required steps"},
                 std::pair{"premature-restore", "step is unavailable"},
                 std::pair{"known-file-repair", "Restored world repair step is unavailable"},
             }) {
            const auto rejected = ContentSet::load({base, root / folder}, &data);
            bool correctFailure = false;
            try {
                (void)prepareSession(storage, rejected, profile, forbidden, {}, nullptr, reader);
            } catch (const std::exception &error) {
                correctFailure = std::string_view(error.what()).find(expected) != std::string_view::npos;
            }
            require(correctFailure, "Invalid restored flow reached publication or failed at an unexpected step");
            verifyReadOnly();
        }

        const auto legacyRoot = root / "legacy-world";
        const SessionStorage legacy(legacyRoot);
        const auto savedLegacy = bytes(legacyRoot / "Agent.state0");
        const auto modifiedLegacy = fs::last_write_time(legacyRoot / "Agent.state0");
        const auto checkLegacyFiles = [&] {
            require(bytes(legacyRoot / "Agent.state0") == savedLegacy &&
                        fs::last_write_time(legacyRoot / "Agent.state0") == modifiedLegacy &&
                        !fs::exists(legacyRoot / "Agent.state1"),
                    "Repair preparation wrote a legacy save");
        };
        const auto unavailableRepair = ContentSet::load({base, root / "unavailable-legacy-repair"}, &data);
        const auto inspected = legacy.load(profile, unavailableRepair);
        require(inspected.has_value(), "Storage inspection attempted live repair");
        bool unavailableRejected = false;
        try {
            (void)prepareSession(legacy, unavailableRepair, profile, forbidden);
        } catch (const std::runtime_error &error) {
            unavailableRejected = std::string_view(error.what()) == "Restored world repair step is unavailable";
        }
        require(unavailableRejected, "A repair ran without a world source");
        checkLegacyFiles();

        unsigned attemptedReads = 0;
        const CompanyWorldSource failedSource{
            [&]() -> Image {
                ++attemptedReads;
                throw std::runtime_error("Fixture world mask unavailable");
            },
            [&](std::string_view) -> std::vector<std::uint8_t> {
                ++attemptedReads;
                throw std::runtime_error("Fixture world data unavailable");
            },
        };
        rejects([&] { (void)prepareSession(legacy, content, profile, forbidden, {}, &failedSource); });
        require(attemptedReads > 0, "Legacy repair did not reach the unavailable mounted dependency");
        checkLegacyFiles();

        const auto selectedRepair = ContentSet::load({base, root / "selected-legacy-repair"}, &data);
        const auto repaired = prepareSession(legacy, selectedRepair, profile, forbidden);
        const auto &state = *repaired.state();
        const auto *bank = state.findHost("128.185.0.4");
        const auto bankFiles = bank && bank->files ? bank->files->entries().size() : 0;
        const std::array<ScriptValue, 5> repairFacts{
            inspected->state.remoteFilesInitialized, state.remoteFilesInitialized, state.companyWorld.has_value(),
            state.date == inspected->state.date, std::int64_t(bankFiles),
        };
        scenario.invoke("check_legacy_repair", repairFacts);
        checkLegacyFiles();
        verifyReadOnly();
    }
    auto changed = storage.load(profile, content)->state; changed.account.balance = 999; storage.save(changed, content);
    storageRejects([&] { session.publish(restoring, content); }, SessionStorageCode::Stale);
    require(session.state() == active && active->generation == 2 && restoring.state() && calls == 2, "Stale restoration consumed pending or live state");
    auto fresh = prepareSession(storage, content, profile, forbidden);
    const auto updated0 = bytes(liveRoot/"Agent.state0"), updated1 = bytes(liveRoot/"Agent.state1");
    auto edited = changed; edited.account.balance = 1001;
    const auto editedBytes = encodeSessionRecord(edited, content);
    const auto originalTime = fs::last_write_time(liveRoot/"Agent.state0");
    write(liveRoot/"Agent.state0", reinterpret_cast<const char *>(editedBytes.data()), editedBytes.size());
    fs::last_write_time(liveRoot/"Agent.state0", originalTime);
    storageRejects([&] { session.publish(fresh, content); }, SessionStorageCode::Stale);
    require(session.state() == active && fresh.state(), "Same-generation edit replaced live or prepared state");
    write(liveRoot/"Agent.state0", updated0.data(), updated0.size());
    const auto baseline = storage.load(profile, content);
    require(!storage.verifyCurrent(profile, content, *baseline), "Unchanged snapshot became recovered");
    const auto reselected = ContentSet::load({base}, &data);
    require(!storage.verifyCurrent(profile, reselected, *baseline), "Reselected content changed the saved snapshot");
    auto damaged = updated1; damaged.back() ^= 1;
    write(liveRoot/"Agent.state1", damaged.data(), damaged.size());
    require(storage.verifyCurrent(profile, content, *baseline), "Changed peer damage was not reported");
    write(liveRoot/"Agent.state1", reinterpret_cast<const char *>(editedBytes.data()), editedBytes.size());
    storageRejects([&] { storage.verifyCurrent(profile, content, *baseline); }, SessionStorageCode::Conflict);
    write(liveRoot/"Agent.state1", "bad", 3);
    storageRejects([&] { storage.verifyCurrent(profile, content, *baseline); }, SessionStorageCode::Record);
    write(liveRoot/"Agent.state1", updated1.data(), updated1.size());
    const auto previousRandom = active->randomSeed;
    const auto restored = session.publish(fresh, content);
    require(restored.origin == SessionOrigin::Restored && !fresh.state() && session.state()->generation == 3
        && session.state()->bootComplete && !session.state()->connected && session.state()->account.balance == 999
        && session.state()->randomSeed == previousRandom
        && bytes(liveRoot/"Agent.state0") == updated0 && bytes(liveRoot/"Agent.state1") == updated1 && calls == 2,
        "Restore rewrote storage, regenerated content or lost saved values");
    require(first != updated0 && second == updated1, "Fixture did not exercise a newer saved generation");
    const auto old = session.state();
    {
        auto diagnostic = prepareSession(SessionStorage(newRoot), content, profile, [&](ScriptCancellation token) {
            auto created = makeNew(std::move(token)); created.profile.identity->releases["fixture"] = "diagnostic-only"; return created;
        });
        require(diagnostic.state() && session.state() == old && !fs::exists(newRoot/"Agent.state0"),
            "Diagnostic releases invalidated preparation or published it");
    }
    rejects([&] { prepareSession(SessionStorage(newRoot), content, profile, [&](ScriptCancellation token) {
        auto wrong = makeNew(std::move(token)); wrong.generation = 7; return wrong;
    }); });
    rejects([&] { prepareSession(SessionStorage(newRoot), content, profile, [&](ScriptCancellation token) {
        auto wrong = makeNew(std::move(token)); wrong.profile.registration.password = "wrong checkpoint"; return wrong;
    }); });
    unsigned cancelledCalls = 0;
    rejects([&] { prepareSession(SessionStorage(newRoot), content, profile, [&](ScriptCancellation)->SessionState {
        ++cancelledCalls; throw std::runtime_error("Factory must not run");
    }, cancelled); });
    require(!cancelledCalls, "Pre-cancelled preparation called a factory");
    auto late = std::make_shared<std::atomic_bool>(false);
    rejects([&] { prepareSession(SessionStorage(newRoot), content, profile, [&](ScriptCancellation token) {
        auto created = makeNew(token); late->store(true); return created;
    }, late); });
    require(session.state() == old && !fs::exists(newRoot/"Agent.state0"), "Failed preparation replaced the live session or wrote files");
    auto pending = prepareSession(SessionStorage(newRoot), content, profile, makeNew);
    const auto pendingState = pending.state();
    fs::create_directory(newRoot/"Agent.state0");
    storageRejects([&] { session.publish(pending, content); }, SessionStorageCode::NotRegular);
    require(session.state() == old && pending.state() == pendingState, "A second agent's failed publication replaced the live session");
    fs::remove(newRoot/"Agent.state0");
    const auto oldBytes = bytes(liveRoot/"Agent.state0");
    session.publish(pending, content);
    require(session.state() == pendingState && session.state()->generation == 1 && bytes(liveRoot/"Agent.state0") == oldBytes,
        "Preparation was not bound to its original store");
    session.reset();
    require(!session.state() && fs::exists(newRoot/"Agent.state0"), "Reset removed persisted state");
    auto terminal = *SessionStorage(newRoot).load(profile, content);
    Test::addSeizureState(terminal.state);
    SessionStorage(newRoot).save(terminal.state, content);
    const auto selected = SessionStorage(newRoot).load(profile, content);
    require(selected && selected->state.obituary, "Terminal fixture did not publish");
    const auto original = bytes(newRoot/(selected->slot ? "Agent.state1" : "Agent.state0"));
    bool rejected = false;
    try { (void)prepareSession(SessionStorage(newRoot), content, profile, forbidden); }
    catch (const std::exception &error) { rejected = std::string_view(error.what()) == "Terminal session presentation is unavailable"; }
    require(rejected && bytes(newRoot/(selected->slot ? "Agent.state1" : "Agent.state0")) == original && !session.state(),
        "Unsupported terminal opening ran preparation, rewrote storage or resumed play");
    const auto negativeRoot = newRoot / "negative-value";
    fs::create_directory(negativeRoot);
    for (const auto name : {"Agent.usr", "Agent.tmp"}) fs::copy_file(newRoot/name, negativeRoot/name);
    negativeValue.gateway.definitionValue = INT32_MIN;
    SessionStorage(negativeRoot).save(negativeValue, content);
    const auto savedNegative = bytes(negativeRoot/"Agent.state0");
    auto normalized = prepareSession(SessionStorage(negativeRoot), content, profile, forbidden, {}, nullptr, reader);
    require(normalized.state()->gateway.definitionValue == 0 &&
            SessionStorage(negativeRoot).load(profile, content)->state.gateway.definitionValue == INT32_MIN &&
            bytes(negativeRoot/"Agent.state0") == savedNegative,
        "Restored value did not use selected native normalization or rewrote the raw slot");
    for (const auto enabled : {false, true}) {
        const auto dueRoot = newRoot / (enabled ? "due-enabled" : "due-disabled");
        fs::create_directory(dueRoot);
        for (const auto name : {"Agent.usr", "Agent.tmp"}) fs::copy_file(newRoot/name, dueRoot/name);
        auto state = negativeValue; state.generation = 0;
        require(state.worldSchedule.has_value(), "Missing prepared queue fixture");
        std::erase_if(state.worldSchedule->events,[](const auto &event){return isStatelessPackEvent(event, "hacker-elite", "mission-due-check");});
        state.worldSchedule->missionDueEnabled = enabled;
        if (enabled) state.worldSchedule->insertPack(1, Test::basePackEvent("mission-due-check"));
        const SessionStorage dueStorage(dueRoot);
        dueStorage.save(state, content);
        dueStorage.save(state, content);
        const auto original0 = bytes(dueRoot/"Agent.state0"), original1 = bytes(dueRoot/"Agent.state1");
        const auto modified = fs::last_write_time(dueRoot/"Agent.state1");
        auto opened = prepareSession(dueStorage, content, profile, forbidden, {}, nullptr, reader);
        require(opened.state()->worldSchedule->missionDueEnabled == enabled,
            "Opening changed a known daily phase");
        require(Test::firstScheduledDeadline(*opened.state()->worldSchedule, "mission-due-check") ==
                    (enabled ? std::optional<std::uint32_t>{1} : std::nullopt),
            "Opening changed the pending cursor for a known daily phase");
        require(bytes(dueRoot/"Agent.state0") == original0 && bytes(dueRoot/"Agent.state1") == original1 &&
                fs::last_write_time(dueRoot/"Agent.state1") == modified && dueStorage.load(profile, content)->state.sameWorld(state),
            "Daily phase opening changed slots or captured cursor");
    }
    for(const auto owner:{"player","offer","npc"}) {
        const auto fineRoot=newRoot/(std::string("fine-")+owner);fs::create_directory(fineRoot);
        for(const auto name:{"Agent.usr","Agent.tmp"})fs::copy_file(newRoot/name,fineRoot/name);
        auto state=negativeValue;state.generation=0;
        Test::addFinancialWorld(state);Test::addNpcWorld(state);Test::addFineObjectives(state);
        if(std::string_view(owner)!="player")state.missions.clear();
        if(std::string_view(owner)!="offer")state.missionBoard->offers.clear();
        if(std::string_view(owner)!="npc")state.npcWorld->people.front().missions.clear();
        const SessionStorage fineStorage(fineRoot);fineStorage.save(state,content);
        const auto original=bytes(fineRoot/"Agent.state0");const auto modified=fs::last_write_time(fineRoot/"Agent.state0");
        const auto previousCalls=calls;bool rejected=false;
        try {
            auto opened = prepareSession(fineStorage,content,profile,forbidden,{},nullptr,reader);
            require(std::string_view(owner)=="player" && opened.state()->missions==state.missions,
                "Opening changed a saved Player fine or admitted an unsupported owner");
        }
        catch(const std::exception &error){
            if(std::string_view(error.what())!="Fine offer or NPC execution is unavailable")throw;
            rejected=true;
        }
        require(rejected==(std::string_view(owner)!="player")&&calls==previousCalls&&!session.state()&&bytes(fineRoot/"Agent.state0")==original&&
            fs::last_write_time(fineRoot/"Agent.state0")==modified&&fineStorage.load(profile,content)->state.sameWorld(state),
            "Unsupported fine owner entered gameplay, changed raw facts or rewrote storage");
    }

}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5) return 2;
        const IcuData data{std::filesystem::path(argv[1])};
        const auto content = ContentSet::load({std::filesystem::path(argv[2])}, &data);
        const std::array<std::string, 3> debug{"session-opening-contract", "-vv", "--debug=saveload"};
        Debug::configure(Debug::parseArguments(debug).configuration);
        run(content, std::filesystem::path(argv[3]), std::filesystem::path(argv[4]), data, std::filesystem::path(argv[2])); return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
