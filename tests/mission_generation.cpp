// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_generation.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "company_world_fixture.h"
#include <algorithm>
#include <iostream>
#include <source_location>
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
    const Image mask{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)};
    auto state = createSession(content, profile, mask, SessionRandom(12345));
    Test::addCompanyWorld(state);
    auto company = state.companyWorld->companies[0];
    company.name = "Another Company"; company.mailbox = "jobs@Another"; company.publicHost = "10.20.30.42";
    state.companyWorld->companies.push_back(company);
    for (unsigned i = 0; i < 2; ++i) {
        auto computer = state.companyWorld->computers[i];
        computer.address = i ? "10.20.30.43" : "10.20.30.42";
        computer.name = i ? "Another Internal" : "Another Public";
        computer.company = company.name;
        auto host = *state.findHost(i ? Test::companyInternal : Test::companyPublic);
        host.address = computer.address;
        host.name.arguments["company"] = company.name;
        host.owner.arguments["company"] = company.name;
        state.hosts.push_back(std::move(host));
        state.companyWorld->computers.push_back(std::move(computer));
    }
    for (auto &host : state.hosts) if (host.files && state.findComputer(host.address)) host.files = FileBank(0);
    state.generation = 1;
    state.validate(content);
    return state;
}
Json summary(const SessionState &state, const ContentSet &content) {
    Json offers = Json::array(), banks = Json::array();
    for (const auto &offer : state.missionBoard->offers) {
        const auto &m = offer.mission;
        require(m.contactTerms && !m.contactTerms->targetInformation && !m.contactTerms->securityInformation,
                "Generated offer omitted its selected Contact facts");
        offers.push_back({{"id", m.id}, {"type", m.type}, {"target", m.target}, {"title", m.data}, {"contact", m.contact},
            {"payment", m.payment}, {"maximum", m.contactTerms->maximumPayment}, {"difficulty", m.difficulty}, {"minimum", offer.minimumRating},
            {"accept", offer.acceptRating}, {"date", offer.date},
            {"description", formatSessionText(content, "en", m.description)}});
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
    return {{"seed", state.randomSeed}, {"next", state.missionBoard->nextMissionId},
        {"offers", offers}, {"banks", banks}};
}
void clockSchedule(const ContentSet &content, const SessionState &initial) {
    const auto seeded = prepareWorldSchedule(content, initial, true);
    require(seeded.worldSchedule->events.front().kind == WorldEventKind::MissionGeneration &&
                seeded.worldSchedule->events.front().date == initial.date && seeded.randomSeed == initial.randomSeed,
            "New-world generation did not use selected opening phase");
    auto older = initial;
    older.worldSchedule.emplace();
    older.worldSchedule->insert(WorldEventKind::LoanInterest, *older.loanInterestNext);
    const auto upgraded = prepareWorldSchedule(content, older, false);
    const auto generation = std::ranges::find(upgraded.worldSchedule->events, WorldEventKind::MissionGeneration, &WorldEvent::kind);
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
        state.worldSchedule->insert(WorldEventKind::LoanInterest, deadline);
        state.worldSchedule->insert(WorldEventKind::MissionGeneration, deadline + 1000);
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
    state.worldSchedule->insert(WorldEventKind::MissionGeneration, start + 10);
    state.worldSchedule->insert(WorldEventKind::LoanInterest, start + 10);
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
    require(due.size() == 2 && due[0].kind == WorldEventKind::MissionGeneration &&
                due[1].kind == WorldEventKind::LoanInterest, "Equal-date insertion order changed");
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
        state.worldSchedule->insert(WorldEventKind::MissionGeneration, first);
        state.worldSchedule->insert(WorldEventKind::LoanInterest, first);
        state.worldSchedule->insert(WorldEventKind::OfferExpiry, first + 5 * 2592000);
        state.worldSchedule->insert(WorldEventKind::SecurityReset, first + 6 * 2592000);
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
        require(events.size() == 4 && events[0] == WorldEvent{WorldEventKind::MissionGeneration, first + 20, 7} &&
                    events[1] == WorldEvent{WorldEventKind::LoanInterest, first + 2592000, 6},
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
    {
        auto token = std::make_shared<std::atomic_bool>(false);
        MissionGeneration stopped(content, token);
        token->store(true);
        rejects([&] { (void)stopped.generate(initial); });
        token->store(false);
        rejects([&] { (void)stopped.nextDeadline(initial.date); });
    }
    clockSchedule(content, initial);
    scheduled(data, base, root);
    for (const auto seed : {1u, 12345u, UINT32_MAX, 0xabcdef01u, 314159u, 1450u, 2022u}) {
        auto input = initial; input.randomSeed = seed;
        const auto before = encodeSessionRecord(input, content);
        const auto generated = prepareInitialMissionOffers(content, input);
        require(encodeSessionRecord(input, content) == before, "Generation mutated its input");
        auto saved = generated;
        const auto bytes = encodeSessionRecord(saved, content);
        require(encodeSessionRecord(decodeSessionRecord(bytes, profile, content), content) == bytes,
                "Generated file/offer facts changed on record reload");
        std::cout << Json{{"input", seed}, {"date", input.date}, {"result", summary(generated, content)}} << '\n';
    }
    for (const bool connected : {false, true})
        for (const auto seed : {4u, 10u, 12u, 35u, 37u, 50u, 21u, 72u, 295u, 419u}) {
            auto input = initial; input.randomSeed = seed;
            input.connected = connected;
            if (connected) input.route.push_back("10.20.30.43");
            const auto before = encodeSessionRecord(input, content);
            MissionGeneration generation(content);
            const auto generated = generation.generate(input);
            require(generation.nextDeadline(input.date) == input.date + 43200 &&
                        encodeSessionRecord(input, content) == before, "Default live cadence or candidate isolation differs");
            std::cout << Json{{"input", seed}, {"date", input.date}, {"live", true},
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
            const auto generated = MissionGeneration(content).generate(input);
            require(encodeSessionRecord(input, content) == before, "Sparse generation changed its source");
            std::cout << Json{{"input", seed}, {"date", input.date}, {"live", true}, {"sparse", true},
                {"connected", connected ? Json("10.20.30.43") : Json(nullptr)},
                {"result", summary(generated, content)}} << '\n';
        }
    }
    auto unknown = initial; unknown.companyWorld.reset();
    // Hosts may remain known independently of canonical company facts.
    const auto unchanged = prepareInitialMissionOffers(content, unknown);
    require(encodeSessionRecord(unchanged, content) == encodeSessionRecord(unknown, content),
            "Unknown world generated guessed targets or consumed RNG");
    auto unavailable = initial;
    for (auto &computer : unavailable.companyWorld->computers) computer.running = false;
    require(prepareInitialMissionOffers(content, unavailable).missionBoard->offers.empty(),
            "Unavailable population manufactured a job");
    auto open = initial;
    open.randomSeed = 12345;
    const auto openJobs = prepareInitialMissionOffers(content, open);
    auto privateWorld = open;
    for (auto &computer : privateWorld.companyWorld->computers)
        if (computer.security.type == 2) computer.externallyOpen = false;
    const auto privateJobs = prepareInitialMissionOffers(content, privateWorld);
    require(!openJobs.missionBoard->offers.empty() && privateJobs.missionBoard == openJobs.missionBoard &&
                privateJobs.randomSeed == openJobs.randomSeed,
            "Generator filtered private targets despite supported company relay admission");
    const auto custom = ContentSet::load({base, root / "custom"}, &data);
    const auto altered = prepareInitialMissionOffers(custom, initial);
    require(altered.missionBoard->offers.size() == 1 && altered.missionBoard->offers[0].mission.payment == 777 &&
                altered.missionBoard->offers[0].minimumRating == 0 &&
                altered.missionBoard->offers[0].mission.data == "Lua-owned-brief" &&
                altered.findHost("10.20.30.43")->files->at(0)->data.size == 3 &&
                altered.findHost("10.20.30.43")->files->memory().size() == 8,
            "Custom generation fell back or separated the file from its offer");
    const auto deletion = ContentSet::load({base, root / "custom-deletion"}, &data);
    const auto deletionWorld = prepareInitialMissionOffers(deletion, initial);
    require(deletionWorld.missionBoard->offers.size() == 1 &&
                deletionWorld.missionBoard->offers.front().mission.type == 2 &&
                deletionWorld.missionBoard->offers.front().mission.payment == 777 &&
                deletionWorld.findHost("10.20.30.43")->files->at(0)->data.title == "Lua-owned-brief",
            "Selected Lua objective type was discarded or changed to theft");
    const auto encrypted = ContentSet::load({base, root / "custom-encrypted"}, &data);
    const auto encryptedWorld = prepareInitialMissionOffers(encrypted, initial);
    require(encryptedWorld.findHost("10.20.30.43")->files->at(0)->data.encrypted == 17,
            "C++ imposed the default encryption cap on selected content");
    const auto encryptedBytes = encodeSessionRecord(encryptedWorld, encrypted);
    require(encodeSessionRecord(decodeSessionRecord(encryptedBytes, profile, encrypted), encrypted) == encryptedBytes,
            "Authored encryption metadata changed on record roundtrip");
    auto exhausted = initial;
    exhausted.missionBoard->nextMissionId = std::uint64_t(UINT32_MAX) + 1;
    const auto exhaustedBefore = encodeSessionRecord(exhausted, custom);
    rejects([&] { (void)prepareInitialMissionOffers(custom, exhausted); });
    require(encodeSessionRecord(exhausted, custom) == exhaustedBefore,
            "Exhausted mission IDs left file/capacity/RNG changes");
    auto full = initial;
    auto &fullBank = *std::ranges::find(full.hosts, std::string("10.20.30.43"), &SessionHost::address)->files;
    fullBank = FileBank(8);
    for (unsigned i = 0; i < FileBank::maxFiles; ++i)
        require(fullBank.insert(FileData{"background-" + std::to_string(i), 1, 0}).has_value(),
                "Cannot fill target entry capacity");
    const auto fullBefore = encodeSessionRecord(full, custom);
    rejects([&] { (void)prepareInitialMissionOffers(custom, full); });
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
        rejects([&] { (void)prepareInitialMissionOffers(changed, initial); });
        require(encodeSessionRecord(initial, changed) == before, "Failed generation published files, IDs or RNG");
    }
    auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { (void)prepareInitialMissionOffers(content, initial, cancelled); });
    auto connected = initial;
    connected.connected = true; connected.route.push_back("10.20.30.41");
    rejects([&] { (void)prepareInitialMissionOffers(content, connected); });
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
        if (argc != 4) return 2;
        run(argv[1], argv[2], argv[3]); return 0;
    } catch (const std::exception &error) { std::cerr << "Mission generation: " << error.what() << '\n'; return 1; }
}
