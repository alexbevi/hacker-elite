// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scheduled_event_fixture.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include <algorithm>
#include <stdexcept>

namespace HackerElite::Test {

inline void verifyGeneratedOfferNpc(const ContentSet &content, const Resources::Reader &reader,
                                    const SessionStorage &storage, const SessionState &checkpoint,
                                    PersonId investigator) {
    const auto require = [](bool condition, const char *message) {
        if (!condition)
            throw std::runtime_error(message);
    };
    require(checkpoint.missionBoard && checkpoint.missionBoard->offers.size() == 1 && checkpoint.worldSchedule &&
                checkpoint.npcWorld && checkpoint.population && checkpoint.companyWorld,
            "NPC uptake requires one generated offer and known actors and schedule");
    constexpr auto dispatch = WorldEventKind::NpcMissionDispatch;
    constexpr auto attempt = WorldEventKind::NpcMissionAttempt;
    const auto offer = checkpoint.missionBoard->offers.front();
    require(!offer.mission.npcPriority && offer.mission.paymentStatus == 0,
            "NPC uptake requires an ordinary generated offer with no advance");
    auto opening = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
    require(opening.state()->sameWorld(checkpoint) && opening.state()->generation == checkpoint.generation,
            "The generated offer changed on NPC reopen");
    GameSession game;
    game.publish(opening, content);
    const auto queue = [investigator](auto &state) -> auto & {
        return *std::ranges::find(state.npcWorld->people, investigator, &SessionNpcPerson::person);
    };
    auto &world = *game.state();
    for (auto &person : world.population->people) person.targetable = person.id == investigator;
    for (auto &company : world.companyWorld->companies) company.mailboxTargetable = false;
    world.findPerson(investigator)->ratings.uplink = 30;
    const auto eligibleDate = offer.date + 7 * 86400;
    const auto deferred = eligibleDate + 1000000;
    auto &schedule = *world.worldSchedule;
    std::erase_if(schedule.events, [](const auto &event) { return Test::matchesScheduledEvent(dispatch)(event); });
    for (auto &event : schedule.events) event.date = deferred;
    std::ranges::sort(schedule.events, {}, &WorldEvent::sequence);
    schedule.insertPack(eligibleDate - 1, Test::basePackEvent(worldEventKindName(dispatch)));
    schedule.insertPack(eligibleDate, Test::basePackEvent(worldEventKindName(dispatch)));
    world.loanInterestNext = deferred;

    const auto reopen = [&] {
        const auto &live = *game.state();
        game.save(storage, content);
        auto saved = prepareSession(storage, content, live.profile, {}, {}, nullptr, reader);
        require(saved.state()->sameWorld(live) && saved.state()->generation == live.generation,
                "The NPC checkpoint changed on reopen");
        game.publish(saved, content);
    };
    const auto tick = [&](std::uint32_t date) {
        auto &live = *game.state();
        live.date = date;
        live.worldNextUpdate = date - 1;
        const auto before = live;
        auto update = game.prepareWorldUpdate();
        require(live.sameWorld(before), "NPC preparation published early");
        game.commitSecurity(update);
    };
    reopen();
    tick(eligibleDate);
    const auto &waiting = *game.state();
    require(waiting.missionBoard->offers == std::vector{offer} && queue(waiting).missions.empty() &&
                Test::firstScheduledDeadline(*waiting.worldSchedule, dispatch) == eligibleDate,
            "NPC dispatch took the generated offer at exactly seven days");
    auto expectedLinks = queue(waiting).links;
    for (const auto &address : offer.mission.links)
        if (std::ranges::find(expectedLinks, address) == expectedLinks.end())
            expectedLinks.insert(expectedLinks.begin(), address);
    tick(eligibleDate + 1);
    const auto &assigned = *game.state();
    const auto &events = assigned.worldSchedule->events;
    const auto pending = std::ranges::find_if(events, isNpcAttemptEvent);
    require(assigned.missionBoard->offers.empty() && queue(assigned).missions == std::vector{offer.mission} &&
                assigned.missionBoard->nextMissionId == checkpoint.missionBoard->nextMissionId &&
                queue(assigned).links == expectedLinks && assigned.missions == checkpoint.missions &&
                assigned.account == checkpoint.account && assigned.financial == checkpoint.financial &&
                pending != events.end() &&
                npcAttemptInvestigator(*pending) == assigned.findPerson(investigator)->name && pending->date > assigned.date,
            "Generated offer uptake lost the assignment or its scheduled investigator");
    const auto attemptDate = pending->date;

    reopen();
    tick(attemptDate);
    const auto &before = *game.state();
    require(queue(before).missions == std::vector{offer.mission} &&
                Test::firstScheduledDeadline(*before.worldSchedule, attempt) == attemptDate,
            "The reopened NPC attempt ran at its exact deadline");
    auto expected = before;
    expected.date = attemptDate + 1;
    expected.worldSchedule->detachDue(expected.date);
    queue(expected).missions.clear();
    tick(expected.date);
    const auto &after = *game.state();
    expected.worldNextUpdate = after.worldNextUpdate;
    require(after.sameWorld(expected), "The NPC attempt did more than consume its generated head");
    reopen();
}

} // namespace HackerElite::Test
