// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scheduled_event_fixture.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include <algorithm>
#include <stdexcept>

namespace HackerElite::Test {

inline void verifyGeneratedOfferExpiry(const ContentSet &content, const Resources::Reader &reader,
                                       const SessionStorage &storage, const SessionState &checkpoint) {
    const auto require = [](bool condition, const char *message) {
        if (!condition)
            throw std::runtime_error(message);
    };
    require(checkpoint.missionBoard && checkpoint.missionBoard->offers.size() == 1 && checkpoint.worldSchedule,
            "The expiry fixture requires one generated offer and its schedule");
    constexpr auto expiry = WorldEventKind::OfferExpiry;
    constexpr std::uint32_t day = 86400;
    auto opening = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
    require(opening.state()->sameWorld(checkpoint) && opening.state()->generation == checkpoint.generation,
            "The generated offer changed on expiry reopen");
    GameSession game;
    game.publish(opening, content);
    auto &live = *game.state();
    auto &board = *live.missionBoard;
    const auto offer = board.offers.front();
    auto first = offer;
    first.date -= 60;
    first.mission.id = static_cast<std::uint32_t>(board.nextMissionId++);
    board.offers.insert(board.offers.begin(), first);
    const auto nextId = board.nextMissionId;

    const auto cutoff = offer.date + 30 * day;
    const auto deferred = cutoff + 100 * day;
    auto &schedule = *live.worldSchedule;
    std::erase_if(schedule.events, Test::matchesScheduledEvent(expiry));
    for (auto &event : schedule.events) event.date = deferred;
    std::ranges::sort(schedule.events, {}, &WorldEvent::sequence);
    schedule.insertPack(cutoff - 1, Test::basePackEvent(worldEventKindName(expiry)));
    schedule.insertPack(cutoff, Test::basePackEvent(worldEventKindName(expiry)));
    live.loanInterestNext = deferred;

    auto connection = game.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
    game.commitConnection(connection);
    auto authentication = game.prepareAuthentication(live.profile.registration.name, live.profile.registration.password);
    require(authentication.has_value(), "Cannot authenticate to the offer expiry board");
    game.commitAuthentication(*authentication);

    live.date = cutoff;
    live.worldNextUpdate = cutoff - 1;
    auto equal = game.prepareWorldUpdate();
    game.commitSecurity(equal);
    require(live.missionBoard->offers == std::vector{first, offer} &&
                Test::firstScheduledDeadline(*live.worldSchedule, expiry) == cutoff,
            "Offer expiry retired the offer at exactly 30 days");

    live.date = cutoff + 1;
    live.worldNextUpdate = cutoff;
    const auto before = live;
    auto admission = game.prepareMissionAdmission(offer.mission.id, content);
    require(admission.outcome() == MissionAdmissionOutcome::Accepted && live.sameWorld(before),
            "Preparing Accept failed or published before expiry");
    auto removal = game.prepareWorldUpdate();
    require(live.sameWorld(before), "Preparing offer expiry changed the board");
    game.commitSecurity(removal);
    require(live.missionBoard->offers == std::vector{first} && live.missionBoard->nextMissionId == nextId &&
                live.missions == before.missions && live.npcWorld == before.npcWorld &&
                live.account == before.account && live.financial == before.financial &&
                live.companyWorld == before.companyWorld && live.hosts == before.hosts &&
                live.randomSeed == before.randomSeed &&
                Test::firstScheduledDeadline(*live.worldSchedule, expiry) == cutoff - 1 + 7 * day &&
                game.permitsRemote(RemoteOperation::ListMissions),
            "Offer expiry changed the target, retained board entry, queues, finances, RNG or board access");

    const auto retired = live;
    bool stale = false;
    try { game.commitMissionAdmission(admission); }
    catch (const std::logic_error &) { stale = true; }
    bool missing = false;
    try { (void)game.prepareMissionAdmission(offer.mission.id, content); }
    catch (const std::invalid_argument &) { missing = true; }
    require(stale && missing && live.sameWorld(retired),
            "A stale Accept changed the board after offer expiry");
    auto leave = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(leave);
    game.save(storage, content);
    auto saved = prepareSession(storage, content, live.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(live) && saved.state()->generation == live.generation,
            "Reopening lost the offer expiry or its successor");
}

} // namespace HackerElite::Test
