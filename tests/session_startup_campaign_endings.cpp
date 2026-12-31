// SPDX-License-Identifier: GPL-3.0-or-later

#include "scheduled_event_fixture.h"
#include "session_startup_campaign_endings.h"

#include "debug/log.h"
#include "game/company_world.h"
#include "game/computer_activity.h"
#include "game/game_session.h"
#include "game/plot.h"
#include "game/terminal_session.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace HackerElite::Test::StartupCampaign {
namespace fs = std::filesystem;

void isolateComputerActivity(SessionState &state) {
    require(supportsLiveComputerActivity(state), "Live activity fixture lacks the generated gateway");
    state.bootComplete = true;
    // Exercise the computer sweep in isolation from any recipient work left by warm-up.
    state.mail->pending.clear();
    for (const auto &actor : state.actorWorld->order)
        if (auto *inbox = state.findIncomingMail(actor); inbox && *inbox)
            (*inbox)->messages.clear();
    std::uint32_t deadline = state.date + 1000;
    for (auto &event : state.worldSchedule->events) {
        event.date = deadline++;
        if (isLoanInterestEvent(event)) state.loanInterestNext = event.date;
    }
    state.worldNextUpdate = state.date - 1;
}

const WorldEvent &campaignEvent(const SessionState &state, PlotScene plot) {
    const auto &events = state.worldSchedule->events;
    const auto scene = std::ranges::find(events, std::optional{plot}, &WorldEvent::plotScene);
    require(scene != events.end(), "The expected campaign event is unavailable");
    return *scene;
}

std::uint32_t scaledCampaignDraw(SessionRandom &random, std::size_t bound) {
    return static_cast<std::uint32_t>(double(random.draw(0, INT32_MAX)) / 0x1p31 * bound);
}

SessionStorage saveCampaignBranch(const ContentSet &content, SessionState checkpoint, std::string_view name) {
    // The launcher runs in a private fixture directory. A branch owns its own save slots.
    const auto directory = fs::current_path() / name;
    require(fs::create_directory(directory), "Could not create the campaign save branch");
    auto profile = checkpoint.profile;
    profile.stage = OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(directory);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
            "Could not write the campaign profile checkpoint");
    SessionStorage storage(directory);
    checkpoint.generation = 0;
    storage.save(checkpoint, content);
    return storage;
}

void verifySignedOutbreakHandoff(const ContentSet &content, const Resources::Reader &reader,
                                 const SessionState &firstSave) {
    for (const bool overdue : {false, true}) {
        auto fixture = firstSave;
        isolateComputerActivity(fixture);
        const auto due = fixture.date;
        const auto launch = due + 3;
        auto &computers = fixture.companyWorld->computers;
        const auto target = std::ranges::find_if(computers, [](const auto &computer) {
            return computer.running && computer.security.type == 2 && computer.revelationVersion == 0.0f;
        });
        require(target != computers.end(), "Signed outbreak needs one tracked computer");
        const auto address = target->address;
        target->running = false;
        target->revelationVersion = 1.0f;
        target->revelationDate = due;
        fixture.plotInfections = std::vector{address};
        fixture.campaignState.set(baseCampaignOwner, campaignFactionKey, -1);
        fixture.setCampaignProgramVersion("revelation", 1.0f);
        fixture.setCampaignProgramVersion("faith", overdue ? 5.0f : 4.0f);
        const auto backlog = *fixture.worldSchedule;
        fixture.worldSchedule->insertPlotScene(due, {5, 2});

        const auto storage = saveCampaignBranch(content, std::move(fixture),
                                                  overdue ? "overdue-outbreak" : "equal-outbreak");
        auto opening = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opening, content);
        const auto sweep = [&](std::uint32_t date, bool cleanup) -> const SessionState & {
            auto &state = *game.state();
            state.date = date;
            SessionRandom expected(prepareComputerActivity(content, state, state.randomSeed).randomSeed());
            if (cleanup) expected.draw(1, 1);
            auto update = game.prepareLiveWorldUpdate();
            game.commitSecurity(update);
            require(game.state()->randomSeed == expected.state(),
                    "Signed outbreak handoff consumed the wrong number of draws");
            return *game.state();
        };
        const auto reopen = [&] {
            game.save(storage, content);
            auto restored = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
            require(restored.state()->sameWorld(*game.state()), "Signed outbreak changed across reload");
            game.publish(restored, content);
        };

        const auto pendingLaunch = game.state()->worldSchedule;
        const auto &waiting = sweep(due, false);
        require(waiting.worldSchedule == pendingLaunch && waiting.plotInfections == std::vector{address},
                "The launch ran at deadline equality");

        const auto &launched = sweep(launch, overdue);
        const auto repeat = campaignEvent(launched, {5, 5});
        const auto ending = campaignEvent(launched, {5, 6});
        require(launched.plotPhase == PlotScene{5, overdue ? 5u : 2u} &&
                    repeat.date == launch + (overdue ? 60u : 0u) &&
                    repeat.sequence == pendingLaunch->nextSequence + (overdue ? 2u : 0u) &&
                    ending.date == launch + 900 && ending.sequence == pendingLaunch->nextSequence + 1 &&
                    std::ranges::count(launched.missions, std::optional{9u}, &SessionMission::specialMission) == 1 &&
                    launched.worldSchedule->events.size() == backlog.events.size() + 2,
                "Signed launch did not honor the scheduler's second-pass boundary");
        reopen();
        if (!overdue) (void)sweep(launch + 3, true);

        const auto &cleaned = *game.state();
        const auto &events = cleaned.worldSchedule->events;
        require(std::ranges::all_of(backlog.events, [&](const auto &event) {
                    return std::ranges::find(events, event) != events.end();
                }),
                "Signed outbreak changed an unrelated deadline");
        const auto *receiver = cleaned.findComputer(address);
        require(!receiver->running && receiver->revelationVersion == 0.0f && cleaned.plotInfections->empty() &&
                    cleaned.plotPhase == PlotScene{5, 5} &&
                    campaignEvent(cleaned, {5, 5}).date == launch + (overdue ? 60u : 63u) &&
                    campaignEvent(cleaned, {5, 5}).sequence == pendingLaunch->nextSequence + 2 &&
                    campaignEvent(cleaned, {5, 6}) == ending &&
                    std::ranges::count(cleaned.missions, std::optional{9u}, &SessionMission::specialMission) == 1,
                "Signed outbreak lost its cleanup, clamped repeat or launch result");
        reopen();
    }
}

void verifyArcLaunchOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                          const SessionState &firstSave) {
    for (const bool plotFirst : {true, false}) {
        auto fixture = firstSave;
        isolateComputerActivity(fixture);
        fixture.campaignState.set(baseCampaignOwner, campaignFactionKey, -1);
        fixture.setCampaignProgramVersion("revelation", 3.0f);
        fixture.setCampaignProgramVersion("faith", 1.0f);
        const auto due = fixture.date;
        auto &schedule = *fixture.worldSchedule;
        std::erase_if(schedule.events, [&](const auto &event) {
            return std::ranges::find(ordinaryNotificationKinds, fixtureNotificationKind(event)) != ordinaryNotificationKinds.end();
        });
        schedule.missionDueEnabled = true;
        fixture.loanInterestNext = due;
        if (plotFirst) schedule.insertPlotScene(due, {5, 2});
        for (auto kind : ordinaryNotificationKinds) schedule.insertPack(due, Test::basePackEvent(worldEventKindName(kind)));
        if (!plotFirst) schedule.insertPlotScene(due, {5, 2});
        const auto pending = schedule;
        const auto firstSuccessor = schedule.nextSequence;
        const auto storage = saveCampaignBranch(content, std::move(fixture),
                                                plotFirst ? "arc-notifications-first" : "arc-notifications-last");
        auto opening = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opening, content);
        const auto tick = [&](std::uint32_t date) {
            game.state()->date = date;
            game.state()->worldNextUpdate = date - 1;
            auto update = game.prepareWorldUpdate();
            game.commitSecurity(update);
        };
        tick(due);
        require(*game.state()->worldSchedule == pending, "The notification batch ran at deadline equality");
        tick(due + 1);
        const auto &world = *game.state();
        require(world.plotPhase == PlotScene{5, 2} && world.account.balance == firstSave.account.balance - 300 &&
                    world.account.loan == firstSave.account.loan + 50,
                "The batch did not retain the launch, membership debit and loan interest");
        const auto repeat = campaignEvent(world, {5, 5});
        const auto ending = campaignEvent(world, {5, 6});
        require(repeat.date == due + 301 && ending.date == due + 901 &&
                    repeat.sequence >= firstSuccessor && ending.sequence > repeat.sequence &&
                    std::ranges::count(world.missions, std::optional{9u}, &SessionMission::specialMission) == 1,
                "The ARC launch lost its GrandTour handoff or successors");
        for (auto kind : ordinaryNotificationKinds) {
            const auto &events = world.worldSchedule->events;
            const auto successor = std::ranges::find(events, kind, fixtureNotificationKind);
            if (successor == events.end() || successor->date <= world.date ||
                successor->sequence < firstSuccessor || std::ranges::count(events, kind, fixtureNotificationKind) != 1 ||
                (plotFirst ? successor->sequence <= ending.sequence : successor->sequence >= repeat.sequence))
                throw std::runtime_error("Missing or misordered notification successor: " + std::string(worldEventKindName(kind)));
        }
        game.save(storage, content);
        auto reopened = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(world), "The notification batch changed on reopen");
    }
}

void verifyContainmentReportOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                                   const SessionState &recovered) {
    for (const bool plotFirst : {true, false}) {
        auto fixture = recovered;
        const auto containment = campaignEvent(fixture, {5, 3});
        const auto due = containment.date;
        auto &schedule = *fixture.worldSchedule;
        std::erase_if(schedule.events, [&](const auto &event) {
            return event.sequence == containment.sequence ||
                   std::ranges::find(ordinaryNotificationKinds, fixtureNotificationKind(event)) != ordinaryNotificationKinds.end();
        });
        schedule.missionDueEnabled = true;
        fixture.loanInterestNext = due;
        if (plotFirst) schedule.insertPlotScene(due, {5, 3});
        for (auto kind : ordinaryNotificationKinds) schedule.insertPack(due, Test::basePackEvent(worldEventKindName(kind)));
        if (!plotFirst) schedule.insertPlotScene(due, {5, 3});
        const auto pending = schedule;
        const auto firstSuccessor = schedule.nextSequence;
        const auto storage = saveCampaignBranch(content, std::move(fixture),
            plotFirst ? "containment-notifications-first" : "containment-notifications-last");
        auto opening = prepareSession(storage, content, recovered.profile, {}, {}, nullptr, reader);
        require(*opening.state()->worldSchedule == pending, "Containment queue changed on reopen");
        GameSession game;
        game.publish(opening, content);
        const auto tick = [&](std::uint32_t date) {
            game.state()->date = date;
            game.state()->worldNextUpdate = date - 1;
            auto update = game.prepareWorldUpdate();
            game.commitSecurity(update);
        };
        tick(due);
        require(*game.state()->worldSchedule == pending, "Containment batch ran at deadline equality");
        tick(due + 1);
        const auto &world = *game.state();
        const auto &events = world.worldSchedule->events;
        const auto &successor = campaignEvent(world, {6, 1});
        require(world.plotPhase == PlotScene{5, 3} && world.plotVictory == recovered.plotVictory &&
                    world.progress == recovered.progress && world.account.balance == recovered.account.balance - 300 &&
                    std::ranges::none_of(world.missions, [](const auto &mission) { return mission.specialMission == 4; }) &&
                    successor.date >= world.date + 2 * 86400 && successor.date <= world.date + 2 * 86400 + 11 * 3600 &&
                    std::ranges::count(events, std::optional{PlotScene{6, 1}}, &WorldEvent::plotScene) == 1,
                "Containment lost its settled outcome or investigation successor");
        require(std::ranges::count_if(*world.news, [&](const auto &story) {
            const auto *title = std::get_if<SessionText>(&story.headline);
            return story.type == 0 && story.date == world.date && title &&
                   title->key == "hacker-elite:plot.revelation-launch.contained-headline";
        }) == 1, "Containment did not publish one report");
        for (auto kind : ordinaryNotificationKinds) {
            const auto ordinary = std::ranges::find(events, kind, fixtureNotificationKind);
            require(ordinary != events.end() && ordinary->date > world.date && ordinary->sequence >= firstSuccessor &&
                        std::ranges::count(events, kind, fixtureNotificationKind) == 1 &&
                        (plotFirst ? ordinary->sequence > successor.sequence : ordinary->sequence < successor.sequence),
                    "Containment notification successor missing or misordered");
        }
        game.save(storage, content);
        auto reopened = prepareSession(storage, content, recovered.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(world) && reopened.state()->generation == world.generation,
                "Containment batch changed on reopen");
    }
}

void verifyOutbreakStopOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                             const SessionState &partialRecovery) {
    constexpr PlotScene outbreakScene{5, 5};
    constexpr auto stopFlag = "skip-outbreak-tick";
    for (const bool plotFirst : {true, false}) {
        auto fixture = partialRecovery;
        const auto outbreak = campaignEvent(fixture, outbreakScene);
        const auto due = outbreak.date;
        auto &schedule = *fixture.worldSchedule;
        std::erase_if(schedule.events, [&](const auto &event) {
            return event.sequence == outbreak.sequence ||
                   std::ranges::find(ordinaryNotificationKinds, fixtureNotificationKind(event)) != ordinaryNotificationKinds.end();
        });
        schedule.missionDueEnabled = true;
        fixture.loanInterestNext = due;
        if (plotFirst) schedule.insertPlotScene(due, outbreakScene);
        for (auto kind : ordinaryNotificationKinds) schedule.insertPack(due, Test::basePackEvent(worldEventKindName(kind)));
        if (!plotFirst) schedule.insertPlotScene(due, outbreakScene);
        auto control = fixture;
        std::erase_if(control.worldSchedule->events, [outbreakScene](const auto &event) { return event.plotScene() == outbreakScene; });
        const auto run = [&](SessionState state, std::string_view name) {
            const auto expected = *state.worldSchedule;
            const auto storage = saveCampaignBranch(content, std::move(state), name);
            auto opening = prepareSession(storage, content, partialRecovery.profile, {}, {}, nullptr, reader);
            require(*opening.state()->worldSchedule == expected, "Outbreak queue changed on reopen");
            GameSession game;
            game.publish(opening, content);
            const auto tick = [&](std::uint32_t date) {
                game.state()->date = date;
                game.state()->worldNextUpdate = date - 1;
                auto update = game.prepareWorldUpdate();
                game.commitSecurity(update);
            };
            tick(due);
            require(*game.state()->worldSchedule == expected &&
                        game.state()->campaignState.get(baseCampaignOwner, stopFlag) == 1 &&
                        game.state()->plotInfections == partialRecovery.plotInfections,
                    "Outbreak batch ran at deadline equality");
            tick(due + 1);
            const auto &result = *game.state();
            const auto &events = result.worldSchedule->events;
            for (auto kind : ordinaryNotificationKinds) {
                const auto successor = std::ranges::find(events, kind, fixtureNotificationKind);
                require(successor != events.end() && successor->date > result.date &&
                            successor->sequence >= expected.nextSequence &&
                            std::ranges::count(events, kind, fixtureNotificationKind) == 1,
                        "Outbreak batch lost an ordinary successor");
            }
            game.save(storage, content);
            auto reopened = prepareSession(storage, content, partialRecovery.profile, {}, {}, nullptr, reader);
            require(reopened.state()->sameWorld(result) && reopened.state()->generation == result.generation,
                    "Outbreak batch changed on reopen");
            return result;
        };
        const auto actual = run(std::move(fixture), plotFirst ? "outbreak-stop-first" : "outbreak-stop-last");
        auto expected = run(std::move(control), plotFirst ? "outbreak-control-first" : "outbreak-control-last");
        expected.plotPhase = outbreakScene;
        expected.campaignState.set(baseCampaignOwner, stopFlag, 0);
        require(actual.sameWorld(expected), "Stopped outbreak changed the ordinary batch or recovery outcome");
    }
}

void verifyCloseWindowOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                             SessionState checkpoint) {
    constexpr PlotScene close{5, 6}, recurrence{5, 5};
    constexpr std::string_view feeSubject = "hacker-elite:membership-fee.subject";
    constexpr std::string_view raidSubject = "hacker-elite:plot.revelation-deadline.raid";
    const auto deadline = campaignEvent(checkpoint, close).date;
    auto outbreak = campaignEvent(checkpoint, recurrence);
    // Isolate the closure batch from the next outbreak while retaining its saved event.
    outbreak.date = std::max(outbreak.date, deadline + 60);
    const auto faction = checkpoint.campaignState.get(baseCampaignOwner, campaignFactionKey);
    require(faction == -1 || faction == 1, "The closure replay needs an ARC or Arunmor checkpoint");
    const bool arc = faction == -1;
    isolateComputerActivity(checkpoint);
    checkpoint.date = deadline;
    checkpoint.worldNextUpdate = deadline - 1;
    checkpoint.loanInterestNext = deadline;
    checkpoint.worldSchedule->events = {outbreak};
    checkpoint.worldSchedule->pendingPlots.clear();
    checkpoint.worldSchedule->missionDueEnabled = true;

    for (const bool closeFirst : {true, false}) {
        auto branch = checkpoint;
        auto &schedule = *branch.worldSchedule;
        if (closeFirst) schedule.insertPlotScene(deadline, close);
        for (auto kind : ordinaryNotificationKinds) schedule.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
        if (!closeFirst) schedule.insertPlotScene(deadline, close);
        const auto name = std::string(arc ? "arc-close-window" : "arunmor-close-window") +
            (closeFirst ? "-first" : "-last");
        const auto storage = saveCampaignBranch(content, branch, name);
        auto opening = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opening, content);
        auto &world = *game.state();
        auto equal = game.prepareWorldUpdate();
        require(equal.dispatchesWorld(), "The outbreak window equality tick did not reach the scheduler");
        game.commitSecurity(equal);
        require(world.worldSchedule == schedule && world.campaignState == branch.campaignState && !world.obituary,
                "The outbreak window closed at deadline equality");

        world.date = deadline + 1;
        world.worldNextUpdate = deadline;
        const auto before = world;
        auto ordinary = before;
        std::erase_if(ordinary.worldSchedule->events, [&](const auto &event) { return event.plotScene() == close; });
        const auto controlStorage = saveCampaignBranch(content, ordinary, name + "-ordinary-only");
        auto control = prepareSession(controlStorage, content, ordinary.profile, {}, {}, nullptr, reader);
        GameSession controlGame;
        controlGame.publish(control, content);
        auto update = controlGame.prepareWorldUpdate();
        controlGame.commitSecurity(update);
        const auto &ordinaryResult = *controlGame.state();

        auto due = game.prepareWorldUpdate();
        const auto &candidate = due.state();
        require(world.sameWorld(before) && candidate.plotPhase == close &&
                    candidate.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) == 1 &&
                    candidate.campaignState.get(baseCampaignOwner, "skip-outbreak-tick") == 1 &&
                    candidate.plotVictory == before.plotVictory && candidate.missions == ordinaryResult.missions &&
                    candidate.progress == ordinaryResult.progress && candidate.account == ordinaryResult.account &&
                    candidate.randomSeed == ordinaryResult.randomSeed && candidate.worldSchedule == ordinaryResult.worldSchedule &&
                    campaignEvent(candidate, recurrence) == outbreak,
                "The outbreak closure prepublished state, dropped ordinary effects or lost the next outbreak");
        const auto &events = candidate.worldSchedule->events;
        for (auto kind : ordinaryNotificationKinds) {
            const auto event = std::ranges::find(events, kind, fixtureNotificationKind);
            if (event == events.end() || std::ranges::count(events, kind, fixtureNotificationKind) != 1 ||
                event->date <= candidate.date || event->sequence < schedule.nextSequence)
                throw std::runtime_error("The outbreak closure lost the ordinary successor for " +
                                         std::string(worldEventKindName(kind)));
        }
        const auto notice = [&](std::string_view subject) {
            return std::ranges::find_if(candidate.messages, [&](const auto &message) {
                return message.id >= before.mail->nextMessageId && message.date == candidate.date &&
                    message.subject.key == subject;
            });
        };
        const auto fee = notice(feeSubject);
        require(fee != candidate.messages.end() && ordinaryResult.account.balance != before.account.balance,
                "The closure fixture needs an observable ordinary membership fee");
        if (arc) {
            const auto balanceAtClosure = closeFirst ? before.account.balance : ordinaryResult.account.balance;
            require(candidate.obituary && candidate.obituary->reason.key == "hacker-elite:plot.revelation-deadline.arc-defeat" &&
                        candidate.obituary->money == balanceAtClosure && candidate.speed == 0 &&
                        notice(raidSubject) == candidate.messages.end(),
                    "The ARC defeat report did not capture the balance at its callback");
            bool needsSave = false;
            try {
                game.commitSecurity(due);
            } catch (const std::logic_error &) {
                needsSave = true;
            }
            require(needsSave && world.sameWorld(before), "The ARC closure bypassed its terminal save");
            (void)game.completeTerminal(due, storage, content);
            const auto saved = storage.load(world.profile, content);
            auto terminal = prepareTerminalSession(storage, content, world.profile);
            require(saved && saved->state.sameWorld(world) && terminal &&
                        terminal->obituary() == world.obituary && terminal->generation() == world.generation,
                    "Reopening the ARC terminal save lost the defeat or ordinary effects");
            terminal->verifyCurrent(content);
        } else {
            const auto raid = notice(raidSubject);
            require(!candidate.obituary && candidate.speed == before.speed && raid != candidate.messages.end() &&
                        (closeFirst ? raid->id < fee->id : fee->id < raid->id),
                    "The Arunmor raid notice did not retain its order relative to the ordinary fee");
            game.commitSecurity(due);
            game.save(storage, content);
            auto reopened = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
            require(reopened.state()->sameWorld(world), "Reopening the Arunmor raid lost recovery or ordinary effects");
        }
    }
}

void verifyGrandTourVictoryOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                                 SessionState checkpoint) {
    constexpr PlotScene victory{5, 7}, defeat{5, 6}, recurrence{5, 5};
    constexpr auto objective = std::optional{9u};
    const auto deadline = campaignEvent(checkpoint, victory).date;
    const auto laterDefeat = campaignEvent(checkpoint, defeat);
    const auto laterOutbreak = campaignEvent(checkpoint, recurrence);
    const auto assignment = std::ranges::find(checkpoint.missions, objective, &SessionMission::specialMission);
    require(checkpoint.campaignState.get(baseCampaignOwner, campaignFactionKey) == -1 && assignment != checkpoint.missions.end() &&
                !checkpoint.progress->completedObjectives.contains(*objective) && revelationReleased(content, checkpoint) &&
                laterDefeat.date > deadline + 1 && laterOutbreak.date > deadline + 1,
            "The GrandTour victory replay needs the earned release and its original pending deadlines");
    const auto mission = *assignment;
    isolateComputerActivity(checkpoint);
    checkpoint.date = deadline;
    checkpoint.worldNextUpdate = deadline - 1;
    checkpoint.loanInterestNext = deadline;
    checkpoint.worldSchedule->events = {laterDefeat, laterOutbreak};
    std::ranges::sort(checkpoint.worldSchedule->events, {}, [](const auto &event) {
        return std::pair{event.date, event.sequence};
    });
    checkpoint.worldSchedule->pendingPlots.clear();
    checkpoint.worldSchedule->missionDueEnabled = true;

    for (const bool victoryFirst : {true, false}) {
        auto branch = checkpoint;
        auto &schedule = *branch.worldSchedule;
        if (victoryFirst) schedule.insertPlotScene(deadline, victory);
        for (auto kind : ordinaryNotificationKinds) schedule.insertPack(deadline, Test::basePackEvent(worldEventKindName(kind)));
        if (!victoryFirst) schedule.insertPlotScene(deadline, victory);
        const auto name = std::string(victoryFirst ? "grandtour-victory-first" : "grandtour-victory-last");
        const auto storage = saveCampaignBranch(content, branch, name);
        auto opening = prepareSession(storage, content, branch.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opening, content);
        auto &world = *game.state();
        auto equal = game.prepareWorldUpdate();
        require(equal.dispatchesWorld(), "The GrandTour victory equality tick did not reach the scheduler");
        game.commitSecurity(equal);
        require(world.worldSchedule == schedule && world.missions == branch.missions &&
                    world.account == branch.account && !world.obituary && !world.plotVictory,
                "GrandTour victory or ordinary notifications dispatched at equality");

        world.date = deadline + 1;
        world.worldNextUpdate = deadline;
        const auto before = world;
        auto ordinary = before;
        std::erase_if(ordinary.worldSchedule->events, [&](const auto &event) { return event.plotScene() == victory; });
        const auto controlStorage = saveCampaignBranch(content, ordinary, name + "-ordinary-only");
        auto control = prepareSession(controlStorage, content, ordinary.profile, {}, {}, nullptr, reader);
        GameSession controlGame;
        controlGame.publish(control, content);
        auto update = controlGame.prepareWorldUpdate();
        controlGame.commitSecurity(update);
        const auto &ordinaryResult = *controlGame.state();
        require(ordinaryResult.account.balance < before.account.balance &&
                    ordinaryResult.mail->uplinkScore == before.mail->uplinkScore &&
                    ordinaryResult.mail->neuromancerScore == before.mail->neuromancerScore,
                "The GrandTour victory replay needs a fee and no ordinary score change");

        auto terminalChange = game.prepareWorldUpdate();
        const auto &candidate = terminalChange.state();
        require(world.sameWorld(before), "The tied GrandTour victory published before its terminal save");
        auto remaining = ordinaryResult.missions;
        std::erase(remaining, mission);
        auto awards = ordinaryResult.progress->completedObjectives;
        awards.insert(*objective);
        const auto snapshotBalance = (victoryFirst ? before.account.balance : ordinaryResult.account.balance) + mission.payment;
        require(candidate.plotPhase == victory && candidate.obituary && candidate.speed == 0 &&
                    candidate.obituary->reason.key == "hacker-elite:plot.revelation-victory.ending" &&
                    candidate.obituary->date == candidate.date && candidate.obituary->money == snapshotBalance &&
                    candidate.plotVictory && candidate.plotVictory->code && candidate.plotVictory->code->starts_with("ARC") &&
                    candidate.missions == remaining && candidate.progress->completedObjectives == awards &&
                    candidate.account.balance == ordinaryResult.account.balance + mission.payment &&
                    candidate.mail->uplinkScore == before.mail->uplinkScore + static_cast<int>(mission.difficulty) &&
                    candidate.mail->neuromancerScore == before.mail->neuromancerScore - static_cast<int>(mission.difficulty),
                "The tied GrandTour victory lost its single award or callback-time terminal balance");
        const auto &receipts = candidate.account.logs.entries();
        require(receipts.size() == ordinaryResult.account.logs.size() + 1 &&
                    std::ranges::count_if(receipts, [&](const auto &entry) {
                        const auto *log = entry.original ? std::get_if<SessionAccountLog>(&*entry.original) : nullptr;
                        return log && log->date == candidate.date &&
                            log->description.key == "hacker-elite:plot.revelation-victory.receipt";
                    }) == 1,
                "The tied GrandTour victory did not retain exactly one dated award receipt");
        const auto &events = candidate.worldSchedule->events;
        require(campaignEvent(candidate, recurrence) == laterOutbreak && campaignEvent(candidate, defeat) == laterDefeat &&
                    std::ranges::none_of(events, [&](const auto &event) { return event.plotScene() == victory; }),
                "The GrandTour terminal candidate changed the later campaign deadlines");
        for (auto kind : ordinaryNotificationKinds) {
            const auto event = std::ranges::find(events, kind, fixtureNotificationKind);
            if (event == events.end() || std::ranges::count(events, kind, fixtureNotificationKind) != 1 ||
                event->date <= candidate.date || event->sequence < schedule.nextSequence)
                throw std::runtime_error("The GrandTour victory lost the ordinary successor for " +
                                         std::string(worldEventKindName(kind)));
        }
        (void)game.completeTerminal(terminalChange, storage, content);
        const auto saved = storage.load(world.profile, content);
        auto terminal = prepareTerminalSession(storage, content, world.profile);
        require(saved && saved->state.sameWorld(world) && terminal &&
                    terminal->obituary() == world.obituary && terminal->generation() == world.generation,
                "Reopening lost the tied GrandTour victory or ordinary effects");
        terminal->verifyCurrent(content);
    }
}

void verifyGeneratedArcEndingTie(const ContentSet &content, const Resources::Reader &reader,
                                 const SessionState &firstSave) {
    auto fixture = firstSave;
    isolateComputerActivity(fixture);
    fixture.campaignState.set(baseCampaignOwner, campaignFactionKey, -1);
    fixture.setCampaignProgramVersion("revelation", 3.0f);
    fixture.setCampaignProgramVersion("faith", 1.0f);
    const auto launchDate = fixture.date;
    const auto firstGrant = fixture.mail->nextMessageId;
    fixture.worldSchedule->insertPlotScene(launchDate - 1, {5, 2});

    const auto storage = saveCampaignBranch(content, std::move(fixture), "generated-arc-ending-tie");
    auto opening = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    auto &live = *game.state();
    const auto tick = [&](std::uint32_t date) {
        live.date = date;
        live.worldNextUpdate = date - 1;
        auto update = game.prepareWorldUpdate();
        game.commitSecurity(update);
    };

    tick(launchDate);
    const auto defeat = campaignEvent(live, {5, 6});
    require(defeat.date == launchDate + 900 &&
                std::ranges::count(live.missions, std::optional{9u}, &SessionMission::specialMission) == 1,
            "The ARC launch did not issue GrandTour and its defeat deadline");
    const auto payload = std::ranges::find_if(live.messages, [&](const auto &message) {
        return message.id >= firstGrant && message.attachment &&
               message.attachment->title == "Revelation" && message.attachment->version == 3.0f;
    });
    require(payload != live.messages.end(), "The ARC launch did not issue the Revelation executable");
    const auto program = *payload->attachment;

    // Dispatch the two earlier outbreaks before staging the nineteenth and twentieth hosts.
    require(campaignEvent(live, {5, 5}).date == launchDate + 300, "The ARC launch lost its first outbreak");
    tick(launchDate + 301);
    require(campaignEvent(live, {5, 5}).date == launchDate + 601, "The first outbreak lost its successor");
    tick(launchDate + 602);
    const auto nextOutbreak = campaignEvent(live, {5, 5});
    require(nextOutbreak.date == launchDate + 902 && campaignEvent(live, {5, 6}) == defeat &&
                (!live.plotInfections || live.plotInfections->empty()),
            "Earlier outbreaks changed the independent defeat deadline or infected a host");

    live.date = defeat.date - 10;
    auto &tracked = live.plotInfections.emplace();
    std::string target;
    for (auto &computer : live.companyWorld->computers) {
        if (!computer.running || computer.security.type != 2 || computer.revelationVersion != 0.0f)
            continue;
        if (tracked.size() == 19) {
            target = computer.address;
            break;
        }
        computer.revelationVersion = program.version;
        computer.revelationDate = live.date;
        tracked.push_back(computer.address);
    }
    require(!target.empty(), "The tie fixture needs 19 tracked hosts and one clean target");
    const auto result = runPlotProgram(content, live, target, program, {});
    const auto victory = campaignEvent(live, {5, 7});
    require(result.ran && result.launchAttempted && tracked.size() == 20 && tracked.back() == target &&
                revelationReleased(content, live) && victory.date == defeat.date && victory.sequence > defeat.sequence,
            "The issued program did not add the twentieth host and queue victory behind the tied defeat");

    auto &events = live.worldSchedule->events;
    std::erase_if(events, [](const auto &event) {
        return isStatelessPackEvent(event, "hacker-elite", "membership-fee");
    });
    live.worldSchedule->insertPack(defeat.date, Test::basePackEvent("membership-fee"));

    game.save(storage, content);
    auto reopened = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(live), "The generated tie or infection changed on reopen");
    game.publish(reopened, content);
    auto &world = *game.state();
    auto expectedQueue = *world.worldSchedule;
    world.date = defeat.date;
    world.worldNextUpdate = world.date - 1;
    auto equal = game.prepareWorldUpdate();
    game.commitSecurity(equal);
    require(!world.obituary && world.worldSchedule == expectedQueue, "An ending ran at deadline equality");

    ++world.date;
    world.worldNextUpdate = world.date - 1;
    const auto balance = world.account.balance;
    const auto firstEndingMessage = world.mail->nextMessageId;
    const auto awards = world.progress->legacySpecialMask();
    const auto uplinkScore = world.mail->uplinkScore;
    const auto neuromancerScore = world.mail->neuromancerScore;
    require(uplinkScore >= 2 - 20 && uplinkScore <= INT32_MAX - 20 && neuromancerScore >= INT32_MIN + 20,
            "The tie fixture ratings cannot represent the native award");
    Debug::configure({3, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::World)});
    auto ending = game.prepareWorldUpdate();
    Debug::configure({});
    auto snapshot = world;
    storage.save(snapshot, content);
    const auto autosaved = storage.load(world.profile, content);
    require(autosaved && autosaved->state.generation == snapshot.generation && !autosaved->state.obituary,
            "The in-flight autosave did not select the playable snapshot");
    bool stale = false;
    try {
        (void)game.completeTerminal(ending, storage, content);
    } catch (const SessionStorageError &error) {
        if (error.code() != SessionStorageCode::Stale) throw;
        stale = true;
    }
    const auto afterFailure = storage.load(world.profile, content);
    require(stale && world.sameWorld(snapshot) && world.generation + 1 == snapshot.generation &&
                afterFailure && afterFailure->record == autosaved->record,
            "A stale terminal publication changed the live world or selected save");
    game.acknowledgeAutosave(snapshot.generation);
    (void)game.completeTerminal(ending, storage, content);
    (void)expectedQueue.detachDue(world.date);
    expectedQueue.insertPack(defeat.date + 30 * 86400, Test::basePackEvent("membership-fee"));
    require(world.obituary && world.obituary->reason.key == "hacker-elite:plot.revelation-victory.ending" &&
                world.plotPhase == PlotScene{5, 7} && world.speed == 0 &&
                world.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) == 1 &&
                world.plotVictory && world.plotVictory->code && world.plotVictory->code->starts_with("ARC") &&
                world.obituary->specialMissions == (awards | 1 << 9) && world.account.balance == balance + 50000 - 300 &&
                std::ranges::none_of(world.missions, [](const auto &mission) { return mission.specialMission == 9; }) &&
                world.worldSchedule == expectedQueue && campaignEvent(world, {5, 5}) == nextOutbreak,
            "The tied endings lost the final victory, single award or remaining outbreak");
    require(world.mail->uplinkScore == uplinkScore + 20 && world.mail->neuromancerScore == neuromancerScore - 20,
            "The tied endings changed the GrandTour score award");
    require(std::ranges::count_if(world.messages, [&](const auto &message) {
                return message.id >= firstEndingMessage && message.date == world.date &&
                       message.subject.key == "hacker-elite:membership-fee.subject";
            }) == 1, "The tied membership fee did not retain its receipt");
    require(world.obituary->money == balance + 50000 &&
                world.obituary->uplink == static_cast<std::int32_t>(world.uplinkRating) &&
                world.obituary->neuromancer == static_cast<std::int32_t>(world.neuromancerRating) &&
                world.obituary->date == world.date,
            "The terminal report did not capture the world at the victory callback");
    const auto saved = storage.load(world.profile, content);
    require(saved && saved->state.sameWorld(world), "The generated tie's terminal report changed on reopen");
    auto terminal = prepareTerminalSession(storage, content, world.profile);
    require(terminal && terminal->obituary() == world.obituary && terminal->generation() == snapshot.generation + 1 &&
                world.generation == terminal->generation(),
            "The terminal opening did not select the next generation");
    terminal->verifyCurrent(content);
}

void verifyCounterAttackLaunchRelease(const ContentSet &content, const Resources::Reader &reader,
                                      const SessionState &firstSave) {
    const CompanyWorldSource source{[&] { return loadSessionMask(content, reader, firstSave.profile.gateway.defcon); },
                                    [&](std::string_view key) { return reader.read(key); }};
    auto fixture = prepareFileServer(content, firstSave, "Arunmor", source).state;
    isolateComputerActivity(fixture);
    const auto due = fixture.date;
    constexpr float version = 5.0f;
    const auto target = std::ranges::find(fixture.companyWorld->computers, "Arunmor Internal Services Machine",
                                          &SessionComputer::name);
    require(target != fixture.companyWorld->computers.end() && target->running && target->security.type == 2 &&
                target->revelationVersion == 0.0f, "CounterAttack release needs a clean target for the launch");
    const auto destination = target->address;
    for (auto &host : fixture.hosts) host.targetable = host.address == destination;

    require(!fixture.plotInfections || fixture.plotInfections->empty(), "The release fixture already has tracked hosts");
    std::vector<std::string> tracked;
    for (auto &computer : fixture.companyWorld->computers) {
        if (computer.address == destination || !computer.running || computer.security.type != 2 ||
            computer.revelationVersion != 0.0f)
            continue;
        computer.running = false;
        computer.revelationVersion = version;
        computer.revelationDate = due;
        tracked.push_back(computer.address);
        if (tracked.size() == 19) break;
    }
    require(tracked.size() == 19, "The release fixture needs 19 tracked hosts");
    fixture.plotInfections = tracked;
    fixture.plotInfectionAttempts = 1;
    fixture.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);
    fixture.setCampaignProgramVersion("revelation", version);
    fixture.setCampaignProgramVersion("faith", 1.0f);
    fixture.worldSchedule->insertPlotScene(due, {5, 2});
    auto expectedQueue = *fixture.worldSchedule;

    const auto storage = saveCampaignBranch(content, std::move(fixture), "counterattack-launch-release");
    auto opening = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    const auto sweep = [&] {
        auto update = game.prepareLiveWorldUpdate();
        game.commitSecurity(update);
    };
    sweep();
    require(game.state()->worldSchedule == expectedQueue && game.state()->plotInfections == tracked,
            "CounterAttack launched at deadline equality");

    const auto launch = due + 3;
    game.state()->date = launch;
    const auto &launchInput = *game.state();
    SessionRandom expectedDraws(prepareComputerActivity(content, launchInput, launchInput.randomSeed).randomSeed());
    for (int i = 0; i < 4; ++i) (void)scaledCampaignDraw(expectedDraws, 26);
    for (int i = 0; i < 4; ++i) (void)expectedDraws.draw(1, 1);

    (void)expectedQueue.detachDue(launch);
    expectedQueue.insertPlotScene(launch + 10, {5, 7});
    expectedQueue.insertPlotScene(launch - 60, {5, 5});
    expectedQueue.insertPlotScene(launch + 600, {5, 6});
    (void)expectedQueue.detachDue(launch);
    expectedQueue.insertPlotScene(launch + 60, {5, 5});
    sweep();
    const auto &launched = *game.state();
    const auto *receiver = launched.findComputer(destination);
    tracked.push_back(destination);
    require(launched.plotPhase == PlotScene{5, 5} && launched.plotInfections == tracked &&
                receiver && receiver->running && receiver->revelationVersion == version &&
                receiver->revelationDate == launch && launched.plotInfectionAttempts == 1 &&
                launched.randomSeed == expectedDraws.state() && revelationReleased(content, launched) &&
                launched.worldSchedule == expectedQueue,
            "The launch or its overdue outbreak lost the release, infections, draws or queued deadlines");
    require(std::ranges::count(launched.missions, std::optional{4u}, &SessionMission::specialMission) == 1 &&
                std::ranges::count(launched.missions, std::optional{9u}, &SessionMission::specialMission) == 0,
            "The release replaced CounterAttack or issued a GrandTour assignment");

    game.save(storage, content);
    auto saved = prepareSession(storage, content, firstSave.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(launched), "The launch and its release deadline changed on reopen");
    game.publish(saved, content);

    auto &world = *game.state();
    world.date = launch + 10;
    world.worldNextUpdate = world.date - 1;
    sweep();
    require(!world.obituary && world.worldSchedule == expectedQueue,
            "The release ended the campaign at deadline equality");

    ++world.date;
    world.worldNextUpdate = world.date - 1;
    const auto pending = world;
    auto ending = game.prepareLiveWorldUpdate();
    (void)game.completeTerminal(ending, storage, content);
    (void)expectedQueue.detachDue(world.date);
    require(world.plotPhase == PlotScene{5, 7} && world.obituary &&
                world.obituary->reason.key == "hacker-elite:plot.revelation-victory.ending" &&
                world.plotVictory && world.plotVictory->code && world.plotVictory->code->starts_with("ARC") &&
                world.missions == pending.missions && world.account == pending.account &&
                world.progress == pending.progress && world.mail->uplinkScore == pending.mail->uplinkScore &&
                world.mail->neuromancerScore == pending.mail->neuromancerScore && world.worldSchedule == expectedQueue,
            "The release failed to freeze the ending or settled an unassigned objective");
    const auto finished = storage.load(world.profile, content);
    require(finished && finished->state.sameWorld(world), "The terminal release report changed on reopen");
}

} // namespace HackerElite::Test::StartupCampaign
