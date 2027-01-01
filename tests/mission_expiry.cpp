// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "session_record_frame.h"
#include "game/mission_expiry.h"
#include "game/game_session.h"
#include "game/game_date.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "company_world_fixture.h"
#include "loan_interest_fixture.h"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr std::uint32_t day = 86400, week = 7 * day;

WorldEvent expectedExpiry(std::uint32_t date, std::uint64_t sequence) {
    return {.kind = WorldEventKind::Pack, .date = date, .sequence = sequence,
            .pack = PackEvent{"hacker-elite", "offer-expiry", "", true}};
}
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected expiry rejection");
}
void write(const fs::path &path, const std::vector<std::uint8_t> &bytes) {
    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    output.close(); require(!output.fail(), "Cannot write expiry expectations");
}
std::vector<std::uint32_t> ids(const SessionState &state) {
    std::vector<std::uint32_t> result;
    for (const auto &offer : state.missionBoard->offers) result.push_back(offer.mission.id);
    return result;
}
const SessionComputer &logComputer(const SessionState &state) {
    return *state.findComputer(Test::companyInternal);
}
void seedHousekeeping(SessionState &state, std::uint32_t now, bool custom = false) {
    const auto logAge = (custom ? 1 : 40) * day;
    const auto newsAge = (custom ? 2 : 30) * day;
    const auto log = [](std::uint32_t date, const char *owner) {
        return AccessLog{date, Test::companyPublic, owner, 1, 0, {}};
    };
    const auto boundary = log(now - logAge, "Log at age limit");
    const auto old = log(now - logAge - 1, "Old log");
    const auto current = log(now - 60, "Current log");
    auto &computers = state.companyWorld->computers;
    auto bank = std::ranges::find(computers, Test::companyInternal, &SessionComputer::address);
    bank->logs = AccessLogBank::restore({{boundary, old}, {old, current}, {{}, current}, {}, {current, current}});
    const auto report = [](std::uint32_t date, const char *headline) {
        return SessionNews{date, 0, "", "", std::string(headline)};
    };
    state.news = std::vector{
        report(now - newsAge - 60, "First report"),
        report(now - newsAge - 1, "Old report"),
        report(now - newsAge, "Report at age limit"),
        report(now - 60, "Current report")};
}
void verifyHousekeeping(const fs::path &root, const SessionState &state, bool custom, bool first) {
    const auto source = Detail::readFile(root / "board_housekeeping.lua", 65536);
    const auto &entries = logComputer(state).logs->entries();
    const auto &news = *state.news;
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    const auto index = [](Args args) { return static_cast<std::size_t>(std::get<std::int64_t>(args[0])) - 1; };
    ScriptProgram suite(std::string(source.begin(), source.end()), "board_housekeeping.lua", {
        {"log_count", {}, Integer, [&](Args) -> std::int64_t { return entries.size(); }},
        {"visible_owner", {Integer}, String, [&](Args args) {
            const auto &entry = entries.at(index(args)).visible;
            return entry ? entry->owner : std::string{};
        }},
        {"original_owner", {Integer}, String, [&](Args args) {
            const auto &entry = entries.at(index(args)).original;
            return entry ? entry->owner : std::string{};
        }},
        {"matching_log_pair", {Integer}, Boolean, [&](Args args) {
            const auto &row = entries.at(index(args));
            return row.visible == row.original;
        }},
        {"news_count", {}, Integer, [&](Args) -> std::int64_t { return news.size(); }},
        {"headline", {Integer}, String, [&](Args args) {
            return std::get<std::string>(news.at(index(args)).headline);
        }},
    });
    const std::array<ScriptValue, 2> args{custom, first};
    std::get<std::monostate>(suite.invoke("verify", args));
}
SessionState world(const ContentSet &content, const OnboardingProfile &profile) {
    auto state = createSession(content, profile, Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    const std::array<unsigned, 5> ages{40 * day, 30 * day, 30 * day + 1, 29 * day, 50 * day};
    for (unsigned i = 0; i < ages.size(); ++i) {
        auto mission = state.missions.front(); mission.id = i + 2;
        state.missionBoard->offers.push_back({mission, state.date - ages[i], mission.details, 0, 0});
    }
    state.missionBoard->nextMissionId = 7;
    return state;
}
OnboardingProfile checkpoint(const ContentSet &content, const fs::path &home) {
    fs::create_directory(home);
    OnboardingProfile profile{{"Agent", "expiry-private-key"}, {3,true},
        OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)};
    OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create expiry profile");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    return profile;
}
void contributionDeadlines(const IcuData &data, const fs::path &base, const fs::path &root) {
    const auto content = ContentSet::load({base, root / "timed"}, &data);
    const auto home = root / "mission-deadline-profiles";
    const auto profile = checkpoint(content, home);
    const SessionStorage storage(home);
    auto opening = prepareSession(storage, content, profile, [&](ScriptCancellation token) {
        return createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                             SessionRandom(12345), token);
    });
    GameSession live;
    live.publish(opening, content);
    auto &world = *live.state();
    world.bootComplete = true;
    auto &board = *world.missionBoard;
    const auto authored = [&](std::string_view definition) {
        const auto offer = std::ranges::find_if(board.offers, [&](const auto &entry) {
            return entry.mission.definition == definition;
        });
        require(offer != board.offers.end(), "Timed mission fixture is absent");
        return *offer;
    };
    auto offer = authored("org.example.timed:relay");
    const auto lateId = authored("org.example.timed:late").mission.id;
    std::vector<std::uint32_t> ids{offer.mission.id, lateId};
    offer.mission.id = static_cast<std::uint32_t>(board.nextMissionId++);
    board.offers.push_back(offer);
    ids.push_back(offer.mission.id);
    const auto due = world.date + 5;
    const auto admissionSeed = world;
    for (const auto id : ids) assignMissionOffer(content, world, id, std::nullopt, {});
    const auto deadlines = [](const ContentSet &pack, const SessionState &state) {
        std::vector<std::uint32_t> result;
        for (const auto &event : state.worldSchedule->events)
            if (const auto assignment = missionDeadlineAssignment(pack, event)) result.push_back(*assignment);
        return result;
    };
    require(deadlines(content, world) == ids, "Lua deadline lost assignment identity or equal-time insertion order");
    for (const auto &event : world.worldSchedule->events) {
        if (!missionDeadlineAssignment(content, event)) continue;
        require(event.kind == WorldEventKind::Pack &&
                    isStatelessPackEvent(event, "hacker-elite", "mission-deadline") && event.date == due,
                "Authored deadline did not use the selected date and pack event name");
    }
    SessionMail mail(content);
    const auto paidId = ids.back();
    const auto submit = [paidId](SessionMail &recipient, const SessionState &state) {
        auto send = recipient.prepareSend(state, {"internal@Uplink.net", "Report", "Attached",
            FileData{"timed.dat", 1, 2}, {{paidId, "Timed assignment"}}}, "en");
        return recipient.prepare(send.state);
    };
    auto paid = submit(mail, world);
    ids.pop_back();
    const auto afterPayment = deadlines(content, paid.state);
    world = std::move(paid.state);
    const auto tick = [](GameSession &session, std::uint32_t now) {
        auto &state = *session.state();
        state.date = now;
        state.worldNextUpdate = now - 1;
        auto pending = session.prepareWorldUpdate();
        session.commitSecurity(pending);
    };
    tick(live, due);
    const auto atDeadline = deadlines(content, *live.state());
    const auto expectedQueue = *live.state()->worldSchedule;
    live.save(storage, content);
    const auto packed = storage.load(profile, content);
    require(packed && packed->state.worldSchedule == expectedQueue,
            "Saved pack deadlines lost their payloads, dates or insertion sequences");

    auto oldBody = nlohmann::json::parse(packed->record.begin() + 8, packed->record.end() - 4);
    for (auto &event : oldBody["state"]["world_schedule"]["events"]) {
        if (event["kind"] != "pack-stateless" || event["pack"]["owner"] != "hacker-elite" ||
            event["pack"]["name"] != "mission-deadline") continue;
        event["mission"] = std::stoul(event["pack"]["payload"].get<std::string>());
        event["kind"] = "mission-deadline";
        event.erase("pack");
    }
    const auto legacyRecord = Test::wireTextFrame(oldBody.dump());
    write(home / ("Agent.state" + std::to_string(packed->slot)), legacyRecord);

    tick(live, due + 1);
    const auto source = Detail::readFile(root / "assignment_deadline.lua", 65536);
    std::unique_ptr<ContentSet> selection;
    std::unique_ptr<GameSession> replay;
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    const auto restoreReplay = [&](const std::string &provider) {
        std::vector<fs::path> packs{base, root / "timed"};
        if (!provider.empty()) packs.push_back(root / provider);
        replay.reset();
        selection = std::make_unique<ContentSet>(ContentSet::load(packs, &data));
        auto restored = prepareSession(storage, *selection, profile, {});
        require(restored.state()->worldSchedule == expectedQueue, "Restore changed deadline dates or insertion sequences");
        replay = std::make_unique<GameSession>();
        replay->publish(restored, *selection);
    };
    bool rejectedLiveUnchanged = false;
    bool rejectedSaveUnchanged = false;
    const auto rejectedDispatch = [&] {
        auto &state = *replay->state();
        state.date = due + 1;
        state.worldNextUpdate = due;
        const auto before = encodeSessionRecord(state, *selection);
        const auto saved = storage.load(profile, *selection);
        require(saved && saved->record == legacyRecord && saved->state.worldSchedule == expectedQueue,
                "The read-only load did not select the legacy deadline fixture");

        std::string failure;
        try {
            (void)replay->prepareWorldUpdate();
        } catch (const ScriptError &error) {
            failure = error.reason == ScriptFailure::Instructions ? "instruction-limit" : "script-error";
        } catch (const std::exception &) {
            failure = "host-error";
        }
        const auto unchanged = storage.load(profile, *selection);
        rejectedLiveUnchanged = encodeSessionRecord(state, *selection) == before;
        rejectedSaveUnchanged = unchanged && unchanged->record == saved->record;
        return failure;
    };
    const auto registeredReplay = [&](const std::string &name, const std::string &payload) {
        restoreReplay("deadline-registration");
        for (auto &event : replay->state()->worldSchedule->events) {
            if (!missionDeadlineAssignment(*selection, event)) continue;
            event.pack->owner = "org.example.flow";
            event.pack->name = name;
            if (!payload.empty()) event.pack->payload = payload;
        }
    };
    ScriptProgram suite(std::string(source.begin(), source.end()), "assignment_deadline.lua", {
        {"postponed_deadline", {}, Integer, [&](Args) -> ScriptValue {
            const auto custom = ContentSet::load({base, root / "timed", root / "deadline-postponed"}, &data);
            auto candidate = admissionSeed;
            assignMissionOffer(custom, candidate, ids.front(), std::nullopt, {});
            candidate.generation = 1;
            const auto restored = decodeSessionRecord(encodeSessionRecord(candidate, custom), profile, custom);
            const auto &events = restored.worldSchedule->events;
            const auto deadline = std::ranges::find_if(events, [&](const auto &event) {
                return missionDeadlineAssignment(custom, event) == ids.front();
            });
            require(deadline != events.end(), "The selected scheduler lost its deadline after reload");
            return std::int64_t(deadline->date - restored.date);
        }},
        {"failed_scheduling_unchanged", {}, Boolean, [&](Args) -> ScriptValue {
            const auto custom = ContentSet::load({base, root / "timed", root / "deadline-schedule-error"}, &data);
            auto candidate = admissionSeed;
            try {
                assignMissionOffer(custom, candidate, ids.front(), std::nullopt, {});
            } catch (const ScriptError &) {
                return candidate.sameWorld(admissionSeed);
            }
            return false;
        }},
        {"paid_count", {}, Integer, [&](Args) { return std::int64_t(paid.completed); }},
        {"unpaid_deadlines_preserved", {}, Boolean, [&](Args) { return afterPayment == ids; }},
        {"deadline_order_preserved", {}, Boolean, [&](Args) { return atDeadline == ids; }},
        {"replay", {String}, Nil, [&](Args args) -> ScriptValue {
            restoreReplay(std::get<std::string>(args[0]));
            tick(*replay, due + 1);
            return {};
        }},
        {"reject_replay", {String}, String, [&](Args args) -> ScriptValue {
            restoreReplay(std::get<std::string>(args[0]));
            return rejectedDispatch();
        }},
        {"replay_registered", {}, Boolean, [&](Args) -> ScriptValue {
            restoreReplay("deadline-registration");
            auto candidate = admissionSeed;
            for (const auto id : ids) assignMissionOffer(*selection, candidate, id, std::nullopt, {});
            assignMissionOffer(*selection, candidate, paidId, std::nullopt, {});
            auto duplicate = candidate;
            duplicate.worldSchedule->insertPack(due, Test::basePackEvent("mission-deadline", std::to_string(ids.front())));
            rejects([&] { duplicate.validate(*selection); });

            SessionMail customMail(*selection);
            const auto abandoned = customMail.prepareAbandonment(candidate, paidId);
            auto completed = submit(customMail, candidate);
            completed.state.generation = 1;
            auto restored = decodeSessionRecord(encodeSessionRecord(completed.state, *selection), profile, *selection);
            const bool cleanup = completed.completed == 1 && deadlines(*selection, abandoned.state) == ids &&
                deadlines(*selection, restored) == ids &&
                std::ranges::count_if(restored.worldSchedule->events, [](const auto &event) {
                    return isStatelessPackEvent(event, "org.example.flow", "registered");
                }) == std::ssize(ids);
            *replay->state() = std::move(restored);
            tick(*replay, due + 1);
            return cleanup;
        }},
        {"reject_unregistered", {}, String, [&](Args) -> ScriptValue {
            registeredReplay("unregistered", "");
            return rejectedDispatch();
        }},
        {"reject_malformed_deadline", {}, Nil, [&](Args) -> ScriptValue {
            registeredReplay("registered", "01");
            rejects([&] { replay->state()->validate(*selection); });
            return {};
        }},
        {"live_unchanged", {}, Boolean, [&](Args) { return rejectedLiveUnchanged; }},
        {"save_unchanged", {}, Boolean, [&](Args) { return rejectedSaveUnchanged; }},
        {"pending_deadlines", {}, Integer, [&](Args) -> std::int64_t { return deadlines(*selection, *replay->state()).size(); }},
        {"assignment_count", {}, Integer, [&](Args) -> std::int64_t { return replay->state()->missions.size(); }},
        {"late_assignment_active", {}, Boolean, [&](Args) {
            const auto &missions = replay->state()->missions;
            return std::ranges::find(missions, lateId, &SessionMission::id) != missions.end();
        }},
        {"matches_live", {}, Boolean, [&](Args) { return replay->state()->sameWorld(*live.state()); }},
        {"save_and_reopen", {}, Boolean, [&](Args) {
            replay->save(storage, *selection);
            auto settled = prepareSession(storage, *selection, profile, {});
            return settled.state()->sameWorld(*replay->state()) && deadlines(*selection, *settled.state()).empty();
        }},
    });
    std::get<std::monostate>(suite.invoke("run"));
}

void boundaries(const IcuData &data, const fs::path &base, const fs::path &root) {
    const auto content = ContentSet::load({base}, &data);
    auto profile = checkpoint(content, root / "boundaries");
    auto state = world(content, profile); state.generation = 1;
    const auto before = encodeSessionRecord(state, content);
    MissionExpiry rule(content);
    auto expected = state;
    std::erase_if(expected.missionBoard->offers, [](const auto &offer) { return offer.mission.id == 4 || offer.mission.id == 6; });
    require(encodeSessionRecord(rule.expire(state).state, content) == encodeSessionRecord(expected, content) &&
                encodeSessionRecord(state, content) == before, "Native age boundary, first-entry exception or isolation differs");
    for (const auto name : {"custom", "silent"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        auto input = world(selected, profile); input.generation = 1;
        const auto result = MissionExpiry(selected).expire(input).state;
        require(std::string_view(name) == "silent" ? ids(result) == ids(input) : ids(result).empty(),
                "Custom expiry fell back or could not remove the first entry");
        auto preserved = input; preserved.missionBoard->offers = result.missionBoard->offers;
        require(encodeSessionRecord(result, selected) == encodeSessionRecord(preserved, selected),
                "Expiry changed Data, assigned missions, IDs, queue, RNG or economic state");
    }
    auto aged = world(content, profile);
    aged.generation = 1;
    Test::addCompanyWorld(aged);
    seedHousekeeping(aged, aged.date);
    const auto agedBefore = encodeSessionRecord(aged, content);
    const auto agedResult = rule.expire(aged);
    verifyHousekeeping(root, agedResult.state, false, true);
    require(agedResult.logsChanged && agedResult.state.randomSeed == aged.randomSeed &&
                !agedResult.state.findComputer(Test::companyPublic)->logs &&
                encodeSessionRecord(aged, content) == agedBefore, "Housekeeping inferred a bank or changed live facts");
    auto fullArchive = aged;
    fullArchive.news->resize(4096, aged.news->at(1));
    const auto fullResult = rule.expire(fullArchive);
    require(fullResult.state.news && fullResult.state.news->size() == agedResult.state.news->size(),
            "Full archive did not fit the expiry rule's execution limits");
    const auto legacy = ContentSet::load({base, root / "silent"}, &data);
    require(MissionExpiry(legacy).expire(aged).state.sameWorld(aged), "A legacy expiry provider enabled housekeeping");
    for (const auto name : {"late-error", "duplicate", "assigned", "bad-index", "module-host", "budget", "wrong",
                            "duplicate-logs", "duplicate-news", "duplicate-news-index", "invalid-news-index",
                            "mixed-news-selection"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        auto input = world(selected, profile); input.generation = 1;
        input.news = aged.news;
        const auto original = encodeSessionRecord(input, selected);
        MissionExpiry invalid(selected);
        rejects([&] { (void)invalid.expire(input); });
        rejects([&] { (void)invalid.expire(input); });
        require(!invalid.checkActive() && encodeSessionRecord(input, selected) == original,
                "Failed expiry published, retried or fell back");
    }
    for (const auto name : {"cadence-error", "cadence-large"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        MissionExpiry invalid(selected);
        rejects([&] { (void)invalid.nextDeadline(state.date); });
        require(!invalid.checkActive(), "Invalid cadence stayed active");
    }
    for (const auto name : {"feature", "signature", "schema"}) {
        rejects([&] {
            const auto selected = ContentSet::load({base, root / name}, &data);
            MissionExpiry invalid(selected);
        });
    }
    auto token = std::make_shared<std::atomic_bool>(false);
    MissionExpiry cancelled(content, token);
    token->store(true);
    rejects([&] { (void)cancelled.expire(state); });
    require(!cancelled.checkActive(), "Cancelled expiry stayed active");
    auto seeded = state;
    seeded.date = *seeded.loanInterestNext = GameDate::fromFields({2010, 3, 24, 0, 0, 0})->seconds();
    const auto recent = GameDate::fromFields({2010, 4, 1, 1, 1, 1})->seconds();
    Test::addCompanyWorld(seeded);
    const auto schedule = prepareWorldSchedule(content, seeded, true);
    require(schedule.worldSchedule->events == std::vector<WorldEvent>{
                {.kind = WorldEventKind::Pack, .date = seeded.date, .sequence = 1,
                 .pack = PackEvent{"hacker-elite", "mission-generation", "", true}},
                {.kind = WorldEventKind::Pack, .date = seeded.date, .sequence = 2,
                 .pack = PackEvent{"hacker-elite", "security-reset", "", true}},
                {.kind = WorldEventKind::Pack, .date = seeded.date, .sequence = 3,
                 .pack = PackEvent{"hacker-elite", "mission-due-check", "", true}},
                expectedExpiry(seeded.date, 5), {.kind = WorldEventKind::Pack, .date = seeded.date, .sequence = 6,
                 .pack = PackEvent{"hacker-elite", "loan-interest", "", true}},
                {.kind = WorldEventKind::Pack, .date = recent, .sequence = 4,
                 .pack = PackEvent{"hacker-elite", "recent-hack-check", "", true}}},
            "Opening event order differs from types 2/3/4/5/8/9");
    auto older = seeded;
    older.worldSchedule.emplace();
    older.worldSchedule->insertPack(older.date, Test::basePackEvent("loan-interest"));
    older.worldSchedule->insertPack(older.date + 3600, Test::basePackEvent("mission-generation"));
    const auto upgraded = prepareWorldSchedule(content, older, false);
    require(upgraded.worldSchedule->events == std::vector<WorldEvent>{
                {.kind = WorldEventKind::Pack, .date = older.date, .sequence = 1,
                 .pack = PackEvent{"hacker-elite", "loan-interest", "", true}},
                {.kind = WorldEventKind::Pack, .date = older.date + 3600, .sequence = 2,
                 .pack = PackEvent{"hacker-elite", "mission-generation", "", true}},
                {.kind = WorldEventKind::Pack, .date = older.date + 28800, .sequence = 3,
                 .pack = PackEvent{"hacker-elite", "security-reset", "", true}},
                {.kind = WorldEventKind::Pack, .date = older.date + day, .sequence = 4,
                 .pack = PackEvent{"hacker-elite", "mission-due-check", "", true}},
                expectedExpiry(older.date + week, 6),
                {.kind = WorldEventKind::Pack, .date = recent, .sequence = 5,
                 .pack = PackEvent{"hacker-elite", "recent-hack-check", "", true}}} &&
                upgraded.randomSeed == older.randomSeed &&
                upgraded.missionBoard == older.missionBoard, "Missing expiry reseeded known events or changed world facts");
}
void verifyScheduledOffer(const fs::path &root, const ContentSet &content, const SessionState &state, bool custom) {
    const auto source = Detail::readFile(root / "scheduled_offer.lua", 65536);
    const auto &offer = state.missionBoard->offers.at(0).mission;
    const auto &contact = offer.contactTerms.value();
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    ScriptProgram suite(std::string(source.begin(), source.end()), "scheduled_offer.lua", {
        {"payment", {}, Integer, [&](Args) -> std::int64_t { return offer.payment; }},
        {"maximum_payment", {}, Integer, [&](Args) -> std::int64_t { return contact.maximumPayment; }},
        {"answer", {}, String, [&](Args) {
            return contact.moneyReason ? formatSessionText(content, "en", *contact.moneyReason) : std::string{};
        }},
        {"answer_producer", {}, String, [&](Args) {
            return contact.moneyReason ? contact.moneyReason->behavior : std::string{};
        }},
    });
    const std::array<ScriptValue, 1> args{custom};
    std::get<std::monostate>(suite.invoke("verify", args));
}
void joint(const IcuData &data, const fs::path &base, const fs::path &root) {
    for (const std::string_view name : {"joint", "joint-inherited", "joint-registered", "joint-unregistered",
                                       "joint-legacy", "joint-staged-compat", "joint-selected-compat",
                                       "joint-v1-selected-compat", "joint-compat-contact-error", "joint-error",
                                       "joint-cadence-error", "joint-generation-error", "joint-incomplete",
                                       "joint-contact-error", "joint-flow-incomplete", "joint-flow-failed"}) {
        const bool unregistered = name == "joint-unregistered";
        const bool customEvent = name == "joint-registered" || unregistered;
        const bool registrationFixture = customEvent || name == "joint-inherited";
        const auto content = ContentSet::load({base, root / (registrationFixture ? "joint-registration" : name)}, &data);
        const auto home = root / (std::string(name) + "-profiles");
        const auto profile = checkpoint(content, home);
        SessionStorage storage(home);
        auto opening = prepareSession(storage, content, profile, [&](ScriptCancellation) {
            auto state = world(content, profile);
            Test::addCompanyWorld(state);
            for (auto &offer : state.missionBoard->offers) offer.date = state.date - 40 * day;
            return state;
        });
        GameSession session; session.publish(opening, content);
        auto &state = *session.state(); state.bootComplete = true;
        const auto first = state.date - 1;
        state.worldSchedule.emplace();
        const auto generation = customEvent
            ? PackEvent{"org.example.expiry", unregistered ? "unregistered" : "registered", "", true}
            : Test::basePackEvent("mission-generation");
        state.worldSchedule->insertPack(first, generation);
        state.worldSchedule->insertPack(first, Test::basePackEvent("offer-expiry"));
        state.worldSchedule->insertPack(first, Test::basePackEvent("loan-interest"));
        std::optional<WorldEvent> futureGeneration;
        if (customEvent) {
            const auto future = first + 100 * week;
            state.worldSchedule->insertPack(future, Test::basePackEvent("mission-generation"));
            futureGeneration = state.worldSchedule->events.back();
        }
        state.loanInterestNext = first;
        state.worldNextUpdate = first;
        seedHousekeeping(state, state.date);
        const auto &mission = state.missions.front();
        const auto claim = formatSessionText(content, "en", mission.description);
        state.mail->pending.push_back({state.mail->nextQueueId++, first, "PLAYER", mission.contact,
            {mission.contact, "Reply", claim, FileData{"Uplink test data",1,6}, {{mission.id,claim}}}});
        const auto saved = [&]() -> std::optional<StoredSession> {
            if (!registrationFixture) return {};
            session.save(storage, content);
            auto checkpoint = storage.load(profile, content);
            require(checkpoint.has_value() && checkpoint->state.worldSchedule == state.worldSchedule,
                    "Saving changed the pending generation event");
            return checkpoint;
        }();
        const auto before = encodeSessionRecord(state, content);
        const bool customContacts = registrationFixture || name == "joint" || name == "joint-selected-compat" ||
                                    name == "joint-v1-selected-compat";
        if (unregistered || (!customContacts && name != "joint-legacy" && name != "joint-staged-compat")) {
            rejects([&] { (void)session.prepareWorldUpdate(); });
            rejects([&] { (void)session.prepareWorldUpdate(); });
            require(encodeSessionRecord(state, content) == before, "A failed tied event published earlier mail or generation effects");
            if (saved) (void)storage.verifyCurrent(profile, content, *saved);
            continue;
        }
        auto pending = session.prepareWorldUpdate();
        verifyHousekeeping(root, pending.state(), false, true);
        verifyScheduledOffer(root, content, pending.state(), customContacts);
        const auto sequence = state.worldSchedule->nextSequence;
        std::vector<WorldEvent> expectedEvents{
            {.kind = WorldEventKind::Pack, .date = first + week, .sequence = sequence, .pack = generation},
            expectedExpiry(first + week, sequence + 1),
            {.kind = WorldEventKind::Pack, .date = first + 30 * day, .sequence = sequence + 2,
             .pack = PackEvent{"hacker-elite", "loan-interest", "", true}},
        };
        if (futureGeneration) expectedEvents.push_back(*futureGeneration);
        require(ids(pending.state()) == std::vector<std::uint32_t>{7} && pending.state().missions.empty() &&
                    pending.state().missionBoard->nextMissionId == 8 && pending.state().account.loan == 3050 &&
                    pending.state().worldSchedule->events == expectedEvents && encodeSessionRecord(state, content) == before,
                "Mail/generation/expiry/interest order or shared candidate differs");
        auto stale = session.prepareWorldUpdate();
        const auto *owner = &*logComputer(state).logs;
        session.commitSecurity(pending);
        verifyHousekeeping(root, state, false, true);
        require(owner == &*logComputer(state).logs, "Housekeeping moved a live computer log bank");
        rejects([&] { session.commitSecurity(stale); });
        session.save(storage, content);
        const auto restored = prepareSession(storage, content, profile, {});
        const auto &restoredEvents = restored.state()->worldSchedule->events;
        for (const auto &event : state.worldSchedule->events)
            require(std::ranges::find(restoredEvents, event) != restoredEvents.end(),
                    "Offer restore changed a saved deadline or sequence");
        verifyScheduledOffer(root, content, *restored.state(), customContacts);
    }
}
void pairedHousekeeping(const IcuData &data, const fs::path &base, const fs::path &root) {
    const auto content = ContentSet::load({base}, &data);
    const auto home = root / "paired-housekeeping";
    const auto profile = checkpoint(content, home);
    const SessionStorage storage(home);
    auto initial = world(content, profile);
    Test::addCompanyWorld(initial);
    initial.bootComplete = true;
    const auto due = initial.date;
    seedHousekeeping(initial, due + 1);
    const auto publicBank = std::ranges::find(initial.companyWorld->computers, Test::companyPublic,
                                              &SessionComputer::address);
    publicBank->logs = logComputer(initial).logs;
    auto &offers = initial.missionBoard->offers;
    for (auto &offer : offers) offer.date = due - 40 * day;
    offers[1].date = due + 1 - 30 * day;
    offers[3].date = due - 60;

    initial = prepareWorldSchedule(content, initial, true);
    initial.loanInterestNext = due + 100 * week;
    for (auto &event : initial.worldSchedule->events)
        event.date = isStatelessPackEvent(event, "hacker-elite", "offer-expiry") ? due : *initial.loanInterestNext;
    std::ranges::sort(initial.worldSchedule->events, {}, [](const WorldEvent &event) {
        return std::pair{event.date, event.sequence};
    });
    initial.worldSchedule->insertPack(due + 1, Test::basePackEvent("offer-expiry"));
    auto expected = *initial.worldSchedule;
    require(isStatelessPackEvent(expected.events.front(), "hacker-elite", "offer-expiry"),
            "Offer expiry must start as a pack event before testing older typed rows");
    const auto rng = initial.randomSeed;
    const auto saveTyped = [&](SessionState &state) {
        storage.save(state, content);
        const auto saved = storage.load(profile, content);
        require(saved.has_value(), "Cannot read the housekeeping checkpoint");
        Test::writeLegacyRecurringRows(home / ("Agent.state" + std::to_string(saved->slot)),
                                       saved->record, {"offer-expiry"});
    };

    auto tied = initial;
    tied.date = due + 1;
    tied.worldNextUpdate = due;
    Test::setInterestDeadline(tied, due);
    saveTyped(tied);
    const auto savedCheckpoint = storage.load(profile, content);
    require(savedCheckpoint && savedCheckpoint->state.sameWorld(tied),
            "Reading the historical checkpoint changed the queued effects");
    const auto pending = prepareSession(storage, content, profile, {});
    const auto replay = [&](const ContentSet &selected, bool invalid = false, std::string_view eventName = {},
                            std::string_view continuation = {}) {
        auto opened = prepareSession(storage, selected, profile, {});
        GameSession session;
        session.publish(opened, selected);
        if (!eventName.empty()) {
            auto &events = session.state()->worldSchedule->events;
            const auto entry = std::ranges::find_if(events, [&](const WorldEvent &event) {
                return event.date == due && isStatelessPackEvent(event, "hacker-elite", "offer-expiry");
            });
            require(entry != events.end(), "The due housekeeping event is missing");
            entry->pack = PackEvent{"org.example.flow", std::string(eventName), "", true};
        }
        if (invalid) {
            const auto before = encodeSessionRecord(*session.state(), selected);
            rejects([&] { (void)session.prepareWorldUpdate(); });
            require(encodeSessionRecord(*session.state(), selected) == before,
                    "Failed housekeeping handler published staged effects");
        } else {
            auto update = session.prepareWorldUpdate();
            session.commitSecurity(update);
        }
        const auto saved = storage.load(profile, content);
        require(saved && saved->record == savedCheckpoint->record, "Housekeeping replay wrote the checkpoint");
        if (!continuation.empty()) {
            const auto continuationHome = root / continuation;
            fs::copy(home, continuationHome, fs::copy_options::recursive);
            const SessionStorage nextStorage(continuationHome);
            session.save(nextStorage, selected);
            auto restored = prepareSession(nextStorage, selected, profile, {});
            session.publish(restored, selected);
        }
        return *session.state();
    };
    const auto reference = replay(content);
    verifyHousekeeping(root, reference, false, true);
    require(reference.account.loan == 3050 && ids(reference) == std::vector<std::uint32_t>{2, 3, 5},
            "The saved tie lost expiry or interest");
    for (const auto *name : {"offer-handler-legacy", "offer-handler-packed-v1",
                             "offer-handler-named-only", "offer-handler-staged-legacy"}) {
        const auto legacy = ContentSet::load({base, root / name}, &data);
        require(replay(legacy).sameWorld(reference), "Legacy handler diverged on the saved tie");
    }
    const auto registered = ContentSet::load({base, root / "offer-handler-registered"}, &data);
    const auto script = Detail::readFile(root / "board_housekeeping.lua", maxScriptSourceBytes);
    using enum ScriptKind;
    const auto selectedLogs = ContentSet::load({base, root / "selected-logs"}, &data);
    const auto selectedWorld = replay(selectedLogs);
    const auto publicLogs = [&](const SessionState &world) -> const AccessLogBank & {
        return *world.findComputer(Test::companyPublic)->logs;
    };
    auto expectedSelection = reference;
    const auto expectedBank = std::ranges::find(expectedSelection.companyWorld->computers, Test::companyPublic,
                                                &SessionComputer::address);
    expectedBank->logs = publicLogs(tied);
    std::optional<SessionState> retained;
    ScriptProgram registration(std::string(script.begin(), script.end()), "board_housekeeping.lua", {
        {"public_log_count", {Boolean}, Integer, [&](auto args) -> ScriptValue {
            const auto &world = std::get<bool>(args[0]) ? selectedWorld : reference;
            return std::int64_t(publicLogs(world).entries().size());
        }},
        {"matches_selected_world", {}, Boolean, [&](auto) { return selectedWorld.sameWorld(expectedSelection); }},
        {"retain", {String, Boolean, Boolean}, Nil, [&](auto args) -> ScriptValue {
            const auto &kind = std::get<std::string>(args[0]);
            require(kind == "log" || kind == "news" || kind == "both", "Unknown housekeeping fixture");
            const bool older = std::get<bool>(args[1]);
            const bool rejected = std::get<bool>(args[2]);
            const auto name = (rejected ? "rejected-" : "selected-") + kind + "-retention";
            std::vector packs{base, root / name};
            if (older) packs.push_back(root / "offer-handler-registered");
            const auto selected = ContentSet::load(packs, &data);
            const auto continuation = rejected ? "" : (older ? "legacy-retained-" : "retained-") + kind;
            retained = replay(selected, rejected, {}, continuation);
            return {};
        }},
        {"retained_headlines", {}, String, [&](auto) {
            std::string headlines;
            for (const auto &item : retained->news.value())
                headlines += std::get<std::string>(item.headline) + "\n";
            return headlines;
        }},
        {"retained_public_logs", {}, Integer, [&](auto) { return std::int64_t(publicLogs(*retained).entries().size()); }},
        {"matches_housekeeping", {String, Boolean}, Boolean, [&](auto args) {
            if (std::get<bool>(args[1])) return retained->sameWorld(*pending.state());
            if (std::get<std::string>(args[0]) == "log") return retained->sameWorld(expectedSelection);
            auto expectedWorld = std::get<std::string>(args[0]) == "both" ? expectedSelection : reference;
            expectedWorld.news = retained->news;
            return retained->sameWorld(expectedWorld);
        }},
        {"inherited_effect", {}, Boolean, [&](auto) { return replay(registered).sameWorld(reference); }},
        {"registered_effect", {}, Boolean, [&](auto) {
            const auto actual = replay(registered, false, "registered");
            verifyHousekeeping(root, actual, false, true);
            auto expectedWorld = reference;
            auto &events = expectedWorld.worldSchedule->events;
            const auto next = std::ranges::find(events, expectedExpiry(due + week, tied.worldSchedule->nextSequence));
            require(next != events.end(), "The housekeeping successor is missing");
            next->pack = PackEvent{"org.example.flow", "registered", "", true};
            const auto decoded = decodeSessionRecord(encodeSessionRecord(actual, registered), profile, registered);
            return actual.sameWorld(expectedWorld) && decoded.sameWorld(expectedWorld);
        }},
        {"reject_unregistered", {}, Boolean, [&](auto) {
            (void)replay(registered, true, "unregistered");
            return true;
        }},
    });
    registration.invoke("verify_registration");
    registration.invoke("verify_log_selection");
    registration.invoke("verify_news_retention");
    registration.invoke("verify_log_retention");
    registration.invoke("verify_retention_selection");
    const auto defer = ContentSet::load({base, root / "offer-handler-defer"}, &data);
    const auto deferred = replay(defer);
    auto deferredQueue = *reference.worldSchedule;
    auto successor = std::ranges::find(deferredQueue.events,
                                       expectedExpiry(due + week, tied.worldSchedule->nextSequence));
    require(successor != deferredQueue.events.end(), "Expected tied expiry successor is absent");
    auto selectedQueue = deferredQueue;
    selectedQueue.events[std::size_t(successor - deferredQueue.events.begin())].date = due + 17;
    for (const auto *name : {"offer-handler-selected", "offer-handler-selected-staged"}) {
        const auto selection = ContentSet::load({base, root / name}, &data);
        const auto selected = replay(selection);
        verifyHousekeeping(root, selected, true, false);
        require(ids(selected) == std::vector<std::uint32_t>{3, 4, 5, 6} &&
                    selected.worldSchedule == selectedQueue && selected.account.loan == reference.account.loan &&
                    selected.missions == reference.missions && selected.randomSeed == reference.randomSeed,
                "The selected legacy expiry provider lost effects, cadence, or the tied update");
    }
    successor->date += 45;
    require(deferred.worldSchedule == deferredQueue && deferred.account.loan == reference.account.loan &&
                deferred.messages == reference.messages && deferred.missionBoard == tied.missionBoard &&
                deferred.news == tied.news && logComputer(deferred).logs == logComputer(tied).logs,
            "Deferring expiry lost the tied interest or ran housekeeping");
    for (const auto handler : {"offer-handler-error", "offer-handler-partial", "offer-handler-reordered",
                               "offer-handler-duplicate", "offer-handler-mixed", "offer-handler-early-deadline",
                               "offer-handler-staged-partial", "offer-handler-staged-duplicate",
                               "offer-handler-invalid-binding", "offer-handler-selected-bad-cadence",
                               "offer-handler-flow-incomplete", "offer-handler-flow-failed",
                               "invalid-log-index", "duplicate-log-index", "mixed-log-selection", "mixed-log-bulk"})
        (void)replay(ContentSet::load({base, root / handler}, &data), true);

    initial.generation = tied.generation;
    saveTyped(initial);

    for (const bool first : {true, false}) {
        auto opening = prepareSession(storage, content, profile, {});
        GameSession session;
        session.publish(opening, content);
        auto &state = *session.state();
        require(state.worldSchedule == expected && state.randomSeed == rng,
                "Opening changed the paired housekeeping queue");
        const auto advance = [&](std::uint32_t now) {
            state.date = now;
            state.worldNextUpdate = now - 1;
            auto update = session.prepareWorldUpdate();
            session.commitSecurity(update);
        };
        if (first) {
            advance(due);
            require(state.worldSchedule == expected && state.missionBoard == initial.missionBoard &&
                        state.news == initial.news && logComputer(state).logs == logComputer(initial).logs,
                    "Housekeeping ran at deadline equality");
        }
        advance(due + (first ? 1 : 2));
        expected.events[0] = expected.events[1];
        expected.events[1] = expectedExpiry(due + week + (first ? 0 : 1), expected.nextSequence++);
        verifyHousekeeping(root, state, false, first);
        require(state.worldSchedule == expected && state.randomSeed == rng &&
                    ids(state) == (first ? std::vector<std::uint32_t>{2, 3, 5} : std::vector<std::uint32_t>{2, 5}),
                "Paired housekeeping lost a retention effect or successor");
        session.save(storage, content);
    }
    const auto restored = storage.load(profile, content);
    require(restored && restored->state.worldSchedule == expected && restored->state.randomSeed == rng &&
                ids(restored->state) == std::vector<std::uint32_t>{2, 5},
            "Paired housekeeping successors changed on reload");
    verifyHousekeeping(root, restored->state, false, false);
}

void process(const IcuData &data, const fs::path &base, const fs::path &root, std::string name, unsigned stage) {
    const auto content = ContentSet::load(name == "custom" ? std::vector<fs::path>{base,root/name} : std::vector<fs::path>{base}, &data);
    const auto home = root / (name + "-profiles");
    const auto expected = root / (name + ".expected");
    const auto facts = root / (name + ".phase");
    const auto period = name == "custom" ? 7u : week;
    SessionStorage storage(home);
    GameSession session;
    OnboardingProfile profile;
    const auto normalized = [&] {
        auto state = *session.state();
        // Explicit saves advance the storage generation, not gameplay.
        state.generation = 1;
        return encodeSessionRecord(state, content);
    };
    const auto addOldOffer = [&] {
        auto &state = *session.state();
        auto mission = state.missions.front(); mission.id = state.missionBoard->nextMissionId++;
        state.missionBoard->offers.push_back({mission, state.date - 40 * day, mission.details,0,0});
    };
    const auto nextBoundary = [&](std::uint32_t ticks) {
        const auto old = session.state()->missionBoard->offers.size();
        for (unsigned i = 1; i <= 16 && session.state()->missionBoard->offers.size() == old; ++i) {
            session.updateClock(ticks + i * 151);
            auto pending = session.prepareWorldUpdate(); session.commitSecurity(pending);
        }
        require(session.state()->missionBoard->offers.size() != old, "Clock did not cross the next expiry boundary");
    };
    const auto uninterrupted = [&](unsigned boundary) { return root / (name + ".continuous-" + std::to_string(boundary)); };
    if (!stage) {
        profile = checkpoint(content, home);
        auto initial = world(content, profile);
        for (auto &offer : initial.missionBoard->offers) offer.date = initial.date - 40 * day;
        Test::addCompanyWorld(initial);
        storage.save(initial, content);
        auto opening = prepareSession(storage, content, profile, {});
        session.publish(opening, content);
        auto &state = *session.state(); state.bootComplete = true;
        const auto first = state.date + 20;
        seedHousekeeping(state, first + 2, name == "custom");
        std::ofstream phase(facts); phase << first; phase.close();
        for (auto &event : state.worldSchedule->events) {
            if (isStatelessPackEvent(event, "hacker-elite", "offer-expiry")) event.date = first;
            else if (!isLoanInterestEvent(event)) event.date = first + 100 * week;
        }
        std::ranges::sort(state.worldSchedule->events, {}, [](const auto &event) {
            return std::pair{event.date, event.sequence};
        });
        state.speed = 0;
        const auto paused = encodeSessionRecord(state, content);
        session.updateClock(100000);
        require(encodeSessionRecord(state, content) == paused, "Pause changed expiry/date/queue");
        state.speed = 4;
        session.updateClock(100151);
        require(state.date == first + 2 && state.worldSchedule->events.front().date == first + 1 &&
                    state.worldNextUpdate == first + 1, "Fast expiry head/date/cursor mutation differs");
        session.save(storage, content);
        const auto checkpointRecord = encodeSessionRecord(state, content);
        write(expected, checkpointRecord);
        if (name == "default") {
            const auto replacement = ContentSet::load({base, root / "custom"}, &data);
            auto reopened = prepareSession(storage, replacement, profile, {});
            GameSession switched;
            switched.publish(reopened, replacement);
            const auto &restored = *switched.state();
            require(restored.worldSchedule == state.worldSchedule && restored.missionBoard == state.missionBoard,
                    "Changing the expiry provider reseeded the saved queue or offers");

            auto expectedQueue = *state.worldSchedule;
            const auto deadline = expectedQueue.events.front().date;
            expectedQueue.events.erase(expectedQueue.events.begin());
            expectedQueue.insertPack(deadline + 7, Test::basePackEvent("offer-expiry"));
            auto update = switched.prepareLiveWorldUpdate();
            switched.commitSecurity(update);
            require(restored.worldSchedule == expectedQueue && restored.missionBoard->offers.empty() &&
                        restored.missionBoard->nextMissionId == state.missionBoard->nextMissionId &&
                        restored.missions == state.missions,
                    "The active expiry provider lost the saved phase or changed unrelated mission state");
            const auto saved = storage.load(profile, content);
            require(saved && saved->record == checkpointRecord, "Changing the expiry provider wrote the save implicitly");
        }
        auto pending = session.prepareWorldUpdate(); session.commitSecurity(pending);
        verifyHousekeeping(root, state, name == "custom", true);
        addOldOffer();
        write(uninterrupted(1), normalized());
        nextBoundary(100151);
        verifyHousekeeping(root, state, name == "custom", false);
        write(uninterrupted(2), normalized());
        return;
    }
    require(OnboardingProfiles(home).load("Agent", profile).succeeded(), "Cannot load expiry profile");
    auto opening = prepareSession(storage, content, profile, {});
    session.publish(opening, content);
    require(encodeSessionRecord(*session.state(), content) == Detail::readFile(expected, maxSessionRecordBytes),
            "Fresh process reseeded expiry phase or changed canonical world state");
    std::uint32_t first = 0; std::ifstream phase(facts); phase >> first; require(first != 0, "Missing phase expectations");
    if (stage == 1) {
        auto pending = session.prepareWorldUpdate();
        session.commitSecurity(pending);
    } else nextBoundary(0);
    auto &state = *session.state();
    verifyHousekeeping(root, state, name == "custom", stage == 1);
    const auto event = std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent("offer-expiry"));
    require(event != state.worldSchedule->events.end() && event->date == first + stage * (period + 1) &&
                ids(state) == (name == "custom" ? std::vector<std::uint32_t>{} : std::vector<std::uint32_t>{2}) &&
                state.missions.size() == 1 && state.messages.size() == 1 && state.account.loan == 3000,
            "Saved expiry phase, first-entry policy, assigned mission or economic state differs");
    if (stage == 1) {
        addOldOffer();
        require(normalized() == Detail::readFile(uninterrupted(1), maxSessionRecordBytes),
                "First restarted expiry differs from the uninterrupted world");
        session.save(storage, content); write(expected, encodeSessionRecord(state, content));
    } else require(state.missionBoard->nextMissionId == 8 &&
                       normalized() == Detail::readFile(uninterrupted(2), maxSessionRecordBytes),
                   "Second restarted expiry differs from the uninterrupted world or reused an ID");
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc != 5 && argc != 7) return 2;
        IcuData data{fs::path(argv[1])};
        const fs::path base(argv[2]), root(argv[3]);
        if (argc == 7) process(data, base, root, fs::path(argv[5]).string(), std::stoul(argv[6]));
        else {
            boundaries(data, base, root); joint(data, base, root);
            contributionDeadlines(data, base, root);
            pairedHousekeeping(data, base, root);
            process(data, base, root, "default", 0); process(data, base, root, "custom", 0);
        }
        std::cout << "Expiry boundaries, ownership, shared dispatch and persisted phase passed\n";
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
