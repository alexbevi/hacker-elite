// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scheduled_event_fixture.h"
#include "game/game_session.h"
#include "software_market_world_fixture.h"
#include <algorithm>
#include <stdexcept>

namespace HackerElite::Test::GeneratedOffer {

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
        event.date = isStatelessPackEvent(event, "hacker-elite", "offer-expiry") ? cutoff - 1 : *checkpoint.loanInterestNext;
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
                Test::firstScheduledDeadline(*afterCutoff.worldSchedule, WorldEventKind::OfferExpiry) == cutoff - 1 + week,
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
                Test::firstScheduledDeadline(*live.worldSchedule, WorldEventKind::OfferExpiry) == cutoff - 1 + 2 * week,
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

inline void createOfferProfile(const OnboardingProfile &profile, const std::filesystem::path &home) {
    std::filesystem::create_directory(home);
    auto registration = profile;
    registration.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    check(profiles.create(registration).succeeded() && profiles.complete(registration).succeeded(),
            "Cannot create generated offer test profile");
}

inline void prepareSavedOffer(SessionState &checkpoint) {
    checkpoint.generation = 0;
    checkpoint.bootComplete = true;
    checkpoint.speed = 1;
    if (checkpoint.worldSchedule)
        return;

    checkpoint.worldNextUpdate = checkpoint.date - 1;
    checkpoint.loanInterestNext = checkpoint.date + 100000;
    checkpoint.worldSchedule.emplace();
    checkpoint.worldSchedule->missionDueEnabled = false;
    for (const auto kind : {WorldEventKind::MissionGeneration, WorldEventKind::LoanInterest,
                           WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset})
        checkpoint.worldSchedule->insertPack(*checkpoint.loanInterestNext, Test::basePackEvent(worldEventKindName(kind)));
}

inline void verifySavedAdmission(const ContentSet &content, SessionState checkpoint, const std::filesystem::path &home) {
    check(checkpoint.missionBoard && checkpoint.missionBoard->offers.size() == 1,
            "Admission needs one generated offer");
    const auto &offer = checkpoint.missionBoard->offers.front();
    const auto &mission = offer.mission;
    const bool trace = mission.type == 6 && mission.traceHacker && *mission.traceHacker != "PLAYER";
    check((mission.recordChange || mission.financialQuery || trace) && mission.paymentStatus == 0 &&
                offer.minimumRating <= offer.acceptRating && mission.links == std::vector{mission.target} &&
                (trace ? mission.codes.size() == 1 && mission.codes.front().address == mission.target : mission.codes.empty()),
            "Admission needs an unpaid generated offer with its target grants");
    if (trace)
        check(std::ranges::none_of(checkpoint.codes, [&](const auto &code) { return code.address == mission.target; }),
                "The generated trace grant was already present before admission");

    prepareSavedOffer(checkpoint);
    if (!checkpoint.initializedWorld)
        checkpoint.initializedWorld.emplace();
    Test::addUplinkInternalServices(checkpoint);
    checkpoint.playerConvictions = "None";
    std::erase(checkpoint.links, mission.target);
    auto target = std::ranges::find(checkpoint.hosts, mission.target, &SessionHost::address);
    check(target != checkpoint.hosts.end(), "The generated record target is missing");
    target->display = 0;

    std::filesystem::create_directory(home);
    for (const bool contact : {false, true}) {
        auto input = checkpoint;
        input.uplinkRating = contact ? offer.minimumRating : offer.acceptRating;
        const auto branch = home / (contact ? "contact" : "accept");
        createOfferProfile(input.profile, branch);
        const SessionStorage storage(branch);
        storage.save(input, content);

        GameSession game;
        auto opening = prepareSession(storage, content, input.profile, {});
        const auto &restored = *opening.state();
        const auto *restoredTarget = restored.findHost(mission.target);
        const auto *restoredComputer = restored.findComputer(mission.target);
        check(restored.missionBoard == input.missionBoard && restored.uplinkRating == input.uplinkRating &&
                    restoredTarget && restoredTarget->files == target->files && restoredTarget->display == 0 &&
                    restoredComputer && restoredComputer->records == input.findComputer(mission.target)->records &&
                    std::ranges::find(restored.links, mission.target) == restored.links.end(),
                "Reopening changed the saved offer, rank, target record or access");
        if (trace)
            check(std::ranges::none_of(restored.codes, [&](const auto &code) { return code.address == mission.target; }),
                    "Reopening the unassigned trace offer granted its access code");
        if (input.financial)
            check(restored.financial && restored.financial->banks == input.financial->banks &&
                        restored.financial->people == input.financial->people && restored.account == input.account &&
                        (!input.financial->playerAccounts ||
                            restored.financial->playerAccounts == input.financial->playerAccounts),
                    "Reopening changed the financial accounts or an existing settlement");
        game.publish(opening, content);
        authenticateToBoard(game, content, input.profile);
        check(game.missionOfferVisible(mission.id), "The generated offer was hidden at its admission rank");

        const auto &live = *game.state();
        const auto before = live;
        if (!contact || offer.minimumRating < offer.acceptRating) {
            auto admission = game.prepareMissionAdmission(mission.id, content);
            const auto outcome = contact ? MissionAdmissionOutcome::InsufficientRating : MissionAdmissionOutcome::Accepted;
            check(admission.outcome() == outcome && live.sameWorld(before),
                    "Accept used the wrong rank or published before commit");
            game.commitMissionAdmission(admission);
        }

        if (contact) {
            check(live.sameWorld(before), "Refusing Accept changed the generated offer");
            auto conversation = game.prepareMissionContact(mission.id, content);
            check(conversation.outcome() == MissionContactOutcome::Eligible && live.sameWorld(before),
                    "Contact refused the generated offer at its viewing rank");
            game.commitMissionContact(conversation);
            auto agreement = game.prepareMissionContactQuestion(MissionContactQuestion::Agree);
            check(agreement.outcome() == MissionContactOutcome::Agreed && live.sameWorld(before),
                    "The generated offer changed before Contact agreement");
            game.commitMissionContact(agreement);
        }

        auto expected = before;
        expected.missionBoard->offers.clear();
        expected.missions.push_back(mission);
        expected.links.insert(expected.links.begin(), mission.target);
        expected.codes.insert(expected.codes.end(), mission.codes.begin(), mission.codes.end());
        std::ranges::find(expected.hosts, mission.target, &SessionHost::address)->display = 1;
        check(live.sameWorld(expected), "Admission changed the original terms, target records, finances or scheduled continuation");

        auto leave = game.prepareConnection({"127.0.0.1"}, false, content);
        game.commitConnection(leave);
        game.save(storage, content);
        const auto reopened = prepareSession(storage, content, input.profile, {});
        check(reopened.state()->sameWorld(live) && reopened.state()->generation == live.generation,
                "The generated assignment changed on reopen");
    }
}

inline void verifySavedExpiry(const ContentSet &content, SessionState checkpoint,
                              const std::filesystem::path &home) {
    createOfferProfile(checkpoint.profile, home);
    prepareSavedOffer(checkpoint);

    const SessionStorage storage(home);
    storage.save(checkpoint, content);
    GameSession game;
    auto opening = prepareSession(storage, content, checkpoint.profile, {});
    game.publish(opening, content);
    check(game.state()->missionBoard == checkpoint.missionBoard,
            "The generated record offer changed after reopening");
    verifyExpiry(game, content, storage);
}

} // namespace HackerElite::Test::GeneratedOffer
