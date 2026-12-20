// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/game_session.h"
#include "software_market_world_fixture.h"
#include <algorithm>
#include <stdexcept>

namespace HackerElite::Test::GeneratedRecordOffer {

inline void check(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

inline void authenticateToBoard(GameSession &game, const ContentSet &content, const OnboardingProfile &profile) {
    auto connection = game.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
    game.commitConnection(connection);
    auto login = game.prepareAuthentication(profile.registration.name, profile.registration.password);
    check(login.has_value(), "Cannot authenticate to the restored offer board");
    game.commitAuthentication(*login);
}

inline void verifyExpiry(GameSession &game, const ContentSet &content, const SessionStorage &storage) {
    constexpr std::uint32_t day = 86400;
    constexpr std::uint32_t week = 7 * day;
    auto &checkpoint = *game.state();
    checkpoint.initializedWorld.emplace();
    Test::addUplinkInternalServices(checkpoint);
    const auto profile = checkpoint.profile;

    check(checkpoint.missionBoard && checkpoint.missionBoard->offers.size() == 1 &&
              checkpoint.worldSchedule,
          "Expiry fixture requires one generated offer and a world schedule");
    auto &board = *checkpoint.missionBoard;
    const auto offer = board.offers.front();
    auto first = offer;
    first.mission.id = static_cast<std::uint32_t>(board.nextMissionId++);
    // The first row is exempt from expiry. Preserve the generated offer's date and put it second.
    board.offers.insert(board.offers.begin(), first);
    const auto cutoff = offer.date + 30 * day;
    checkpoint.uplinkRating = offer.acceptRating;
    checkpoint.date = cutoff;
    checkpoint.worldNextUpdate = cutoff - 1;
    checkpoint.loanInterestNext = cutoff + 2 * week;
    for (auto &event : checkpoint.worldSchedule->events)
        event.date = event.kind == WorldEventKind::OfferExpiry ? cutoff - 1 : *checkpoint.loanInterestNext;
    std::ranges::sort(checkpoint.worldSchedule->events, {}, [](const WorldEvent &event) {
        return std::pair{event.date, event.sequence};
    });
    game.save(storage, content);

    GameSession atCutoff;
    auto opening = prepareSession(storage, content, profile, {});
    atCutoff.publish(opening, content);
    auto sweep = atCutoff.prepareLiveWorldUpdate();
    atCutoff.commitSecurity(sweep);
    auto &afterCutoff = *atCutoff.state();
    check(afterCutoff.missionBoard->offers == std::vector{first, offer} &&
                afterCutoff.worldSchedule->firstDeadline(WorldEventKind::OfferExpiry) == cutoff - 1 + week,
            "The exact 30-day cutoff removed the generated offer or changed the expiry cadence");
    afterCutoff.date = cutoff + week;
    afterCutoff.worldNextUpdate = afterCutoff.date - 1;
    atCutoff.save(storage, content);

    GameSession later;
    auto next = prepareSession(storage, content, profile, {});
    later.publish(next, content);
    authenticateToBoard(later, content, profile);
    const auto &live = *later.state();
    const auto before = live;
    auto accept = later.prepareMissionAdmission(offer.mission.id, content);
    check(accept.outcome() == MissionAdmissionOutcome::Accepted && live.sameWorld(before),
            "The generated offer should remain admissible until the scheduled sweep");
    auto expiry = later.prepareLiveWorldUpdate();
    later.commitSecurity(expiry);
    check(live.missionBoard->offers == std::vector{first} &&
                live.missionBoard->nextMissionId == before.missionBoard->nextMissionId &&
                live.missions == before.missions && live.account == before.account &&
                live.companyWorld == before.companyWorld && live.randomSeed == before.randomSeed &&
                live.worldSchedule->firstDeadline(WorldEventKind::OfferExpiry) == cutoff - 1 + 2 * week,
            "The weekly sweep removed the wrong offer or changed unrelated state");
    const auto expired = live;
    bool stale = false;
    try {
        later.commitMissionAdmission(accept);
    } catch (const std::logic_error &) {
        stale = true;
    }
    check(stale && live.sameWorld(expired), "A prepared Accept revived the expired offer");

    auto leave = later.prepareConnection({"127.0.0.1"}, false, content);
    later.commitConnection(leave);
    later.save(storage, content);
    const auto reopened = prepareSession(storage, content, profile, {});
    check(reopened.state()->sameWorld(live) && reopened.state()->generation == live.generation,
            "The expired offer or its next sweep changed on reopen");
}

inline void verifySavedExpiry(const ContentSet &content, SessionState checkpoint,
                              const std::filesystem::path &home) {
    std::filesystem::create_directory(home);
    auto registration = checkpoint.profile;
    registration.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    check(profiles.create(registration).succeeded() && profiles.complete(registration).succeeded(),
            "Cannot create generated record offer expiry profile");

    checkpoint.generation = 0;
    checkpoint.bootComplete = true;
    checkpoint.speed = 1;
    checkpoint.worldNextUpdate = checkpoint.date - 1;
    checkpoint.loanInterestNext = checkpoint.date + 100000;
    checkpoint.worldSchedule.emplace();
    checkpoint.worldSchedule->missionDueEnabled = false;
    for (const auto kind : {WorldEventKind::MissionGeneration, WorldEventKind::LoanInterest,
                           WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset})
        checkpoint.worldSchedule->insert(kind, *checkpoint.loanInterestNext);

    const SessionStorage storage(home);
    storage.save(checkpoint, content);
    GameSession game;
    auto opening = prepareSession(storage, content, checkpoint.profile, {});
    game.publish(opening, content);
    check(game.state()->missionBoard == checkpoint.missionBoard,
            "The generated record offer changed after reopening");
    verifyExpiry(game, content, storage);
}

} // namespace HackerElite::Test::GeneratedRecordOffer
