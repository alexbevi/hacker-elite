// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "game/mission_generation.h"
#include "game/access_codes.h"
#include "game/company_world.h"
#include "content/sha256.h"
#include "resources/detail.h"
#include "debug/log.h"
#include "game/game_date.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "game/session_security.h"
#include "profiles/onboarding_identity.h"
#include "financial_world_fixture.h"
#include "generated_offer_expiry_fixture.h"
#include "generated_offer_npc_fixture.h"
#include "software_market_world_fixture.h"
#include "mission_generation_world_fixture.h"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <map>
#include <source_location>
#include <tuple>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected generation rejection at line " + std::to_string(at.line()));
}
SessionState world(const ContentSet &content, const OnboardingProfile &profile) {
    return Test::missionGenerationWorld(content, profile);
}
CompanyWorldSource generationSource() {
    return {[]{return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)};},
        [](std::string_view key)->std::vector<std::uint8_t>{
            require(key=="data/wordlist.txt","Unexpected generation resource");
            constexpr std::string_view words="alpha beta gamma\n";return {words.begin(),words.end()};}};
}
SessionState initialOffers(const ContentSet &content,const SessionState &state,ScriptCancellation token={}) {
    const auto source=generationSource();return prepareInitialMissionOffers(content,state,std::move(token),&source);
}
Json locations(const SessionState &state) {
    auto result=Json::array();for(const auto &host:state.hosts)result.push_back({host.location.x,host.location.y});return result;
}
Json summary(const SessionState &state, const ContentSet &content) {
    Json offers = Json::array(), banks = Json::array();
    for (const auto &offer : state.missionBoard->offers) {
        const auto &m = offer.mission;
        require(m.contactTerms && (m.data=="ALL" || (!m.contactTerms->targetInformation && !m.contactTerms->securityInformation)),
                "Generated offer omitted its selected Contact facts");
        offers.push_back({{"id", m.id}, {"type", m.type}, {"target", m.target}, {"title", m.data}, {"contact", m.contact},
            {"payment", m.payment}, {"maximum", m.contactTerms->maximumPayment}, {"difficulty", m.difficulty}, {"minimum", offer.minimumRating},
            {"accept", offer.acceptRating}, {"date", offer.date},
            {"description", formatSessionText(content, "en", m.description)}});
        if(m.data=="ALL") {
            if(m.type==1) require(m.allFileTheft&&state.findComputer(m.allFileTheft->delivery)->layout==ComputerLayout::FileServer,
                "Generated ALL offer lost its captured destination layout");
            else {
                require(m.type==2&&m.allDeletionCategory&&!m.allFileTheft&&m.codes.empty()&&m.links==std::vector<std::string>{m.target},
                    "Generated ALL deletion lost its source-only objective");
                offers.back()["category"]=*m.allDeletionCategory;
            }
            continue;
        }
        require(formatSessionText(content, "en", m.details).find(m.data) != std::string::npos,
                "Assigned details lost generated filename");
        const auto &source = *state.findHost(m.target)->files;
        const auto file = std::ranges::find_if(source.entries(), [&](const auto &f) { return f && f->data.title == m.data; });
        require(file != source.entries().end(), "Generated objective lost its source Data");
        const auto details = formatSessionText(content, "en", m.details);
        const auto level = (*file)->data.encrypted;
        require((details.find("\nThe file will be encrypted.\n") != std::string::npos) == (m.type == 1 && level > 0 && level <= 4) &&
                    (details.find("\nThe file will be heavily encrypted.\n") != std::string::npos) == (m.type == 1 && level > 4),
                "Native encrypted/heavily-encrypted brief selection differs");
        require(formatSessionText(content, "en", offer.publicDetails).find(std::to_string(m.payment)) != std::string::npos,
                "Public terms lost generated payment");
    }
    for (const auto &computer : state.companyWorld->computers) if (computer.security.type == 2) {
        const auto &bank = *state.findHost(computer.address)->files;
        Json files = Json::array();
        for (std::size_t i = 0; i < bank.entries().size(); ++i) {
            const auto *file = bank.at(static_cast<std::int32_t>(i));
            if (!file) { files.push_back(nullptr); continue; }
            require(file->data.type == 1 &&
                        file->data.compressed == 0 && file->data.version == 1 && file->data.softwareType == 0,
                    "Generated Data metadata differs");
            files.push_back({{"id", file->id}, {"title", file->data.title}, {"size", file->data.size},
                {"encrypted", file->data.encrypted},
                {"start", bank.memoryIndex(static_cast<std::int32_t>(i))}});
        }
        banks.push_back({{"address", computer.address}, {"capacity", bank.memory().size()}, {"files", files}});
    }
    return {{"seed", std::get<std::uint32_t>(state.randomSeed.value())}, {"next", state.missionBoard->nextMissionId},
        {"offers", offers}, {"banks", banks}};
}
void clockSchedule(const ContentSet &content, const SessionState &initial,
                   const ContentSet &decline, const ContentSet &guard) {
    const auto seeded = prepareWorldSchedule(content, initial, true);
    require(isStatelessPackEvent(seeded.worldSchedule->events.front(), "hacker-elite", "mission-generation") &&
                seeded.worldSchedule->events.front().kind == WorldEventKind::Pack &&
                seeded.worldSchedule->events.front().date == initial.date && seeded.randomSeed == initial.randomSeed,
            "New-world generation did not use selected opening phase");
    auto pending = seeded;
    std::erase_if(pending.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration));
    require(prepareWorldSchedule(decline, pending, false).sameWorld(pending),
            "A replacement could not decline a missing generation event or changed its world");
    require(prepareWorldSchedule(guard, seeded, false).sameWorld(seeded),
            "Opening evaluated eligibility for saved generation or changed its queue");
    auto older = initial;
    older.worldSchedule.emplace();
    older.worldSchedule->insertPack(*older.loanInterestNext, Test::basePackEvent("loan-interest"));
    const auto upgraded = prepareWorldSchedule(content, older, false);
    const auto generation = std::ranges::find_if(upgraded.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration));
    require(generation != upgraded.worldSchedule->events.end() && generation->date == initial.date + 43200 &&
                upgraded.loanInterestNext == older.loanInterestNext && upgraded.missionBoard == older.missionBoard &&
                upgraded.randomSeed == older.randomSeed,
            "Adding missing generation changed a known interest phase, board or RNG");
    struct Case { int offset; unsigned speed, seconds; bool shifted, forced; };
    for (const auto test : {Case{100, 2, 102, true, true}, Case{303, 2, 303, false, false},
                            Case{-5, 2, 1, false, true}, Case{0, 1, 1, false, false}}) {
        auto state = initial;
        const auto start = state.date;
        const auto deadline = static_cast<std::uint32_t>(start + test.offset);
        state.worldSchedule.emplace();
        state.worldSchedule->insertPack(deadline, Test::basePackEvent("loan-interest"));
        state.worldSchedule->insertPack(deadline + 1000, Test::basePackEvent("mission-generation"));
        state.loanInterestNext = deadline;
        state.worldNextUpdate = start + 500;
        state.speed = test.speed;
        SessionClock clock(content);
        clock.update(state, test.speed == 1 ? 1001 : 151);
        require(state.date == start + test.seconds && state.loanInterestNext == deadline + test.shifted &&
                    state.worldSchedule->events.front().date == deadline + test.shifted &&
                    state.worldNextUpdate == (test.forced ? state.date - 1 : start + 500),
                "Native next-event clamp/head mutation/force differs");
        state.validate(content);
    }
    auto state = initial;
    const auto start = state.date;
    state.worldSchedule.emplace();
    state.worldSchedule->insertPack(start + 10, Test::basePackEvent("mission-generation"));
    state.worldSchedule->insertPack(start + 10, Test::basePackEvent("loan-interest"));
    state.loanInterestNext = start + 10;
    state.speed = 4;
    SessionClock clock(content);
    clock.update(state, 150);
    require(state.date == start, "Fast equality stepped an event-aware clock");
    clock.update(state, 151);
    require(state.date == start + 12 && state.worldSchedule->events[0].date == start + 11 &&
                state.worldSchedule->events[1].date == start + 10,
            "Clock copied or resorted the mutated native head");
    const auto bytes = encodeSessionRecord(state, content);
    require(encodeSessionRecord(decodeSessionRecord(bytes, state.profile, content), content) == bytes,
            "Shifted equal-date event order did not roundtrip");
    auto queue = *state.worldSchedule;
    require(queue.detachDue(start + 11).empty(), "Dispatcher skipped a non-due prefix head");
    const auto due = queue.detachDue(start + 12);
    require(due.size() == 2 && isStatelessPackEvent(due[0], "hacker-elite", "mission-generation") &&
                isLoanInterestEvent(due[1]), "Equal-date insertion order changed");
    state.speed = 0;
    const auto paused = encodeSessionRecord(state, content);
    clock.update(state, 1000000);
    require(encodeSessionRecord(state, content) == paused, "Pause changed an event deadline or cursor");
}
void scheduled(const IcuData &data, const fs::path &base, const fs::path &root) {
    for (const auto name : {"recurring", "live-error", "cadence-error", "live-facts-error"}) {
        const auto content = ContentSet::load({base, root / name}, &data);
        const auto home = root / (std::string(name) + "-profiles");
        fs::create_directory(home);
        OnboardingProfile profile{{"Agent", "generation-private-key"}, {3, true},
            OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)};
        OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create scheduled profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        SessionStorage storage(home);
        auto opening = prepareSession(storage, content, profile, [&](ScriptCancellation) {
            auto state = world(content, profile); state.generation = 0; return state;
        });
        GameSession session;
        session.publish(opening, content);
        auto &state = *session.state();
        state.bootComplete = true;
        const auto first = state.date;
        state.worldSchedule.emplace();
        // Keep this isolated recurrence unchanged across restored openings.
        state.worldSchedule->missionDueEnabled = false;
        state.worldSchedule->insertPack(first, Test::basePackEvent("mission-generation"));
        state.worldSchedule->insertPack(first, Test::basePackEvent("loan-interest"));
        state.worldSchedule->insertPack(first + 5 * 2592000, Test::basePackEvent("offer-expiry"));
        state.worldSchedule->insertPack(first + 6 * 2592000, Test::basePackEvent("security-reset"));
        state.loanInterestNext = first;
        state.date += 100;
        state.worldNextUpdate = state.date - 1;
        const auto &mission = state.missions.front();
        const auto claim = formatSessionText(content, "en", mission.description);
        state.mail->pending.push_back({state.mail->nextQueueId++, first, "PLAYER", mission.contact,
            {mission.contact, "Reply", claim, FileData{"Uplink test data", 1, 6}, {{mission.id, claim}}}});
        const auto before = encodeSessionRecord(state, content);
        if (std::string_view(name) != "recurring") {
            rejects([&] { (void)session.prepareWorldUpdate(); });
            require(encodeSessionRecord(state, content) == before, "Failed live generation published earlier mail/interest/files");
            rejects([&] { (void)session.prepareWorldUpdate(); });
            require(encodeSessionRecord(state, content) == before, "Failed live provider retried or fell back");
            continue;
        }
        const auto *borrowed = &*state.findHost("10.20.30.43")->files;
        auto pending = session.prepareWorldUpdate();
        require(encodeSessionRecord(state, content) == before && pending.state().missionBoard->offers.size() == 2 &&
                    pending.state().account.loan == 3050 && pending.state().missions.empty() &&
                    pending.state().messages.size() == 4 && pending.completedMissions() == 1,
                "Shared dispatch lost mail-first order, interest, two-pass bound or candidate isolation");
        for (const auto &offer : pending.state().missionBoard->offers)
            require(offer.date == state.date && offer.mission.payment == 779,
                    "Live offer ignored current creation date or mail-updated rank");
        const auto &events = pending.state().worldSchedule->events;
        require(events.size() == 4 && events[0] == WorldEvent{.kind = WorldEventKind::Pack, .date = first + 20, .sequence = 7,
                    .pack = PackEvent{"hacker-elite", "mission-generation", "", true}} &&
                    events[1] == WorldEvent{.kind = WorldEventKind::Pack, .date = first + 2592000, .sequence = 6,
                    .pack = PackEvent{"hacker-elite", "loan-interest", "", true}},
                "Separate rule catch-up loops changed interleaved event insertion order");
        session.commitSecurity(pending);
        require(&*state.findHost("10.20.30.43")->files == borrowed && borrowed->entries().size() == 2,
                "World publication replaced a borrowed target bank");
        const auto savedDate = state.date;
        state.date = state.worldNextUpdate + 1;
        auto stale = session.prepareWorldUpdate();
        ++state.worldSchedule->nextSequence;
        const auto changed = encodeSessionRecord(state, content);
        rejects([&] { session.commitSecurity(stale); });
        require(encodeSessionRecord(state, content) == changed, "Stale queue candidate overwrote live changes");
        state.date = savedDate;
        state.worldSchedule->insertPack(first + 7 * 2592000, Test::basePackEvent("recent-hack-check"));
        storage.save(state, content);
        const auto saved = encodeSessionRecord(state, content);
        const auto changedProvider = ContentSet::load({base, root / "cadence-error"}, &data);
        auto retained = prepareSession(storage, changedProvider, profile, {});
        require(encodeSessionRecord(*retained.state(), changedProvider) == saved,
                "Provider change reseeded known deadlines or reran initial jobs");
        auto reopened = prepareSession(storage, content, profile, {});
        session.publish(reopened, content);
        require(encodeSessionRecord(*session.state(), content) == saved, "Reload reseeded or replayed the queue/board");
        session.state()->date = session.state()->worldNextUpdate + 1;
        auto next = session.prepareWorldUpdate();
        require(next.state().missionBoard->offers.size() == 4 && next.state().account.loan == 3050 &&
                    next.state().messages.size() == 4 && next.state().worldSchedule->events[0].date == first + 40,
                "Saved recurring rule stopped, duplicated mail or caught up without a bound");
        session.commitSecurity(next);
    }
}
void replayGenerationHandlers(const IcuData &data, const ContentSet &content, const fs::path &base, const fs::path &root,
                              const SessionStorage &storage, SessionState &fixture) {
    using enum WorldEventKind;
    auto tied = fixture;
    const auto due = tied.date;
    tied.date = due + 1;
    tied.worldNextUpdate = due;
    tied.loanInterestNext = due;
    for (auto &event : tied.worldSchedule->events) {
        if (isLoanInterestEvent(event) || isStatelessPackEvent(event, "hacker-elite", "offer-expiry")) event.date = due;
    }
    std::ranges::sort(tied.worldSchedule->events, {}, [](const auto &event) {
        return std::pair{event.date, event.sequence};
    });
    storage.save(tied, content);
    const auto checkpoint = storage.load(tied.profile, content);
    require(checkpoint.has_value(), "Saved generation tie is missing");
    const auto replay = [&](const ContentSet &selected, bool rejectUpdate = false) {
        auto opening = prepareSession(storage, selected, tied.profile, {});
        GameSession session;
        session.publish(opening, selected);
        auto &live = *session.state();
        live.bootComplete = true;
        if (rejectUpdate) {
            const auto before = encodeSessionRecord(live, selected);
            rejects([&] { (void)session.prepareWorldUpdate(); });
            require(encodeSessionRecord(live, selected) == before, "Rejected generation handler published RNG or effects");
        } else {
            auto pending = session.prepareWorldUpdate();
            session.commitSecurity(pending);
        }
        const auto saved = storage.load(tied.profile, content);
        require(saved && saved->record == checkpoint->record, "Replaying the generation tie wrote the checkpoint");
        return live;
    };
    const auto reference = replay(content);
    require(reference.randomSeed != tied.randomSeed && reference.missionBoard == tied.missionBoard &&
                reference.loanInterestNext == due + 30 * 86400,
            "The saved tie lost the no-offer attempt or interest successor");
    for (const auto *handler : {"generation-handler-legacy", "generation-handler-named-only"}) {
        const auto legacy = ContentSet::load({base, root / handler}, &data);
        require(replay(legacy).sameWorld(reference), "A legacy generation handler diverged on the saved tie");
    }
    const auto defer = ContentSet::load({base, root / "generation-handler-defer"}, &data);
    auto expected = reference;
    expected.randomSeed = tied.randomSeed;
    auto successor = std::ranges::find_if(expected.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration));
    require(successor != expected.worldSchedule->events.end() && successor->date == due + 43200,
            "Expected generation successor missing from the tie");
    successor->date += 45;
    require(replay(defer).sameWorld(expected), "Deferring generation changed tied expiry or interest");
    for (const auto handler : {"generation-handler-error", "generation-handler-incomplete",
                               "generation-handler-invalid-binding"})
        (void)replay(ContentSet::load({base, root / handler}, &data), true);
    fixture.generation = tied.generation;
}

void scheduledNoOffer(const IcuData &data, const fs::path &base, const fs::path &root) {
    struct Case {
        std::string_view name;
        std::uint32_t seed, rank;
    };
    for (const auto &[name, seed, rank] : {Case{"default", 2, 1}, Case{"custom", 54, 1},
                                         Case{"missing-cohort", 8, 9}}) {
        const bool custom = name == "custom";
        const bool missingCohort = name == "missing-cohort";
        std::vector packs{base};
        if (custom) packs.push_back(root / "no-offer");
        const auto content = ContentSet::load(packs, &data);
        const auto home = root / (std::string(name) + "-no-offer-profiles");
        fs::create_directory(home);
        OnboardingProfile profile{{"Agent", "generation-private-key"}, {3, true},
            OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)};
        OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create no-offer profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const SessionStorage storage(home);
        auto fixture = world(content, profile);
        fixture.generation = 0;
        fixture.randomSeed = seed;
        fixture.uplinkRating = rank;
        const auto start = fixture.date;
        const auto later = start + 1000000;
        fixture.worldSchedule = WorldSchedule{};
        fixture.worldSchedule->missionDueEnabled = false;
        fixture.worldSchedule->insertPack(start, Test::basePackEvent("mission-generation"));
        for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset,
                                WorldEventKind::RecentHackCheck})
            fixture.worldSchedule->insertPack(later, Test::basePackEvent(worldEventKindName(kind)));
        fixture.loanInterestNext = later;
        if (name == "default") replayGenerationHandlers(data, content, base, root, storage, fixture);
        storage.save(fixture, content);

        GameSession session;
        auto opening = prepareSession(storage, content, profile, {});
        session.publish(opening, content);
        auto deadline = start;
        const auto cadence = custom ? 10u : 43200u;
        auto seeds = Json::array();
        for (unsigned i = 0; i < 2; ++i) {
            auto &state = *session.state();
            if (missingCohort)
                require(!state.population && !state.actorWorld && !state.npcWorld,
                        "The saved no-offer fixture unexpectedly acquired actor history");
            state.bootComplete = true;
            state.date = deadline;
            state.worldNextUpdate = deadline - 1;
            const auto queue = *state.worldSchedule;
            const auto beforeDraws = state.randomSeed;
            auto equality = session.prepareWorldUpdate();
            session.commitSecurity(equality);
            require(state.worldSchedule == queue && state.randomSeed == beforeDraws, "Generation ran at deadline equality");

            state.date = deadline + 1;
            state.worldNextUpdate = deadline;
            const auto before = encodeSessionRecord(state, content);
            auto expected = state;
            auto pending = session.prepareWorldUpdate();
            expected.worldNextUpdate = pending.state().worldNextUpdate;
            expected.randomSeed = pending.state().randomSeed;
            expected.worldSchedule->events.erase(expected.worldSchedule->events.begin());
            deadline += cadence;
            expected.worldSchedule->insertPack(deadline, Test::basePackEvent("mission-generation"));
            require(encodeSessionRecord(state, content) == before && pending.state().sameWorld(expected),
                    "No-offer candidate changed world data or scheduled more than one successor");
            if (i == 0) {
                auto duplicate = session.prepareWorldUpdate();
                require(duplicate.state().sameWorld(expected),
                        "Preparing the same no-offer deadline again changed the candidate");
                session.commitSecurity(pending);
                rejects([&] { session.commitSecurity(duplicate); });
            } else {
                session.commitSecurity(pending);
            }
            require(state.sameWorld(expected), "No-offer publication changed or duplicated the candidate RNG or deadline");
            seeds.push_back(std::get<std::uint32_t>(state.randomSeed.value()));
            if (i == 0) {
                storage.save(state, content);
                auto restored = prepareSession(storage, content, profile, {});
                require(restored.state()->randomSeed == state.randomSeed && restored.state()->worldSchedule == state.worldSchedule &&
                            restored.state()->missionBoard == state.missionBoard && restored.state()->hosts == state.hosts,
                        "Restore replayed or lost a no-offer result");
                session.publish(restored, content);
            }
        }
        if (name == "default") {
            // Match the two single-tick seeds checked by the Python oracle.
            const auto expectedSeed = seeds.back().get<std::uint32_t>();
            const auto backlogHome = root / "overdue-no-offer-profiles";
            fs::create_directory(backlogHome);
            auto backlogProfile = profile;
            backlogProfile.stage = OnboardingProfile::Stage::GatewaySelected;
            const OnboardingProfiles backlogProfiles(backlogHome);
            require(backlogProfiles.create(backlogProfile).succeeded() &&
                        backlogProfiles.complete(backlogProfile).succeeded(),
                    "Cannot create the overdue no-offer profile");
            const SessionStorage backlogStorage(backlogHome);
            auto backlog = fixture;
            backlog.generation = 0;
            backlog.bootComplete = true;
            backlog.date = start + 2 * cadence + 1;
            backlog.worldNextUpdate = start - 1;
            backlogStorage.save(backlog, content);
            auto reopened = prepareSession(backlogStorage, content, profile, {});
            session.publish(reopened, content);
            auto expectedQueue = *session.state()->worldSchedule;
            expectedQueue.events.erase(expectedQueue.events.begin());
            ++expectedQueue.nextSequence;
            expectedQueue.insertPack(start + 2 * cadence, Test::basePackEvent("mission-generation"));
            auto pending = session.prepareWorldUpdate();
            require(pending.state().randomSeed == expectedSeed && pending.state().missionBoard->offers.empty() &&
                        pending.state().worldSchedule == expectedQueue,
                    "Overdue no-offer dispatch did not stop after two attempts");
            session.commitSecurity(pending);
            session.save(backlogStorage, content);
            auto restored = prepareSession(backlogStorage, content, profile, {});
            require(restored.state()->sameWorld(*session.state()) &&
                        restored.state()->worldSchedule == expectedQueue,
                    "Restore lost or replayed the overdue third generation event");
        }
        std::cout << Json{{"no_offer", name}, {"input", seed},
                          {"date", start}, {"seeds", std::move(seeds)}} << '\n';
    }
}
void pairedGeneration(const ContentSet &content, SessionState initial, const fs::path &home) {
    const SessionStorage storage(home);
    const auto profile = initial.profile;
    const auto due = initial.date;
    initial.generation = 0;
    initial.randomSeed = 6;
    initial.bootComplete = true;
    initial.worldNextUpdate = due - 1;
    initial.worldSchedule = WorldSchedule{};
    initial.worldSchedule->missionDueEnabled = false;
    initial.worldSchedule->insertPack(due, Test::basePackEvent("mission-generation"));
    initial.worldSchedule->insertPack(due, Test::basePackEvent("mission-generation"));
    const auto backlogDate = due + 1000000;
    for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset,
                            WorldEventKind::RecentHackCheck})
        initial.worldSchedule->insertPack(backlogDate, Test::basePackEvent(worldEventKindName(kind)));
    initial.loanInterestNext = backlogDate;
    auto legacy = initial;
    for (auto &event : legacy.worldSchedule->events) {
        if (!isStatelessPackEvent(event, "hacker-elite", "mission-generation")) continue;
        event.kind = WorldEventKind::MissionGeneration;
        event.pack.reset();
    }
    storage.save(legacy, content);

    GameSession session;
    auto opening = prepareSession(storage, content, profile, {});
    session.publish(opening, content);
    auto &state = *session.state();
    auto equality = session.prepareWorldUpdate();
    session.commitSecurity(equality);
    require(state.worldSchedule == initial.worldSchedule && state.randomSeed == initial.randomSeed &&
                state.missionBoard == initial.missionBoard,
            "Opening or equality ran one of the paired generation events");

    state.date = due + 1;
    state.worldNextUpdate = due;
    auto expectedQueue = *initial.worldSchedule;
    for (std::size_t i = 0; i < 2; ++i) {
        expectedQueue.events[i].date = due + 43200;
        expectedQueue.events[i].sequence = expectedQueue.nextSequence++;
    }
    const auto before = encodeSessionRecord(state, content);
    auto pending = session.prepareWorldUpdate();
    require(encodeSessionRecord(state, content) == before && pending.state().worldSchedule == expectedQueue &&
                pending.state().missionBoard->offers.size() == 1,
            "Paired generation lost an offer or successor during preparation");
    session.commitSecurity(pending);
    session.save(storage, content);
    auto reopened = prepareSession(storage, content, profile, {});
    require(reopened.state()->sameWorld(state) && reopened.state()->worldSchedule == expectedQueue,
            "Paired generation changed its saved board, RNG or deadlines on reopen");
    std::cout << Json{{"paired_generation", true}, {"input", std::get<std::uint32_t>(initial.randomSeed.value())}, {"date", state.date},
                      {"result", summary(*reopened.state(), content)}} << '\n';

    state.worldSchedule = initial.worldSchedule;
    state.worldSchedule->nextSequence = UINT64_MAX - 1;
    state.randomSeed = initial.randomSeed;
    state.missionBoard = initial.missionBoard;
    state.worldNextUpdate = due;
    const auto beforeFailure = encodeSessionRecord(state, content);
    rejects([&] { (void)session.prepareWorldUpdate(); });
    require(encodeSessionRecord(state, content) == beforeFailure,
            "Failed paired generation changed the live queue, RNG or board");

    initial.generation = state.generation;
    initial.randomSeed = SessionRandom::fromLinuxSeed(9).state();
    initial.worldSchedule->events.erase(initial.worldSchedule->events.begin() + 1);
    auto linuxQueue = *initial.worldSchedule;
    linuxQueue.events.erase(linuxQueue.events.begin());
    linuxQueue.insertPack(due + 43200, Test::basePackEvent("mission-generation"));
    storage.save(initial, content);
    auto linuxOpening = prepareSession(storage, content, profile, {});
    session.publish(linuxOpening, content);
    auto &linuxState = *session.state();
    linuxState.date = due + 1;
    linuxState.worldNextUpdate = due;
    auto checkpoint = linuxState;
    storage.save(checkpoint, content);
    auto restored = prepareSession(storage, content, profile, {});
    require(restored.state()->sameWorld(linuxState), "Reopening changed the due queue, world or Linux random stream");

    GameSession resumed;
    resumed.publish(restored, content);
    auto uninterrupted = session.prepareLiveWorldUpdate();
    auto replay = resumed.prepareLiveWorldUpdate();
    require(replay.state().sameWorld(uninterrupted.state()), "Linux generation prepared different effects after reopen");
    require(replay.state().missionBoard->offers.size() == 1 && replay.state().worldSchedule == linuxQueue &&
                replay.state().randomSeed != checkpoint.randomSeed,
            "Linux generation did not publish an offer, advance RNG and schedule its successor");
    session.commitSecurity(uninterrupted);
    resumed.commitSecurity(replay);
    require(resumed.state()->sameWorld(linuxState), "Linux generation published a different world after reopen");
}

auto savedFiles(const fs::path &root) {
    std::map<fs::path,std::pair<std::vector<std::uint8_t>,fs::file_time_type>> files;
    for(const auto &entry:fs::directory_iterator(root))if(entry.is_regular_file())
        files.emplace(entry.path().filename(),std::pair(Detail::readFile(entry.path(),maxSessionRecordBytes),entry.last_write_time()));
    return files;
}
void scheduledTargetWithBypasses(const ContentSet &content, const SessionState &initial, const fs::path &home) {
    struct Case {
        std::uint32_t seed, kind;
        std::string_view target;
    };
    constexpr std::array titles{"Proxy_Bypass", "Firewall_Bypass"};
    for (const auto &entry : {Case{54, 2, "10.20.30.43"}, Case{10, 1, Test::companyInternal}}) {
        auto fixture = initial;
        fixture.generation = 0;
        fixture.randomSeed = entry.seed;
        fixture.gateway.upgrades.push_back("HUD_ConnectionAnalysis");
        for (const auto title : titles)
            require(fixture.gateway.files.insert({title, 2, 1, 0, 0, 5.0f, 5}).has_value(),
                    "Cannot stock the gateway with bypass software");
        for (auto &computer : fixture.companyWorld->computers) {
            if (computer.security.type != 2) continue;
            computer.running = computer.address == entry.target;
            if (computer.running) computer.security.systems = {{1, 1, true, false}, {2, 1, true, false}};
        }
        const auto start = fixture.date;
        const auto later = start + 1000000;
        fixture.worldSchedule.emplace();
        fixture.worldSchedule->missionDueEnabled = false;
        fixture.worldSchedule->insertPack(start, Test::basePackEvent("mission-generation"));
        for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset,
                                WorldEventKind::RecentHackCheck})
            fixture.worldSchedule->insertPack(later, Test::basePackEvent(worldEventKindName(kind)));
        fixture.loanInterestNext = later;

        const auto caseHome = home / std::to_string(entry.seed);
        fs::create_directories(caseHome);
        const OnboardingProfiles profiles(caseHome);
        auto profile = fixture.profile;
        profile.stage = OnboardingProfile::Stage::GatewaySelected;
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create bypass profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const SessionStorage storage(caseHome);
        storage.save(fixture, content);
        auto opening = prepareSession(storage, content, profile, {});
        GameSession session;
        session.publish(opening, content);
        auto &state = *session.state();
        state.bootComplete = true;
        const std::string target(entry.target);
        auto route = session.prepareConnection({"127.0.0.1", target}, true, content);
        require(route.connected(), "The scheduled target was unreachable");
        session.commitConnection(route);
        state.date = start + 1;
        state.worldNextUpdate = start;
        const auto checkProtected = [&] {
            auto tick = session.prepareWorldUpdate();
            require(tick.state().missionBoard->offers.empty() && tick.state().findHost(target)->files->entries().empty(),
                    "Generation selected a target with a running Proxy or Firewall");
        };
        checkProtected();
        const auto bypass = [&](std::string_view title, std::size_t slot) {
            const auto handle = session.runInstalledSoftware(title, 5, content, "en");
            require(handle.has_value(), "Could not launch the bypass");
            session.tasks()->select(*handle);
            require(session.targetSecurityBypass(*handle, target, slot) && session.securityBypass(*handle)->effective,
                    "Could not activate the bypass");
        };
        const auto first = entry.kind == 2 ? 0u : 1u;
        bypass(titles[first], first);
        checkProtected();
        bypass(titles[1 - first], 1 - first);
        auto tick = session.prepareWorldUpdate();
        require(state.missionBoard->offers.empty(), "The offer was published during preparation");
        const auto &offers = tick.state().missionBoard->offers;
        require(offers.size() == 1 && offers.front().mission.type == entry.kind && offers.front().mission.target == target,
                "Generation rejected the eligible target with live bypasses");
        session.commitSecurity(tick);
        require(state.missionBoard->offers.size() == 1 && state.findHost(target)->files->entries().size() == 1,
                "The scheduled offer or its Data was not published");
        require(std::ranges::all_of(state.findComputer(target)->security.systems,
                    [](const auto &system) { return system.enabled && !system.bypassed; }),
                "Generation changed persistent security facts");
    }
}

void generationAtSecurityReset(const ContentSet &content, const SessionState &initial, const fs::path &root) {
    constexpr auto target = "10.20.30.43";
    auto fixture = initial;
    fixture.generation = 0;
    fixture.randomSeed = 314;
    fixture.gateway.upgrades.push_back("HUD_ConnectionAnalysis");
    require(fixture.gateway.files.insert({"Proxy_Bypass", 2, 1, 0, 0, 5.0f, 5}).has_value(),
            "Cannot stock the gateway with Proxy Bypass");
    auto &computer = *std::ranges::find(fixture.companyWorld->computers, target, &SessionComputer::address);
    computer.security.action = 0;
    computer.security.systems = {{1, 1, true, false}, {2, 1, false, false}};

    Resources resources;
    resources.load(root / "reset-resources", ResourceVariant::MacOS);
    for (const bool resetFirst : {false, true}) {
        auto input = fixture;
        const auto start = input.date;
        const auto later = start + 1000000;
        input.worldSchedule.emplace();
        input.worldSchedule->missionDueEnabled = false;
        constexpr auto reset = WorldEventKind::SecurityReset;
        constexpr auto generate = WorldEventKind::MissionGeneration;
        input.worldSchedule->insertPack(start, Test::basePackEvent(worldEventKindName(resetFirst ? reset : generate)));
        input.worldSchedule->insertPack(start, Test::basePackEvent(worldEventKindName(resetFirst ? generate : reset)));
        for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::OfferExpiry, WorldEventKind::RecentHackCheck})
            input.worldSchedule->insertPack(later, Test::basePackEvent(worldEventKindName(kind)));
        input.loanInterestNext = later;

        const auto home = root / (resetFirst ? "reset-before-generation" : "generation-before-reset");
        fs::create_directory(home);
        auto profile = input.profile;
        profile.stage = OnboardingProfile::Stage::GatewaySelected;
        const OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create reset profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const SessionStorage storage(home);
        storage.save(input, content);
        auto saved = prepareSession(storage, content, profile, {}, {}, nullptr, resources.reader());
        GameSession session;
        session.publish(saved, content);
        auto &state = *session.state();
        state.bootComplete = true;
        auto route = session.prepareConnection({"127.0.0.1", target}, true, content);
        require(route.connected(), "Cannot connect to the scheduled reset target");
        session.commitConnection(route);
        const auto proxy = session.runInstalledSoftware("Proxy_Bypass", 5, content, "en");
        require(proxy.has_value(), "Cannot launch the reset fixture's Proxy Bypass");
        session.tasks()->select(*proxy);
        require(session.targetSecurityBypass(*proxy, target, 0) && session.securityBypass(*proxy)->effective,
                "Cannot bypass the reset fixture's Proxy");

        state.worldNextUpdate = start - 1;
        auto equality = session.prepareWorldUpdate();
        session.commitSecurity(equality);
        require(!state.findComputer(target)->security.systems[1].enabled && state.missionBoard->offers.empty() &&
                    state.worldSchedule->events == input.worldSchedule->events,
                "A tied event ran at its deadline");

        state.date = start + 1;
        state.worldNextUpdate = start;
        auto pending = session.prepareWorldUpdate();
        require(!state.findComputer(target)->security.systems[1].enabled && state.missionBoard->offers.empty(),
                "Tied events published before commit");
        session.commitSecurity(pending);

        require(state.findComputer(target)->security.systems[1].enabled && session.securityBypass(*proxy)->effective,
                "The reset did not enable the Firewall and preserve the live Proxy bypass");
        require(Test::firstScheduledDeadline(*state.worldSchedule, reset) == start + 28800 &&
                    Test::firstScheduledDeadline(*state.worldSchedule, generate) == start + 43200,
                "A tied callback lost its recurring deadline");
        const auto &offers = state.missionBoard->offers;
        const auto &files = state.findHost(target)->files->entries();
        if (resetFirst) {
            // The post-reset draw hits the protected computer once, then the employer's own server.
            require(offers.empty() && files.empty() && state.randomSeed == 540124068u,
                    "Generation ignored the earlier reset or drew past a same-owner decline");
        } else {
            require(offers.size() == 1 && offers.front().mission.type == 2 &&
                        offers.front().mission.target == target && files.size() == 1,
                    "Generation missed the open target before its Firewall was enabled");
        }
    }
}

std::uint32_t scaled(SessionRandom &rng, std::uint32_t bound) {
    return (std::uint64_t(rng.draw(0, INT32_MAX)) * bound) >> 31;
}

void verifySingleFileAdmission(const ContentSet &content, const SessionState &checkpoint, const fs::path &savedHome) {
    const auto &offer = checkpoint.missionBoard->offers.front();
    const auto &mission = offer.mission;
    require((mission.type == 1 || mission.type == 2) && mission.data != "ALL" && mission.paymentStatus == 0 &&
                mission.links == std::vector{mission.target} && mission.codes.empty(),
            "The single-file admission fixture needs an unpaid, source-only offer");

    for (const bool contact : {false, true}) {
        auto home = savedHome;
        home += contact ? "-contact" : "-accept";
        fs::copy(savedHome, home, fs::copy_options::recursive);
        const SessionStorage storage(home);
        auto input = checkpoint;
        input.uplinkRating = contact ? offer.minimumRating : offer.acceptRating;
        input.playerConvictions = "None";
        std::erase(input.links, mission.target);
        std::ranges::find(input.hosts, mission.target, &SessionHost::address)->display = 0;
        storage.save(input, content);

        GameSession game;
        auto opening = prepareSession(storage, content, input.profile, {});
        require(opening.state()->sameWorld(input), "The single-file offer changed on admission reopen");
        game.publish(opening, content);
        auto route = game.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
        game.commitConnection(route);
        auto login = game.prepareAuthentication(input.profile.registration.name, input.profile.registration.password);
        require(login.has_value(), "Cannot authenticate to the restored single-file offer board");
        game.commitAuthentication(*login);
        require(game.missionOfferVisible(mission.id), "The saved single-file offer was hidden at the admission rank");

        const auto &live = *game.state();
        const auto before = live;
        if (contact) {
            if (offer.minimumRating < offer.acceptRating) {
                auto refused = game.prepareMissionAdmission(mission.id, content);
                require(refused.outcome() == MissionAdmissionOutcome::InsufficientRating && live.sameWorld(before),
                        "Accept bypassed the single-file offer's acceptance rank");
                game.commitMissionAdmission(refused);
                require(live.sameWorld(before), "Refusing Accept changed the generated offer");
            }
            auto conversation = game.prepareMissionContact(mission.id, content);
            require(conversation.outcome() == MissionContactOutcome::Eligible && live.sameWorld(before),
                    "Contact rejected the single-file offer at its viewing rank");
            game.commitMissionContact(conversation);
            auto agreement = game.prepareMissionContactQuestion(MissionContactQuestion::Agree);
            require(agreement.outcome() == MissionContactOutcome::Agreed && live.sameWorld(before),
                    "The single-file offer changed before Contact agreement");
            game.commitMissionContact(agreement);
        } else {
            auto admission = game.prepareMissionAdmission(mission.id, content);
            require(admission.outcome() == MissionAdmissionOutcome::Accepted && live.sameWorld(before),
                    "Accept rejected the stored single-file terms or published before commit");
            game.commitMissionAdmission(admission);
        }

        auto expected = before;
        expected.missionBoard->offers.clear();
        expected.missions.push_back(mission);
        expected.links.insert(expected.links.begin(), mission.target);
        std::ranges::find(expected.hosts, mission.target, &SessionHost::address)->display = 1;
        require(live.sameWorld(expected),
                "Single-file admission changed the original ID, terms or target bank, or published unintended effects");

        auto leave = game.prepareConnection({"127.0.0.1"}, false, content);
        game.commitConnection(leave);
        game.save(storage, content);
        const auto reopened = prepareSession(storage, content, input.profile, {});
        require(reopened.state()->sameWorld(live) && reopened.state()->generation == live.generation,
                "The accepted single-file assignment or its source link changed on reopen");
    }
}

void verifySingleFileLifecycle(const ContentSet &content, SessionState checkpoint, const fs::path &root) {
    const auto offer = checkpoint.missionBoard->offers.front();
    const auto home = root / ("single-file-expiry-" + std::to_string(offer.mission.type));
    fs::copy(root / "profiles", home, fs::copy_options::recursive);

    constexpr PersonId investigator = 7;
    checkpoint.population.emplace();
    checkpoint.population->nextPersonId = investigator + 1;
    checkpoint.population->people.push_back({investigator, "File investigator", Test::companyPublic,
        Test::companyInternal, Test::companyPublic, 30, 0, 0, true, {}});
    checkpoint.initializedWorld.emplace();
    Test::addUplinkInternalServices(checkpoint);
    checkpoint.uplinkRating = offer.acceptRating;
    checkpoint.generation = 0;
    checkpoint.bootComplete = true;
    checkpoint.speed = 1;
    checkpoint.worldNextUpdate = checkpoint.date - 1;
    checkpoint.loanInterestNext = checkpoint.date + 100000;
    checkpoint.worldSchedule.emplace();
    checkpoint.worldSchedule->missionDueEnabled = false;
    for (const auto kind : {WorldEventKind::MissionGeneration, WorldEventKind::LoanInterest,
                           WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset})
        checkpoint.worldSchedule->insertPack(*checkpoint.loanInterestNext, Test::basePackEvent(worldEventKindName(kind)));

    const SessionStorage storage(home);
    storage.save(checkpoint, content);
    GameSession game;
    auto opening = prepareSession(storage, content, checkpoint.profile, {});
    game.publish(opening, content);
    const auto &reopened = *game.state();
    require(reopened.missionBoard == checkpoint.missionBoard &&
                reopened.findHost(offer.mission.target)->files == checkpoint.findHost(offer.mission.target)->files &&
                reopened.randomSeed == checkpoint.randomSeed,
            "Generated single-file offer or newborn file bank changed on reopen");
    game.save(storage, content);
    verifySingleFileAdmission(content, reopened, home);
    const auto npcHome = root / ("single-file-npc-" + std::to_string(offer.mission.type));
    fs::copy(home, npcHome, fs::copy_options::recursive);
    Test::verifyGeneratedOfferNpc(content, {}, SessionStorage(npcHome), reopened, investigator);
    Test::verifyGeneratedOfferExpiry(content, {}, storage, reopened);
}

void emptySingleFilePool(const ContentSet &content, const SessionState &initial, const CompanyWorldSource &source,
                         const fs::path &root) {
    struct Case {
        std::uint32_t seed, kind;
        bool sameOwner, protectedBirth;
    };
    for (const auto &entry : {Case{54, 2, false, false}, Case{6, 2, true, false},
                             Case{12, 1, true, false}, Case{10, 1, false, false},
                             Case{54, 2, false, true}}) {
        auto input = initial;
        input.randomSeed = entry.seed;
        require(input.uplinkRating == 1, "Single-file pool fixture requires registered rank");
        for (auto &computer : input.companyWorld->computers)
            if (computer.security.type == 2) computer.running = false;

        SessionRandom rng(entry.seed);
        const auto percent = (std::uint64_t(rng.draw(0, INT32_MAX)) * 100) >> 31;
        require((entry.kind == 1 ? percent < 40 : percent >= 40 && percent < 80),
                "Single-file pool fixture drew an unrelated mission family");
        const auto employer = scaled(rng, 2);
        require(scaled(rng, 2) == 0, "Single-file pool fixture drew an ALL target");
        const auto owner = scaled(rng, 2);
        require((employer == owner) == entry.sameOwner, "Single-file pool fixture drew the wrong owner");
        if (entry.protectedBirth) input.companyWorld->companies[owner].size = 20;
        const auto before = encodeSessionRecord(input, content);

        auto childInput = input;
        childInput.randomSeed = rng.state();
        const auto expected = prepareInternalServices(content, childInput,
            input.companyWorld->companies[owner].name, source);
        const auto *target = expected.state.findHost(expected.address);
        require(target && target->files && expected.state.findComputer(expected.address)->logs &&
                !expected.state.findComputer(expected.address)->accounts().empty(),
                "Internal Services fixture omitted its files, logs or credentials");

        MissionGeneration rule(content);
        const auto actual = rule.generate(input, false, &source);
        require(encodeSessionRecord(input, content) == before &&
                    actual.companyWorld == expected.state.companyWorld &&
                    actual.hosts.size() == expected.state.hosts.size(),
                "Single-file fallback published early, redrew the factory or lost its computer");
        if (entry.sameOwner || entry.protectedBirth) {
            require(actual.sameWorld(expected.state), "Declined single-file birth consumed extra draws or changed the board");
        } else {
            const auto &offers = actual.missionBoard->offers;
            require(offers.size() == 1 && offers.front().mission.type == entry.kind &&
                        offers.front().mission.target == expected.address &&
                        offers.front().mission.contact == input.companyWorld->companies[employer].mailbox &&
                        offers.front().date == input.date,
                    "Single-file fallback lost the newborn target or employer");
            const auto &mission = offers.front().mission;
            const auto &files = *actual.findHost(expected.address)->files;
            require(std::ranges::any_of(files.entries(), [&](const auto &entry) {
                        return entry && entry->data.title == mission.data && entry->data.type == 1;
                    }) && files != *target->files, "Single-file fallback failed to insert the mission file");
            verifySingleFileLifecycle(content, actual, root);
        }
        require(decodeSessionRecord(encodeSessionRecord(actual, content), input.profile, content).sameWorld(actual),
                "Single-file fallback facts changed on reload");
    }

    auto protectedPool = initial;
    protectedPool.randomSeed = 54;
    for (auto &computer : protectedPool.companyWorld->computers)
        if (computer.security.type == 2) computer.security.action = 9;
    auto expected = protectedPool;
    SessionRandom rng(protectedPool.randomSeed);
    rng.draw(0, INT32_MAX);
    scaled(rng, 2);
    scaled(rng, 2);
    expected.randomSeed = rng.state();
    MissionGeneration rule(content);
    require(rule.generate(protectedPool, false, &source).sameWorld(expected),
            "An occupied high-security pool was treated as empty");
}

void scheduledSameOwnerFileBirth(const ContentSet &content, const SessionState &initial,
                                 const CompanyWorldSource &source, const fs::path &root) {
    Resources resources;
    resources.load(root / "all-file-resources", ResourceVariant::MacOS);
    const auto reader = resources.reader();
    // Cover both file families with deletion and theft draws whose fallback owner is the employer.
    for (const auto [seed, kind, allFiles] : {std::tuple{43u, 2, true}, std::tuple{25u, 1, true},
                                             std::tuple{6u, 2, false}, std::tuple{12u, 1, false}}) {
        auto input = initial;
        require(input.uplinkRating == 1, "File fallback fixture requires registered rank");
        input.randomSeed = seed;
        for (auto &computer : input.companyWorld->computers)
            if (allFiles ? (computer.security.type & 0x46) != 0 : (computer.security.type & 2) != 0)
                computer.running = false;

        SessionRandom random(seed);
        const auto ticket = (std::uint64_t(random.draw(0, INT32_MAX)) * 100) >> 31;
        require((kind == 1 ? ticket < 40 : ticket >= 40 && ticket < 80), "Expected a file mission draw");
        const auto employer = scaled(random, 2);
        require(scaled(random, 2) == (allFiles ? 1u : 0u) && scaled(random, 2) == employer,
                "The file fallback fixture drew the wrong branch or owner");
        auto childInput = input;
        childInput.randomSeed = random.state();
        const auto expected = prepareInternalServices(content, childInput,
            input.companyWorld->companies[employer].name, source);
        require(expected.state.hosts.size() == input.hosts.size() + 1 &&
                    expected.state.findComputer(expected.address)->security.type == 2,
                "Expected the empty file pool to create Internal Services");

        const auto before = encodeSessionRecord(input, content);
        const auto actual = MissionGeneration(content).generate(input, false, &source);
        require(encodeSessionRecord(input, content) == before && actual.sameWorld(expected.state),
                "A same-owner decline lost the birth, rerolled, or staged an offer");
        require(decodeSessionRecord(encodeSessionRecord(actual, content), input.profile, content).sameWorld(actual),
                "The same-owner birth or its RNG changed on reload");

        const auto home = root / ("file-decline-" + std::to_string(seed));
        fs::copy(root / "profiles", home, fs::copy_options::recursive);
        const SessionStorage storage(home);
        const auto due = input.date;
        const auto deferred = due + 1000000;
        input.generation = 0;
        input.bootComplete = true;
        input.worldSchedule.emplace();
        input.worldSchedule->missionDueEnabled = false;
        input.worldSchedule->insertPack(due, Test::basePackEvent("mission-generation"));
        for (const auto event : {WorldEventKind::LoanInterest, WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset,
                                 WorldEventKind::RecentHackCheck})
            input.worldSchedule->insertPack(deferred, Test::basePackEvent(worldEventKindName(event)));
        input.loanInterestNext = deferred;
        storage.save(input, content);
        auto opening = prepareSession(storage, content, input.profile, {}, {}, nullptr, reader);
        GameSession game;
        game.publish(opening, content);
        auto &world = *game.state();
        auto queue = *world.worldSchedule;
        world.worldNextUpdate = due - 1;
        const auto beforeEquality = world;
        auto equality = game.prepareWorldUpdate();
        game.commitSecurity(equality);
        require(world.worldSchedule == queue && world.missionBoard == beforeEquality.missionBoard &&
                    world.companyWorld == beforeEquality.companyWorld && world.randomSeed == seed,
                "File generation ran at deadline equality");

        world.date = due + 1;
        world.worldNextUpdate = due;
        childInput = world;
        childInput.randomSeed = random.state();
        auto scheduledBirth = prepareInternalServices(content, childInput,
            input.companyWorld->companies[employer].name, source);
        queue.detachDue(world.date);
        queue.insertPack(due + 43200, Test::basePackEvent("mission-generation"));
        const auto beforeUpdate = world;
        auto pending = game.prepareWorldUpdate();
        scheduledBirth.state.worldSchedule = queue;
        scheduledBirth.state.worldNextUpdate = pending.state().worldNextUpdate;
        require(world.sameWorld(beforeUpdate) && pending.state().sameWorld(scheduledBirth.state),
                "The decline lost the scheduled birth, allocated an offer or used extra draws");
        game.commitSecurity(pending);
        require(world.sameWorld(scheduledBirth.state), "The scheduled file birth changed during publication");

        game.save(storage, content);
        auto reopened = prepareSession(storage, content, input.profile, {}, {}, nullptr, reader);
        require(reopened.state()->sameWorld(world) && reopened.state()->generation == world.generation,
                "The saved decline lost its birth, RNG or successor");
        GameSession resumed;
        resumed.publish(reopened, content);
        const auto nextDue = due + 43200;
        world.date = nextDue + 1;
        world.worldNextUpdate = nextDue;
        resumed.state()->date = nextDue + 1;
        resumed.state()->worldNextUpdate = nextDue;
        auto uninterrupted = game.prepareWorldUpdate();
        auto afterReload = resumed.prepareWorldUpdate();
        require(Test::firstScheduledDeadline(*afterReload.state().worldSchedule, WorldEventKind::MissionGeneration) ==
                    nextDue + 43200 && afterReload.state().findComputer(scheduledBirth.address) &&
                    uninterrupted.state().sameWorld(afterReload.state()),
                "The next saved generation lost the newborn or diverged from uninterrupted dispatch");
        game.commitSecurity(uninterrupted);
        resumed.commitSecurity(afterReload);
        require(world.sameWorld(*resumed.state()), "The resumed successor changed during publication");
    }
}

void nativeFileDeclines(const ContentSet &content, const SessionState &initial, const CompanyWorldSource &source) {
    struct Sample {
        std::uint32_t seed;
        std::uint32_t finalSeed;
        bool highTraceTarget = false;
    };
    constexpr std::array samples{
        Sample{5, 1372557852u}, Sample{6, 2238538583u}, Sample{9, 3273282547u}, Sample{23, 3690967098u},
        Sample{35, 705069596u, true},
    };
    constexpr auto anotherInternal = "10.20.30.43";
    MissionGeneration generation(content);
    for (const auto &sample : samples) {
        auto input = initial;
        input.randomSeed = sample.seed;
        if (sample.highTraceTarget) {
            auto target = std::ranges::find(input.companyWorld->computers, anotherInternal, &SessionComputer::address);
            require(target != input.companyWorld->computers.end(), "The native decline fixture lacks its first target");
            target->security.action = 8;
        }
        auto expected = input;
        expected.randomSeed = sample.finalSeed;
        require(generation.generate(input, false, &source).sameWorld(expected),
                "A native same-owner decline consumed extra draws or changed world facts");
    }

    auto input = initial;
    input.randomSeed = 35;
    auto target = std::ranges::find(input.companyWorld->computers, anotherInternal, &SessionComputer::address);
    require(target != input.companyWorld->computers.end(), "The native cutoff fixture lacks its target");
    target->security.action = 7;
    const auto result = generation.generate(input, false, &source);
    const auto offer = std::ranges::find_if(result.missionBoard->offers, [&](const auto &row) {
        return row.mission.id == input.missionBoard->nextMissionId;
    });
    require(offer != result.missionBoard->offers.end() && offer->mission.type == 1 &&
                offer->mission.target == anotherInternal && offer->mission.data != "ALL",
            "Trace action 7 did not admit the originally selected single-file target");
}

void verifyAllTheftDeliveryAccess(GameSession &game, const ContentSet &content, const SessionMission &mission) {
    require(mission.allFileTheft && mission.codes.size() == 1 &&
                mission.codes.front().address == mission.allFileTheft->delivery,
            "The ALL theft offer lost its delivery grant");
    const auto code = mission.codes.front().value;
    const auto access = parseAccessCode(code);
    require(access && access->hasName, "The ALL theft delivery grant is not a named account");
    auto connection = game.prepareConnection({"127.0.0.1", mission.allFileTheft->delivery}, true, content);
    game.commitConnection(connection);
    auto authentication = game.prepareAuthentication(access->key, access->code);
    require(authentication && game.permitsRemote(*authentication, RemoteOperation::ListFiles),
            "The generated ALL theft grant could not open the delivery files");
    game.commitAuthentication(*authentication);
    require(game.permitsRemote(RemoteOperation::ListFiles), "The generated delivery lost its live file grant");
    auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(disconnect);
    require(!game.remotePrincipal(), "The generated delivery retained access after disconnect");
}

void verifySavedAllContact(const ContentSet &content, const Resources::Reader &reader, const SessionStorage &storage,
                           SessionState checkpoint) {
    const auto offer = checkpoint.missionBoard->offers.front();
    const auto &mission = offer.mission;
    require(mission.data == "ALL" && mission.paymentStatus == 0 &&
                (mission.allFileTheft || mission.allDeletionCategory),
            "Contact needs a generated ALL offer with its original objective and payment terms");
    if (mission.allFileTheft)
        require(mission.codes.size() == 1 && std::ranges::none_of(checkpoint.codes, [&](const SessionCode &code) {
                    return code.address == mission.codes.front().address;
                }), "The generated delivery code was already granted before Contact");

    checkpoint.uplinkRating = offer.minimumRating;
    storage.save(checkpoint, content);
    auto opening = prepareSession(storage, content, checkpoint.profile, {}, {}, nullptr, reader);
    require(opening.state()->sameWorld(checkpoint), "The generated ALL offer changed on Contact reopen");
    GameSession game;
    game.publish(opening, content);
    auto connection = game.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
    game.commitConnection(connection);
    auto login = game.prepareAuthentication(checkpoint.profile.registration.name, checkpoint.profile.registration.password);
    require(login.has_value(), "Cannot authenticate to the restored ALL offer board");
    game.commitAuthentication(*login);
    require(game.missionOfferVisible(mission.id), "The generated ALL offer was hidden at its Contact rank");

    const auto &live = *game.state();
    const auto before = live;
    if (offer.minimumRating < offer.acceptRating) {
        auto refused = game.prepareMissionAdmission(mission.id, content);
        require(refused.outcome() == MissionAdmissionOutcome::InsufficientRating && live.sameWorld(before),
                "Accept bypassed the generated ALL offer's acceptance rank");
        game.commitMissionAdmission(refused);
        require(live.sameWorld(before), "Refusing Accept changed the saved ALL offer");
    }
    auto conversation = game.prepareMissionContact(mission.id, content);
    require(conversation.outcome() == MissionContactOutcome::Eligible, "Contact refused the saved ALL offer");
    game.commitMissionContact(conversation);
    auto agreement = game.prepareMissionContactQuestion(MissionContactQuestion::Agree);
    require(agreement.outcome() == MissionContactOutcome::Agreed && live.sameWorld(before),
            "The generated ALL offer changed before Contact agreement");
    game.commitMissionContact(agreement);

    auto expected = before;
    expected.missionBoard->offers.clear();
    expected.missions.push_back(mission);
    for (const auto &address : mission.links) {
        if (std::ranges::find(expected.links, address) == expected.links.end())
            expected.links.insert(expected.links.begin(), address);
        auto target = std::ranges::find(expected.hosts, address, &SessionHost::address);
        require(target != expected.hosts.end(), "A generated ALL grant lost its target");
        if (!target->display)
            target->display = 1;
    }
    expected.codes.insert(expected.codes.end(), mission.codes.begin(), mission.codes.end());
    require(live.sameWorld(expected), "ALL Contact changed the offer's identity, objective, grants or target bank");
    auto leave = game.prepareConnection({"127.0.0.1"}, false, content);
    game.commitConnection(leave);
    game.save(storage, content);

    auto reopened = prepareSession(storage, content, live.profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(live) && reopened.state()->generation == live.generation,
            "The generated ALL Contact assignment or access grant changed on reopen");
    if (mission.allFileTheft) {
        game.publish(reopened, content);
        verifyAllTheftDeliveryAccess(game, content, mission);
    }
}

void dispatchAll(const fs::path &dataFile,const fs::path &base,const fs::path &root,
                 const std::string &name,const std::string &phase,bool deletion=false) {
    IcuData data(dataFile);
    std::vector<fs::path> packs{base};
    if(name=="opening"&&phase=="restore")packs.push_back(root/"poison");
    if(name!="opening"&&name!="opening-error")packs.push_back(root/(name=="parent-error"||name=="cadence-error"?name:"generator"));
    if(name=="custom"||name=="child-error"||name=="child-budget"||name=="opening-error")
        packs.push_back(root/"children"/(name=="custom"?"custom":name=="child-error"||name=="opening-error"?"late":"budget"));
    const auto content=ContentSet::load(packs,&data);
    const auto home=root/"profiles";
    Resources resources;resources.load(root/"resources",ResourceVariant::MacOS);
    OnboardingProfile profile{{"Agent","generation-private-key"},{3,true},OnboardingProfile::Stage::GatewaySelected,
        captureOnboardingIdentity(content)};
    SessionStorage storage(home);GameSession session;
    if(phase=="prepare") {
        fs::create_directory(home);
        OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded()&&profiles.complete(profile).succeeded(),"Cannot prepare ALL dispatch profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        const auto factory=[&](ScriptCancellation){
            auto state=world(content,profile);state.generation=0;state.gateway.definitionValue=0;
            for(auto &computer:state.companyWorld->computers)if(computer.security.type==2) {
                if(name=="mainframe")computer.security.type=4;
                if(name=="lan")computer.security.type=64;
                if(name=="protected") {computer.security.systems={{1,2,true,false},{2,2,true,false}};
                    computer.security.action=9;computer.externallyOpen=false;}
                if(computer.address=="10.20.30.43") {
                    if(name=="same-company")computer.company="Fixture Company";
                    if(name=="offline")computer.running=false;
                }
            }
            if(name=="untargetable")std::ranges::find(state.hosts,"10.20.30.43",&SessionHost::address)->targetable=false;
            if(name=="reuse")state=prepareFileServer(content,state,"Fixture Company",generationSource()).state;
            if(name=="large")while(state.companyWorld->computers.size()<256) {
                const auto address="large-"+std::to_string(state.companyWorld->computers.size());
                auto host=state.hosts.front();host.address=address;host.targetable=false;state.hosts.push_back(std::move(host));
                state.companyWorld->computers.push_back({address,address,"Fixture Company",{0,0,0,{}},0,true,true,{}});
            }
            return state;
        };
        if(name=="opening-error") {
            const auto files=savedFiles(home);
            rejects([&]{(void)prepareSession(storage,content,profile,factory,{},nullptr,resources.reader());});
            require(!storage.load(profile,content)&&savedFiles(home)==files,"Failed ALL opening wrote partial world state");
            std::cout<<"opening rejected\n";return;
        }
        auto opening=prepareSession(storage,content,profile,factory,{},nullptr,resources.reader());
        session.publish(opening,content);session.state()->bootComplete=true;
        if(name=="opening") {
            require(std::ranges::any_of(session.state()->missionBoard->offers,[&](const auto &o){return deletion?o.mission.allDeletionCategory.has_value():o.mission.allFileTheft.has_value();}),
                "Native opening never published an ALL offer");
        } else {
            auto &state=*session.state();const auto first=state.date;
            state.worldSchedule=WorldSchedule{};state.worldSchedule->missionDueEnabled=false;
            state.worldSchedule->insertPack(first, Test::basePackEvent("mission-generation"));
            for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::OfferExpiry,
                                    WorldEventKind::SecurityReset, WorldEventKind::RecentHackCheck})
                state.worldSchedule->insertPack(first + 1000000, Test::basePackEvent(worldEventKindName(kind)));
            state.loanInterestNext=first+1000000;state.date=first+1;state.worldNextUpdate=first;state.randomSeed=deletion?4:8;
            if(name=="capacity-prepare")state.hosts.shrink_to_fit();
            const auto before=encodeSessionRecord(state,content);const auto files=savedFiles(home);
            const auto *borrowed=&*state.findHost("10.20.30.43")->files;
            const auto failure=name=="child-error"||name=="child-budget"||name=="parent-error"||name=="cadence-error"||(!deletion&&name=="missing-mask")||name=="capacity-prepare";
            if(failure) {
                bool rejected=false;
                try{(void)session.prepareWorldUpdate();}catch(const ScriptError &e){
                    rejected=true;if(name=="child-budget")require(e.reason==ScriptFailure::Instructions,"Nested child lost instruction failure");
                }catch(const std::exception&){rejected=true;require(name!="child-budget","Nested budget failure lost its type");}
                require(rejected&&encodeSessionRecord(state,content)==before&&savedFiles(home)==files,
                    "Failed ALL generation published files, accounts, offer, queue, RNG or storage");
                rejects([&]{(void)session.prepareWorldUpdate();});
                require(encodeSessionRecord(state,content)==before,"Failed ALL generation retried its provider");
                std::cout<<ContentDetail::sha256(std::string(before.begin(),before.end()))<<'\n';return;
            }
            auto pending=session.prepareWorldUpdate();
            if(name=="same-company"||name=="offline"||name=="untargetable") {
                SessionRandom expected(deletion?4:8);expected.draw(0,INT32_MAX);scaled(expected,2);scaled(expected,2);
                scaled(expected,name=="same-company"?2:1);
                require(pending.state().missionBoard->offers.empty()&&pending.state().hosts==state.hosts&&
                    pending.state().randomSeed==expected.state()&&savedFiles(home)==files,
                    "ALL target filtering rerolled, changed files or lost native no-job draw order");
                session.commitSecurity(pending);const auto bytes=encodeSessionRecord(state,content);
                std::cout<<ContentDetail::sha256(std::string(bytes.begin(),bytes.end()))<<'\n';return;
            }
            require(encodeSessionRecord(state,content)==before&&savedFiles(home)==files&&
                pending.state().missionBoard->offers.size()==1&&(deletion?pending.state().missionBoard->offers[0].mission.allDeletionCategory.has_value():pending.state().missionBoard->offers[0].mission.allFileTheft.has_value())&&
                pending.state().hosts.size()==state.hosts.size()+(deletion||name=="reuse"?0:1),"ALL dispatch did not prepare one complete private birth/offer");
            const auto objective=pending.state().missionBoard->offers[0].mission.allFileTheft;
            const auto category=pending.state().missionBoard->offers[0].mission.allDeletionCategory;
            if(deletion)require(pending.state().missionBoard->offers[0].mission.type==2&&
                pending.state().missionBoard->offers[0].mission.codes.empty()&&
                pending.state().missionBoard->offers[0].mission.links==std::vector<std::string>{"10.20.30.43"}&&
                pending.state().companyWorld==state.companyWorld,"ALL deletion changed accounts or lost its source-only objective");
            if(name=="mainframe"||name=="lan")require(pending.state().missionBoard->offers[0].mission.difficulty>=
                (name=="mainframe"?6u:7u),"ALL target mask lost its mainframe/LAN difficulty adjustment");
            if(name=="lan")require(formatSessionText(content,"en",pending.state().missionBoard->offers[0].publicDetails).find(
                "The data is stored on a LAN.")!=std::string::npos,"ALL LAN target lost its public hint");
            if(!deletion)require(pending.state().findComputer(objective->delivery)->layout==ComputerLayout::FileServer&&
                !pending.state().findComputer(objective->delivery)->accounts().empty(),"Prepared delivery lost its layout or temporary account");
            if(name=="stale"||name=="capacity") {
                if(name=="capacity")state.hosts.shrink_to_fit();else ++state.age;
                const auto changed=encodeSessionRecord(state,content);
                rejects([&]{session.commitSecurity(pending);});
                require(encodeSessionRecord(state,content)==changed&&savedFiles(home)==files,"Stale ALL dispatch published its candidate");
                std::cout<<ContentDetail::sha256(std::string(changed.begin(),changed.end()))<<'\n';return;
            }
            session.commitSecurity(pending);
            if(name=="large")require(deletion?state.companyWorld->computers.size()==256:state.companyWorld->computers.size()>256,"Large-world ALL birth stayed inside the old bound");
            require(&*state.findHost("10.20.30.43")->files==borrowed&&
                state.missionBoard->offers[0].mission.allFileTheft==objective&&state.missionBoard->offers[0].mission.allDeletionCategory==category,
                "ALL publication replaced a borrowed file bank or lost its typed offer");
            if(!deletion)require(state.findHost(objective->delivery)&&state.findComputer(objective->delivery),"ALL delivery was not published");
            if(name=="custom")require(state.missionBoard->offers[0].mission.payment==777,"Parent bypassed selected ALL child");
            state.uplinkRating=16;
            if (name == "native") {
                const auto expiryHome = root / "generated-all-expiry-profiles";
                fs::copy(home, expiryHome, fs::copy_options::recursive);
                const SessionStorage expiryStorage(expiryHome);
                auto checkpoint = state;
                expiryStorage.save(checkpoint, content);
                Test::verifyGeneratedOfferExpiry(content, resources.reader(), expiryStorage, checkpoint);
                const auto contactHome = root / "generated-all-contact-profiles";
                fs::copy(home, contactHome, fs::copy_options::recursive);
                verifySavedAllContact(content, resources.reader(), SessionStorage(contactHome), state);
            }
            auto internal=session.prepareConnection({"127.0.0.1","128.185.0.8"},true,content);
            session.commitConnection(internal);
            auto login=session.prepareAuthentication(profile.registration.name,profile.registration.password);
            require(bool(login),"Generated ALL admission could not enter Internal Services");session.commitAuthentication(*login);
            const auto acceptedId=state.missionBoard->offers[0].mission.id;
            auto admission=session.prepareMissionAdmission(acceptedId,content);
            require(admission.outcome()==MissionAdmissionOutcome::Accepted,"Generated ALL offer could not grant its delivery code");
            session.commitMissionAdmission(admission);
            if(deletion)require(std::ranges::find(state.missions,acceptedId,&SessionMission::id)->allDeletionCategory==category,
                "Admission lost the captured ALL-deletion category");
            auto leave=session.prepareConnection({"127.0.0.1"},false,content);session.commitConnection(leave);
            if (!deletion)
                verifyAllTheftDeliveryAccess(session, content, *std::ranges::find(state.missions, acceptedId, &SessionMission::id));
        }
        session.save(storage,content);
    } else {
        require(phase=="restore","Unknown ALL dispatch phase");
        require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"Missing ALL dispatch profile");
        const auto files=savedFiles(home);const auto stored=storage.load(profile,content);require(bool(stored),"Missing ALL dispatch slot");
        auto opening=prepareSession(storage,content,profile,{}, {},nullptr,resources.reader());
        require(opening.state()->sameWorld(stored->state)&&savedFiles(home)==files,"Fresh opening replayed ALL generation or wrote storage");
        session.publish(opening,content);
    }
    if(name=="opening") {
        const auto bytes=encodeSessionRecord(*session.state(),content);
        std::cout<<ContentDetail::sha256(std::string(bytes.begin(),bytes.end()))<<'\n';return;
    }
    const auto event=std::ranges::find_if(session.state()->worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration));
    require(event!=session.state()->worldSchedule->events.end(),"Published ALL generation lost recurrence");
    session.state()->date=event->date+1;session.state()->worldNextUpdate=event->date;
    const auto files=savedFiles(home);auto next=session.prepareWorldUpdate();
    session.commitSecurity(next);const auto bytes=encodeSessionRecord(*session.state(),content);
    require(savedFiles(home)==files,"ALL continuation implicitly saved");
    std::cout<<ContentDetail::sha256(std::string(bytes.begin(),bytes.end()))<<'\n';
}
void indexedCompanies(const ContentSet &content, const SessionState &initial, const CompanyWorldSource &source) {
    auto input = initial;
    auto &companies = input.companyWorld->companies;
    companies.insert(companies.begin() + 1, {"Western Company", "jobs@Western", {}, 2, 3, 0, 0, false});
    companies.push_back({"ARC", {}, {}, 2, 3, 0, 0, false});
    // Creation order is Fixture, Western, Another, ARC. The two left nodes precede Western in the name tree.
    input.uplinkRating = 10;
    input.randomSeed = 685;
    const auto before = input;
    SessionRandom random(input.randomSeed);
    const auto kind = std::uint64_t(random.draw(0, INT32_MAX)) * 100 / (std::uint64_t(1) << 31);
    require(kind >= 60 && kind < 70, "Company fixture lost its kind-8 attempt");
    require(scaled(random, 4) == 2, "Company fixture lost the ARC rejection");
    require(scaled(random, 4) == 1, "Company fixture lost the Another employer");
    require(scaled(random, 4) == 3, "Company fixture lost the Western fallback owner");
    auto factoryInput = input;
    factoryInput.randomSeed = random.state();
    const auto created = prepareCentralMainframe(content, factoryInput, "Western Company", source);
    MissionGeneration generation(content);
    const auto result = generation.generate(input, false, &source);
    require(result.companyWorld == created.state.companyWorld && result.hosts == created.state.hosts &&
                result.missionBoard->offers.size() == 1 && input.sameWorld(before),
            "Ordered fallback did not publish exactly the selected mainframe birth");
    const auto &offer = result.missionBoard->offers.front().mission;
    require(offer.type == 8 && offer.contact == "jobs@Another" && offer.target == created.address,
            "Ordinary dispatch lost its employer or fallback target");

    input.randomSeed = 31;
    SessionRandom starterRandom(input.randomSeed);
    require(scaled(starterRandom, 4) == 2, "Starter fixture lost the ARC rejection");
    auto afterRejection = input;
    afterRejection.randomSeed = starterRandom.state();
    for (const bool deletion : {false, true}) {
        const auto started = generation.starter(input, deletion, source);
        require(started.missionBoard->offers.size() == 1 &&
                    started.missionBoard->offers.front().mission.contact == "jobs@Western" &&
                    started.sameWorld(generation.starter(afterRejection, deletion, source)),
                "Starter omitted the rejected company draw or chose the creation-order employer");
    }
}

void verifyWarmupStarterRedraw(const ContentSet &content, const SessionState &initial,
                               const CompanyWorldSource &source, const fs::path &root) {
    constexpr auto generation = WorldEventKind::MissionGeneration;
    Resources resources;
    resources.load(root / "all-file-resources", ResourceVariant::MacOS);
    const auto reader = resources.reader();
    const auto cutoff = GameDate::fromFields({2010, 3, 24, 0, 0, 0});
    require(cutoff.has_value(), "Missing warm-up cutoff date");
    for (const auto [seed, deletion] : {std::pair{10u, false}, std::pair{1u, true}}) {
        auto world = initial;
        world.generation = 0;
        world.bootComplete = false;
        world.date = cutoff->seconds();
        world.worldNextUpdate = world.date + 86400;
        world.randomSeed = seed;
        world.companyWorld->computers[3].running = false;
        world.worldSchedule = WorldSchedule{};
        world.worldSchedule->missionDueEnabled = false;
        const auto later = world.date + 1000000;
        for (auto kind : {generation, WorldEventKind::LoanInterest, WorldEventKind::OfferExpiry,
                          WorldEventKind::SecurityReset, WorldEventKind::RecentHackCheck})
            world.worldSchedule->insertPack(later, Test::basePackEvent(worldEventKindName(kind)));
        world.loanInterestNext = later;

        auto expected = world;
        SessionRandom calendar(seed);
        const auto hours = static_cast<int>(scaled(calendar, 12)) - 6;
        const auto minutes = scaled(calendar, 60);
        expected.date = static_cast<std::uint32_t>(std::int64_t(world.date) + 86401 + hours * 3600 + minutes * 60);
        expected.randomSeed = calendar.state();
        MissionGeneration rule(content);
        for (const bool deleteFiles : {false, true}) {
            SessionRandom gate(expected.randomSeed);
            const bool selected = scaled(gate, 5) == 0;
            if (deleteFiles == deletion) {
                require(selected && scaled(gate, 2) == 0 && scaled(gate, 1) == 0,
                        "The selected warm-up gate did not draw a same-owner pair");
            }
            expected.randomSeed = gate.state();
            if (selected) expected = rule.starter(expected, deleteFiles, source);
        }
        SessionSecurity security(content, world, {}, reader);
        security.warmUp(world, source);
        require(world.sameWorld(expected), "Warm-up skipped a starter redraw or changed its file, RNG or schedule");
        const auto offer = std::ranges::find(world.missionBoard->offers, deletion ? 2u : 1u,
                                            [](const auto &row) { return row.mission.type; });
        require(offer != world.missionBoard->offers.end() && offer->date == world.date && offer->minimumRating == 2 &&
                    offer->mission.contact == "jobs@Another" && offer->mission.target == Test::companyInternal,
                "The warm-up redraw lost its target, viewing rank or employer");
        (void)summary(world, content);

        const auto home = root / (deletion ? "starter-deletion-save" : "starter-theft-save");
        fs::copy(root / "profiles", home, fs::copy_options::recursive);
        const SessionStorage storage(home);
        storage.save(world, content);
        auto saved = prepareSession(storage, content, world.profile, {}, {}, nullptr, reader);
        require(saved.state()->generation == world.generation && saved.state()->randomSeed == world.randomSeed &&
                    saved.state()->missionBoard == world.missionBoard &&
                    saved.state()->findHost(Test::companyInternal)->files == world.findHost(Test::companyInternal)->files &&
                    saved.state()->worldSchedule == world.worldSchedule,
                "Reopening the warm-up save changed the starter offer, file or saved continuation");
    }
}

void run(const fs::path &dataFile, const fs::path &base, const fs::path &root) {
    IcuData data(dataFile);
    const auto content = ContentSet::load({base}, &data);
    OnboardingProfile profile{{"Agent", "generation-private-key"}, {3, true},
        OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)};
    const auto home = root / "profiles";
    fs::create_directory(home);
    const OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create profile");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    const auto initial = world(content, profile);
    const auto writeOpeningCheckpoint = [&](const SessionState &input, std::string_view filename) {
        const auto bytes = encodeSessionRecord(input, content);
        std::ofstream record(root / filename, std::ios::binary);
        record.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        record.close();
        require(bool(record), "Cannot write opening probe checkpoint");
    };
    {
        auto input = initial;
        input.randomSeed = 12345u;
        writeOpeningCheckpoint(input, "opening-probe.state");
        const auto computer = input.companyWorld->computers.front();
        const auto host = *input.findHost(computer.address);
        for (int slot = 0; slot < 130; ++slot) {
            auto extraComputer = computer;
            auto extraHost = host;
            extraComputer.name = "Diagnostic site " + std::to_string(slot);
            extraComputer.address = extraHost.address = "fixture-slot-" + std::to_string(slot);
            extraHost.targetable = false;
            input.companyWorld->computers.push_back(std::move(extraComputer));
            input.hosts.push_back(std::move(extraHost));
        }
        writeOpeningCheckpoint(input, "opening-probe-many-sites.state");
    }
    {
        const Image mask{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)};
        auto input = createSession(content, profile, mask, SessionRandom(12345));
        Test::addFinancialWorld(input);
        input.generation = 1;
        writeOpeningCheckpoint(input, "opening-probe-accounts.state");
    }
    const auto source=generationSource();
    {
        auto token = std::make_shared<std::atomic_bool>(false);
        MissionGeneration stopped(content, token);
        token->store(true);
        rejects([&] { (void)stopped.generate(initial); });
        token->store(false);
        rejects([&] { (void)stopped.nextDeadline(initial.date); });
    }
    const auto decline = ContentSet::load({base, root / "generation-seed-off"}, &data);
    const auto guard = ContentSet::load({base, root / "generation-seed-guard"}, &data);
    clockSchedule(content, initial, decline, guard);
    scheduled(data, base, root);
    scheduledNoOffer(data, base, root);
    const auto pairedHome = root / "paired-generation-profiles";
    fs::copy(home, pairedHome, fs::copy_options::recursive);
    pairedGeneration(content, initial, pairedHome);
    emptySingleFilePool(content, initial, source, root);
    scheduledTargetWithBypasses(content, initial, root / "bypass-profiles");
    generationAtSecurityReset(content, initial, root);
    scheduledSameOwnerFileBirth(content, initial, source, root);
    verifyWarmupStarterRedraw(content, initial, source, root);
    nativeFileDeclines(content, initial, source);
    indexedCompanies(content, initial, source);
    {
        auto input = initial;
        auto &companies = input.companyWorld->companies;
        companies[0].type = 3;
        companies[1].type = 0;
        auto duplicate = companies.front();
        duplicate.publicHost = std::exchange(companies[1].publicHost, {});
        duplicate.name = "bank:" + duplicate.publicHost;
        duplicate.repeatedName = companies.front().name;
        input.companyWorld->computers[2].company = duplicate.name;
        companies.push_back(std::move(duplicate));
        input.companyWorld->computers[3].running = false;
        input.randomSeed = 8;
        input.validate(content);

        MissionGeneration rule(content);
        for (const bool deletion : {false, true}) {
            require(rule.starter(input, deletion, source).sameWorld(input),
                    "Starter consumed draws when every eligible employer had the target's owner name");
        }
    }
    {
        auto input = initial;
        input.companyWorld->computers[3].running = false;
        input.randomSeed = 8;
        const auto before = encodeSessionRecord(input, content);
        auto afterRedraw = input;
        SessionRandom rng(input.randomSeed);
        require(scaled(rng, 2) == 0 && scaled(rng, 1) == 0, "Starter fixture did not draw a same-owner pair");
        afterRedraw.randomSeed = rng.state();
        MissionGeneration rule(content);
        for (const bool deletion : {false, true}) {
            const auto result = rule.starter(input, deletion, source);
            require(result.sameWorld(rule.starter(afterRedraw, deletion, source)) &&
                        result.missionBoard->offers.size() == 1 && encodeSessionRecord(input, content) == before,
                    "Starter skipped either redraw, retried the constructor, or changed the source world");
            const auto &offer = result.missionBoard->offers.front();
            require(offer.date == input.date && offer.minimumRating == 2 &&
                        offer.acceptRating >= static_cast<std::int32_t>(offer.mission.difficulty) &&
                        offer.mission.type == (deletion ? 2u : 1u) && offer.mission.target == Test::companyInternal &&
                        offer.mission.contact == "jobs@Another",
                    "Starter did not keep the single-file terms and override the viewing rank");
            (void)summary(result, content);
        }
    }
    for (const auto seed : {1u, 12345u, UINT32_MAX, 0xabcdef01u, 314159u, 1450u, 2022u}) {
        auto input = initial; input.randomSeed = seed;
        const auto before = encodeSessionRecord(input, content);
        const auto generated = initialOffers(content, input);
        require(encodeSessionRecord(input, content) == before, "Generation mutated its input");
        auto saved = generated;
        const auto bytes = encodeSessionRecord(saved, content);
        require(encodeSessionRecord(decodeSessionRecord(bytes, profile, content), content) == bytes,
                "Generated file/offer facts changed on record reload");
        std::cout << Json{{"input", seed}, {"date", input.date}, {"occupied", locations(input)}, {"result", summary(generated, content)}} << '\n';
    }
    for (const bool connected : {false, true})
        for (const auto seed : {4u, 10u, 12u, 35u, 37u, 50u, 21u, 72u, 295u, 419u}) {
            auto input = initial; input.randomSeed = seed;
            input.connected = connected;
            if (connected) input.route.push_back("10.20.30.43");
            const auto before = encodeSessionRecord(input, content);
            MissionGeneration generation(content);
            const auto generated = generation.generate(input,false,&source);
            require(generation.nextDeadline(input.date) == input.date + 43200 &&
                        encodeSessionRecord(input, content) == before, "Default live cadence or candidate isolation differs");
            std::cout << Json{{"input", seed}, {"date", input.date}, {"occupied", locations(input)}, {"live", true},
                {"connected", connected ? Json("10.20.30.43") : Json(nullptr)},
                {"result", summary(generated, content)}} << '\n';
        }
    for (const auto seed : {4u, 12u, 21u, 72u}) {
        for (const bool connected : {false, true}) {
            auto input = initial; input.randomSeed = seed;
            input.connected = connected;
            if (connected) input.route.push_back("10.20.30.43");
            auto &bank = *std::ranges::find(input.hosts, std::string("10.20.30.43"), &SessionHost::address)->files;
            bank = FileBank(16);
            const auto removed = bank.insert({"removed", 1, 3}, 0);
            require(removed && bank.insert({"background", 1, 2}, 8) && bank.erase(*removed), "Cannot create sparse bank");
            const auto before = encodeSessionRecord(input, content);
            const auto generated = MissionGeneration(content).generate(input,false,&source);
            require(encodeSessionRecord(input, content) == before, "Sparse generation changed its source");
            std::cout << Json{{"input", seed}, {"date", input.date}, {"occupied", locations(input)}, {"live", true}, {"sparse", true},
                {"connected", connected ? Json("10.20.30.43") : Json(nullptr)},
                {"result", summary(generated, content)}} << '\n';
        }
    }
    {
        auto unavailableSource=initial;unavailableSource.randomSeed=8;
        const auto before=encodeSessionRecord(unavailableSource,content);MissionGeneration generation(content);
        rejects([&]{(void)generation.generate(unavailableSource);});
        require(encodeSessionRecord(unavailableSource,content)==before,"Missing ALL resources changed a standalone input");
    }
    auto unknown = initial; unknown.companyWorld.reset();
    // Hosts may remain known independently of canonical company facts.
    const auto unchanged = initialOffers(content, unknown);
    require(encodeSessionRecord(unchanged, content) == encodeSessionRecord(unknown, content),
            "Unknown world generated guessed targets or consumed RNG");
    auto unavailable = initial;
    for (auto &computer : unavailable.companyWorld->computers) computer.running = false;
    const auto recovered = initialOffers(content, unavailable);
    require(recovered.companyWorld->computers.size() > unavailable.companyWorld->computers.size() &&
        std::ranges::any_of(recovered.missionBoard->offers, [](const auto &offer) { return offer.mission.allFileTheft.has_value(); }),
        "Empty target pool did not create a target and resume generation");
    auto open = initial;
    open.randomSeed = 12345;
    const auto openJobs = initialOffers(content, open);
    auto privateWorld = open;
    for (auto &computer : privateWorld.companyWorld->computers)
        if (computer.security.type == 2) computer.externallyOpen = false;
    const auto privateJobs = initialOffers(content, privateWorld);
    require(!openJobs.missionBoard->offers.empty() && privateJobs.missionBoard == openJobs.missionBoard &&
                privateJobs.randomSeed == openJobs.randomSeed,
            "Generator filtered private targets despite supported company relay admission");
    const auto custom = ContentSet::load({base, root / "custom"}, &data);
    const auto altered = initialOffers(custom, initial);
    require(altered.missionBoard->offers.size() == 1 && altered.missionBoard->offers[0].mission.payment == 777 &&
                altered.missionBoard->offers[0].minimumRating == 0 &&
                altered.missionBoard->offers[0].mission.data == "Lua-owned-brief" &&
                altered.missionBoard->offers[0].mission.contactTerms &&
                altered.missionBoard->offers[0].mission.contactTerms->maximumPayment == 809 &&
                altered.findHost("10.20.30.43")->files->at(0)->data.size == 3 &&
                altered.findHost("10.20.30.43")->files->memory().size() == 8,
            "Custom generation fell back or separated the file from its offer");
    const auto multiple = ContentSet::load({base, root / "multiple-features"}, &data);
    const auto latest = initialOffers(multiple, initial);
    require(latest.missionBoard->offers.size() == 1 && latest.missionBoard->offers[0].mission.payment == 777,
            "Multiple generation feature declarations did not select the newest bindings");
    const auto deletion = ContentSet::load({base, root / "custom-deletion"}, &data);
    const auto deletionWorld = initialOffers(deletion, initial);
    require(deletionWorld.missionBoard->offers.size() == 1 &&
                deletionWorld.missionBoard->offers.front().mission.type == 2 &&
                deletionWorld.missionBoard->offers.front().mission.payment == 777 &&
                deletionWorld.findHost("10.20.30.43")->files->at(0)->data.title == "Lua-owned-brief",
            "Selected Lua objective type was discarded or changed to theft");
    const auto encrypted = ContentSet::load({base, root / "custom-encrypted"}, &data);
    const auto encryptedWorld = initialOffers(encrypted, initial);
    require(encryptedWorld.findHost("10.20.30.43")->files->at(0)->data.encrypted == 17,
            "C++ imposed the default encryption cap on selected content");
    const auto encryptedBytes = encodeSessionRecord(encryptedWorld, encrypted);
    require(encodeSessionRecord(decodeSessionRecord(encryptedBytes, profile, encrypted), encrypted) == encryptedBytes,
            "Authored encryption metadata changed on record roundtrip");
    auto exhausted = initial;
    exhausted.missionBoard->nextMissionId = std::uint64_t(UINT32_MAX) + 1;
    const auto exhaustedBefore = encodeSessionRecord(exhausted, custom);
    rejects([&] { (void)initialOffers(custom, exhausted); });
    require(encodeSessionRecord(exhausted, custom) == exhaustedBefore,
            "Exhausted mission IDs left file/capacity/RNG changes");
    auto full = initial;
    auto &fullBank = *std::ranges::find(full.hosts, std::string("10.20.30.43"), &SessionHost::address)->files;
    fullBank = FileBank(8);
    for (unsigned i = 0; i < FileBank::maxFiles; ++i)
        require(fullBank.insert(FileData{"background-" + std::to_string(i), 1, 0}).has_value(),
                "Cannot fill target entry capacity");
    const auto fullBefore = encodeSessionRecord(full, custom);
    rejects([&] { (void)initialOffers(custom, full); });
    require(encodeSessionRecord(full, custom) == fullBefore, "Full target left an orphan offer or consumed RNG");
    for (const auto name : {"late-error", "budget", "module-host", "bad-title", "bad-bank", "bad-target",
                           "bad-date", "bad-catalog", "bad-signature", "no-feature", "old-feature", "bad-kind", "bad-move", "facts-error",
                           "bad-encryption-negative", "bad-encryption-overflow", "old-command"}) {
        if (std::string_view(name) == "bad-signature" || std::string_view(name) == "old-feature") {
            rejects([&] { (void)ContentSet::load({base, root / name}, &data); });
            continue;
        }
        const auto changed = ContentSet::load({base, root / name}, &data);
        const auto before = encodeSessionRecord(initial, changed);
        rejects([&] { (void)initialOffers(changed, initial); });
        require(encodeSessionRecord(initial, changed) == before, "Failed generation published files, IDs or RNG");
    }
    auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { (void)initialOffers(content, initial, cancelled); });
    auto connected = initial;
    connected.connected = true; connected.route.push_back("10.20.30.41");
    rejects([&] { (void)initialOffers(content, connected); });
    const SessionStorage storage(home);
    const auto factory = [&](ScriptCancellation) { auto created = initial; created.generation = 0; return created; };
    const auto failing = ContentSet::load({base, root / "late-error"}, &data);
    rejects([&] { (void)prepareSession(storage, failing, profile, factory); });
    require(!storage.load(profile, custom), "Failed new-world generation wrote a record");
    auto opening = prepareSession(storage, custom, profile, factory);
    require(opening.state()->missionBoard->offers.size() == 1 &&
                opening.state()->findHost("10.20.30.43")->files->at(0)->data.title == "Lua-owned-brief",
            "New-session preparation omitted generation");
    GameSession session;
    session.publish(opening, custom);
    auto restored = prepareSession(storage, failing, profile, {});
    require(restored.state()->missionBoard == session.state()->missionBoard &&
                restored.state()->randomSeed == session.state()->randomSeed &&
                *restored.state()->findHost("10.20.30.43")->files == *session.state()->findHost("10.20.30.43")->files,
            "Restore activated failing generation or changed generated state");
    auto empty = *session.state(); empty.missionBoard->offers.clear(); storage.save(empty, custom);
    auto emptyRestore = prepareSession(storage, failing, profile, {});
    require(emptyRestore.state()->missionBoard->offers.empty(), "Known-empty saved board was refilled");
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if(argc==7||argc==8) {
            const bool deletion=fs::path(argv[4])=="--all-delete-dispatch";
            require(deletion||fs::path(argv[4])=="--all-dispatch","Unknown generation mode");
            if(argc==8)Debug::configure({3,
                (std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing))|
                (std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Mission))});
            dispatchAll(argv[1],argv[2],argv[3],fs::path(argv[5]).string(),fs::path(argv[6]).string(),deletion);return 0;
        }
        if (argc != 4) return 2;
        run(argv[1], argv[2], argv[3]); return 0;
    } catch (const std::exception &error) { std::cerr << "Mission generation: " << error.what() << '\n'; return 1; }
}
