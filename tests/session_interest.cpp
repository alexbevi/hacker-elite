// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "lua_json_scenario.h"
#include "game/session_record_codec.h"
#include "session_record_frame.h"
#include "game/access_codes.h"
#include "game/company_world.h"
#include "game/game_session.h"
#include "active_caught_fixture.h"
#include "game/session_creation.h"
#include "game/session_security.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "scripts/program.h"
#include "loan_interest_fixture.h"
#include "player_financial_fixture.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <ranges>
#include <source_location>
#include <span>
#include <tuple>

using namespace HackerElite;
namespace {
namespace fs = std::filesystem;
constexpr std::uint32_t period = 2592000;
void require(bool value, std::string_view message) {
    if (!value)
        throw std::runtime_error(std::string(message));
}
template <class F> void rejects(F operation, const std::source_location caller = std::source_location::current()) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected interest rejection at line " + std::to_string(caller.line()));
}
auto disk(const fs::path &root) {
    std::map<fs::path, std::string> result;
    for (const auto &entry : fs::directory_iterator(root))
        if (entry.is_regular_file()) {
            std::ifstream input(entry.path(), std::ios::binary);
            result.emplace(entry.path().filename(), std::string(std::istreambuf_iterator<char>(input), {}));
        }
    return result;
}
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
    Fixture(const ContentSet &selected, fs::path directory, ScriptCancellation token = {},
            const CompanyWorldSource *worldSource = nullptr)
        : content(selected), home(std::move(directory)), profile{{"Agent", "interest-private-key"},
                                                                 {3, true},
                                                                 OnboardingProfile::Stage::GatewaySelected,
                                                                 captureOnboardingIdentity(content)} {
        fs::create_directory(home);
        const OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Profile setup failed");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(
            SessionStorage(home), content, profile,
            [&](ScriptCancellation cancellation) {
                return createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                     SessionRandom(12345), cancellation);
            },
            token, worldSource);
        session.publish(opening, content);
        session.state()->bootComplete = true;
    }
    auto encoded() const { return encodeSessionRecord(*session.state(), content); }
    void due(unsigned periods = 0) {
        auto &s = *session.state();
        Test::setInterestDeadline(s, s.date - periods * period - 1);
        s.worldNextUpdate = s.date - 1;
    }
};
void queueMission(SessionState &state, const ContentSet &content) {
    const auto &mission = state.missions.front();
    const auto claim = formatSessionText(content, "en", mission.description);
    SessionDraft draft{
        mission.contact, "Reply", claim, FileData{"Uplink test data", 1, 6, 0, 0, 1, 0}, {{mission.id, claim}}};
    state.mail->pending.push_back({state.mail->nextQueueId++, state.date, "PLAYER", mission.contact, std::move(draft)});
}
void armCaught(GameSession &session, const ContentSet &content) {
    session.state()->rememberCode({"128.185.0.4", userIdAccessCode("admin", "rosebud")});
    auto connection = session.prepareConnection({"127.0.0.1", "128.185.0.4"}, true, content);
    session.commitConnection(connection);
    auto target = session.prepareSecurity(SecurityEvent::PasswordTarget);
    session.commitSecurity(target);
    session.state()->date += 3;
}
void selectedRegistration(const ContentSet &selected, const ContentSet &rejected, const fs::path &root,
                          Fixture &fixture, const SessionState &seed, std::string_view failureReason) {
    const SessionStorage storage(fixture.home);
    auto input = seed;
    std::optional<SessionState> candidate;
    auto files = disk(fixture.home);
    const auto source = Detail::readFile(root / "opening_schedule_registration.lua", maxScriptSourceBytes);
    using enum ScriptKind;
    ScriptProgram scenario(std::string(source.begin(), source.end()), "opening_schedule_registration.lua", {
        {"prepare_new", {}, Nil, [&](auto) -> ScriptValue {
            candidate = prepareWorldSchedule(selected, input, true);
            return {};
        }},
        {"save", {Boolean}, Nil, [&](auto args) -> ScriptValue {
            auto &state = std::get<bool>(args[0]) ? candidate.value() : input;
            storage.save(state, selected);
            files = disk(fixture.home);
            return {};
        }},
        {"reopen", {Boolean}, String, [&](auto args) -> std::string {
            try {
                auto opened = prepareSession(storage, std::get<bool>(args[0]) ? selected : rejected, fixture.profile, {});
                candidate = *opened.state();
                return {};
            } catch (const std::exception &error) {
                return error.what();
            }
        }},
        {"contains", {String, String}, Boolean, [](auto args) {
            return std::get<std::string>(args[0]).find(std::get<std::string>(args[1])) != std::string::npos;
        }},
        {"disk_unchanged", {}, Boolean, [&](auto) { return disk(fixture.home) == files; }},
        {"date", {}, Integer, [&](auto) { return std::int64_t(candidate->date); }},
        {"disabled_phase", {}, Boolean, [&](auto) { return candidate->worldSchedule->missionDueEnabled == false; }},
        {"events", {}, String, [&](auto) {
            std::string events;
            for (const auto &event : candidate->worldSchedule->events) {
                if (!events.empty()) events += ' ';
                events += event.pack.name + ":" + std::to_string(event.date) + ":" + std::to_string(event.sequence);
            }
            return events;
        }},
    });
    const std::array<ScriptValue, 1> facts{std::string(failureReason)};
    scenario.invoke("run", facts);
}

void openingApplicationOrder(const IcuData &data, const ContentSet &content, const fs::path &base, const fs::path &root) {
    Fixture fixture(content, root / "opening-application-profile");
    auto seed = *fixture.session.state();
    seed.worldSchedule.reset();
    seed.loanInterestNext = seed.date;
    const auto registration = root / "opening-application-tied";
    const auto baseline = ContentSet::load({base, registration}, &data);
    const SessionStorage storage(fixture.home);
    storage.save(seed, baseline);
    const auto files = disk(fixture.home);
    nlohmann::json observed{{"date", seed.date}};
    for (const std::string_view name : {"default", "reverse", "v1", "duplicate", "omitted"}) {
        std::vector packs{base, registration};
        const auto key = std::string(name);
        if (name != "default") packs.push_back(root / ("opening-application-" + key));
        const auto selected = ContentSet::load(packs, &data);
        auto &result = observed[key];
        std::optional<SessionState> opened;
        std::string failure;
        try {
            opened = *prepareSession(storage, selected, fixture.profile, {}).state();
        } catch (const std::exception &error) {
            failure = error.what();
        }
        result["failure"] = failure;
        result["checkpoint_unchanged"] = disk(fixture.home) == files;
        if (!opened) continue;

        result["queue"] = SessionRecordCodec::scheduleJson(*opened->worldSchedule);
        result["rng_unchanged"] = opened->randomSeed == seed.randomSeed;
        if (name == "reverse") {
            const auto home = root / "opening-application-continuation";
            fs::copy(fixture.home, home, fs::copy_options::recursive);
            const SessionStorage continuation(home);
            continuation.save(*opened, selected);
            const auto restored = prepareSession(continuation, baseline, fixture.profile, {});
            result["restored"] = restored.state()->sameWorld(*opened);
        }
    }
    Test::checkJsonScenario(root / "opening_application_order.lua", observed);
}

void registration(const IcuData &data, const ContentSet &content, const fs::path &base, const fs::path &root) {
    Fixture fixture(content, root / "registration");
    auto seed = *fixture.session.state();
    seed.worldSchedule.reset();
    seed.loanInterestNext = seed.date;
    const auto original = seed;
    auto overdue = seed;
    overdue.loanInterestNext = overdue.date - 1;
    const auto overdueOpening = prepareWorldSchedule(content, overdue, false);
    const auto restoredInterest = decodeSessionRecord(encodeSessionRecord(overdueOpening, content), fixture.profile, content);
    require(restoredInterest.loanInterestNext == overdue.loanInterestNext &&
                restoredInterest.worldSchedule->firstLoanInterestDeadline() == overdue.loanInterestNext &&
                prepareWorldSchedule(content, restoredInterest, false).worldSchedule == overdueOpening.worldSchedule,
            "Opening retimed or lost an overdue interest entry");
    const auto custom = ContentSet::load({base, root / "interest-first"}, &data);
    const auto opened = prepareWorldSchedule(custom, seed, true);
    require(opened.worldSchedule->events == std::vector<WorldEvent>{
                {.date = seed.date, .sequence = 1,
                 .pack = PackEvent{"hacker-elite", "loan-interest", "", true}},
                {.date = seed.date, .sequence = 2,
                 .pack = PackEvent{"hacker-elite", "offer-expiry", "", true}}},
            "Selected schedule lost equal-date order or added unrequested events");
    require(prepareWorldSchedule(custom, opened, false).sameWorld(opened),
            "Registration changed saved deadlines or insertion identities");
    const auto factBased = ContentSet::load({base, root / "facts-interest-first"}, &data);
    const auto factOpening = prepareWorldSchedule(factBased, seed, true);
    require(factOpening.worldSchedule == opened.worldSchedule &&
                prepareWorldSchedule(factBased, factOpening, false).worldSchedule == opened.worldSchedule,
            "Fact-based registration changed equal-date order or restored deadlines");
    const auto statelessV1 = ContentSet::load({base, root / "stateless-v1-expiry"}, &data);
    const auto v1Opening = prepareWorldSchedule(statelessV1, seed, true);
    require(v1Opening.worldSchedule == opened.worldSchedule &&
                prepareWorldSchedule(statelessV1, v1Opening, false).worldSchedule == opened.worldSchedule,
            "The original stateless API lost its offer expiry registration");
    const auto named = ContentSet::load({base, root / "named-opening"}, &data);
    const auto namedOpening = prepareWorldSchedule(named, seed, true);
    require(namedOpening.worldSchedule == opened.worldSchedule &&
                prepareWorldSchedule(named, namedOpening, false).worldSchedule == opened.worldSchedule,
            "Named opening without legacy hosts changed order or restored deadlines");

    const auto mixed = ContentSet::load({base, root / "mixed-opening"}, &data);
    const auto mixedOpening = prepareWorldSchedule(mixed, seed, true);
    auto mixedQueue = *opened.worldSchedule;
    std::swap(mixedQueue.events[0].pack, mixedQueue.events[1].pack);
    require(mixedOpening.worldSchedule == mixedQueue &&
                prepareWorldSchedule(mixed, mixedOpening, false).worldSchedule == mixedQueue,
            "Mixing a named seed and legacy registration changed their insertion order");

    const auto chosen = ContentSet::load({base, root / "chosen-opening-date"}, &data);
    const auto chosenOpening = prepareWorldSchedule(chosen, seed, true);
    auto expected = *opened.worldSchedule;
    expected.events.back().date += 90;
    expected.missionDueEnabled = false;
    require(chosenOpening.worldSchedule == expected &&
                prepareWorldSchedule(chosen, chosenOpening, false).worldSchedule == expected,
            "Lua opening dates or the disabled fine phase did not survive restore");
    const auto disabled = ContentSet::load({base, root / "disabled-fine-phase"}, &data);
    const auto disabledPhase = prepareWorldSchedule(disabled, seed, false);
    const auto disabledRecord = encodeSessionRecord(disabledPhase, disabled);
    const auto restoredPhase = decodeSessionRecord(disabledRecord, fixture.profile, content);
    require(restoredPhase.worldSchedule == disabledPhase.worldSchedule &&
                restoredPhase.worldSchedule->missionDueEnabled == false &&
                !Test::firstScheduledDeadline(*restoredPhase.worldSchedule, "mission-due-check") &&
                prepareWorldSchedule(content, restoredPhase, false).worldSchedule == restoredPhase.worldSchedule,
            "The disabled fine phase queued a check or was reset by the default provider");
    for (const auto name : {"registered-reset-fine", "explicit-reset-fine"}) {
        const auto resetFine = ContentSet::load({base, root / name}, &data);
        rejects([&] { prepareWorldSchedule(resetFine, restoredPhase, false); });
    }
    const auto invalidCompany = ContentSet::load({base, root / "registered-unknown-company"}, &data);
    std::string invalidQueue;
    try {
        prepareWorldSchedule(invalidCompany, seed, true);
    } catch (const std::exception &error) {
        invalidQueue = error.what();
    }
    require(invalidQueue == "Invalid session fields or references",
            "A named seed without company data bypassed session validation");

    const auto unconditional = ContentSet::load({base, root / "always-register"}, &data);
    rejects([&] { prepareWorldSchedule(unconditional, opened, false); });
    for (const auto name : {"duplicate-event", "unknown-event", "missing-interest", "failed-registration",
                            "missing-company-input", "retimed-opening-interest", "overflowed-opening-date",
                            "stateless-interest-bypass", "stateless-unknown-membership", "stateless-unknown-growth",
                            "stateless-unknown-company", "stateless-retimed-interest", "stateless-omitted-interest",
                            "phase-without-deadline", "disabled-with-deadline", "phase-through-event", "phase-repeated",
                            "legacy-deadline-rejected", "legacy-eligibility-duplicate"}) {
        const auto broken = ContentSet::load({base, root / name}, &data);
        rejects([&] { prepareWorldSchedule(broken, seed, true); });
    }
    const auto cancelled = std::make_shared<std::atomic_bool>(true);
    for (const auto &[name, reason] : {
             std::pair{"legacy-inventory-duplicate", "Invalid or duplicate legacy opening event declaration"},
             std::pair{"legacy-inventory-unknown", "Invalid or duplicate legacy opening event declaration"},
             std::pair{"legacy-requests-out-of-order", "Opening requests must apply in registration order"},
             std::pair{"legacy-requests-omitted", "Legacy opening flow omitted requests"},
             std::pair{"opening-capability-conflict", "Incompatible opening schedule capabilities"},
             std::pair{"opening-capability-duplicate", "Unknown or duplicate opening schedule capability"}}) {
        const auto broken = ContentSet::load({base, root / name}, &data);
        std::string diagnostic;
        try {
            prepareWorldSchedule(broken, seed, true);
        } catch (const std::exception &error) {
            diagnostic = error.what();
        }
        require(diagnostic.find(reason) != diagnostic.npos, "Opening registration did not reject the invalid policy");
    }
    rejects([&] { prepareWorldSchedule(custom, seed, true, cancelled); });
    require(seed.sameWorld(original), "Schedule preparation changed the caller's world");

    for (const auto &[acceptedPack, rejectedPack] : {
             std::pair{"selected-registration", "late-registration-failure"},
             std::pair{"selected-registration", "late-application-failure"},
             std::pair{"compatibility-registration", "compatibility-registration-failure"},
             std::pair{"opening-capability-selection", "opening-capability-conflict"},
             std::pair{"opening-capability-legacy-only", "opening-capability-conflict"},
             std::pair{"legacy-deadline-selection", "legacy-deadline-rejected"},
             std::pair{"legacy-eligibility-selection", "legacy-eligibility-rejected"}}) {
        Fixture namedFixture(content, root / (std::string(acceptedPack) + "-" + rejectedPack + "-profile"));
        auto unknownSchedule = *namedFixture.session.state();
        unknownSchedule.worldSchedule.reset();
        unknownSchedule.loanInterestNext = unknownSchedule.date;
        const auto selected = ContentSet::load({base, root / acceptedPack}, &data);
        const auto rejected = ContentSet::load({base, root / rejectedPack}, &data);
        const auto failureReason = std::string_view(rejectedPack) == "late-application-failure"
            ? "Opening requests must apply in registration order" : "";
        selectedRegistration(selected, rejected, root, namedFixture, unknownSchedule, failureReason);
    }
    openingApplicationOrder(data, content, base, root);

    fixture.due();
    fixture.session.save(SessionStorage(fixture.home), content);
    const auto saved = fixture.encoded();
    const auto files = disk(fixture.home);
    const auto retired = ContentSet::load({base, root / "retired-registry"}, &data);
    const auto reopened = prepareSession(SessionStorage(fixture.home), retired, fixture.profile, {});
    require(reopened.state()->worldSchedule == fixture.session.state()->worldSchedule &&
                fixture.encoded() == saved && disk(fixture.home) == files,
            "Restoring with a retired event registry changed the schedule or save");
}
void defaults(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "default-session");
    auto &state = *f.session.state();
    Test::setInterestDeadline(state, state.date);
    state.worldNextUpdate = state.date - 1;
    auto equal = f.session.prepareWorldUpdate();
    require(equal.state().account.loan == 3000 && equal.state().messages.size() == 1 &&
                equal.state().loanInterestNext == state.loanInterestNext,
            "Equal deadline ran early");
    f.session.commitSecurity(equal);
    ++state.date;
    auto gated = f.session.prepareWorldUpdate();
    require(gated.state().account.loan == 3000, "Interest bypassed the shared world gate");
    f.session.commitSecurity(gated);
    state.date = state.worldNextUpdate + 1;
    const auto deadline = *state.loanInterestNext;
    const auto random = state.randomSeed;
    const auto before = f.encoded();
    const auto files = disk(f.home);
    const auto missions = state.missions;
    rejects([&] { f.session.prepareSecurity(SecurityEvent::Update); });
    auto discarded = f.session.prepareWorldUpdate();
    auto accepted = f.session.prepareWorldUpdate();
    require(f.encoded() == before && accepted.state().account.loan == 3050 &&
                accepted.state().loanInterestNext == deadline + period && accepted.completedMissions() == 0,
            "Interest preparation changed live state or lost the selected result");
    f.session.commitSecurity(accepted);
    rejects([&] { f.session.commitSecurity(accepted); });
    rejects([&] { f.session.commitSecurity(discarded); });
    const auto &notice = state.messages.back();
    require(
        state.account.balance == 3000 && state.account.logs.empty() && state.randomSeed == random &&
            state.missions == missions && state.messages.size() == 2 && state.mail->pending.empty() && notice.id == 2 &&
            notice.date == state.date && notice.to == "PLAYER" && notice.sender == "Uplink International Bank" &&
            notice.from == state.findHost(state.account.bank)->name && notice.links.empty() && notice.codes.empty() &&
            formatSessionText(content, "en", notice.subject) == "Interest charged" && disk(f.home) == files,
        "Committed interest changed unrelated state, notice identity/order or files");
    require(formatSessionText(content, "en", notice.body).find("loan.Your new loan is 3050c.") != std::string::npos,
            "Native notice wording or post-charge loan changed");
    auto held = f.session.prepareWorldUpdate();
    f.session.save(SessionStorage(f.home), content);
    f.session.commitSecurity(held);
    require(state.account.loan == 3050 && state.messages.size() == 2, "Save or repeated update duplicated interest");
    auto afterReset = f.session.prepareWorldUpdate();
    f.session.reset();
    rejects([&] { f.session.commitSecurity(afterReset); });
}
void catchUp(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "catch-up");
    f.due(3);
    auto &s = *f.session.state();
    const auto first = *s.loanInterestNext;
    auto update = f.session.prepareWorldUpdate();
    require(update.state().account.loan == 3151 && update.state().messages.size() == 3 &&
                update.state().loanInterestNext == first + 2 * period,
            "Overdue dispatch did not stop after two compounded events");
    f.session.commitSecurity(update);
    auto same = f.session.prepareWorldUpdate();
    require(same.state().account.loan == 3151, "Catch-up bypassed the next world gate");
    f.session.commitSecurity(same);
    s.date = s.worldNextUpdate + 1;
    auto later = f.session.prepareWorldUpdate();
    require(later.state().messages.size() == 5 && later.state().loanInterestNext == first + 4 * period,
            "Later world update lost the pending overdue stream");
    f.session.commitSecurity(later);
    for (const auto loan : {0, 1}) {
        Fixture small(content, root / ("small-" + std::to_string(loan)));
        small.due();
        small.session.state()->account.loan = loan;
        auto next = small.session.prepareWorldUpdate();
        require(next.state().account.loan == loan && next.state().messages.size() == (loan ? 2u : 1u) &&
                    *next.state().loanInterestNext > *small.session.state()->loanInterestNext,
                "Zero loan or positive zero-truncation charge changed native behavior");
        small.session.commitSecurity(next);
    }
}
void pairedInterest(const IcuData &data, const ContentSet &content, const fs::path &base, const fs::path &root) {
    const auto source = Detail::readFile(root / "paired_interest.lua", maxScriptSourceBytes);
    for (const auto gap : {0u, 1u}) {
        std::unique_ptr<ContentSet> replacement;
        const ContentSet *selected = &content;
        Fixture fixture(content, root / (gap ? "staggered-interest" : "tied-interest"));
        const auto world = [&]() -> SessionState & { return *fixture.session.state(); };
        const auto due = world().date;
        const auto random = world().randomSeed;
        const auto firstNotice = world().messages.size();
        Test::setInterestDeadline(world(), due);
        auto &initial = *world().worldSchedule;
        for (auto &event : initial.events)
            if (!isLoanInterestEvent(event)) event.date = due + 3 * period;
        std::ranges::sort(initial.events, {}, [](const auto &event) {
            return std::pair{event.date, event.sequence};
        });
        initial.insertPack(due + gap, Test::basePackEvent(loanInterestEventName));
        const auto baseline = initial;

        const SessionStorage storage(fixture.home);
        fixture.session.save(storage, content);
        const auto historical = storage.load(fixture.profile, content);
        require(historical.has_value(), "Missing paired-interest checkpoint");
        Test::writeLegacyRecurringRows(fixture.home / ("Agent.state" + std::to_string(historical->slot)),
                                       historical->record, {loanInterestEventName});
        auto files = disk(fixture.home);
        auto saved = world();
        std::optional<SessionState> reference;
        bool unchanged = false;
        const auto integer = [](const ScriptValue &value) { return std::get<std::int64_t>(value); };
        const auto eventAt = [&](const ScriptValue &value) -> const WorldEvent & {
            return world().worldSchedule->events.at(integer(value) - 1);
        };
        using enum ScriptKind;
        ScriptProgram replay(std::string(source.begin(), source.end()), "paired_interest.lua", {
            {"restore", {String}, Nil, [&](auto args) -> ScriptValue {
                const auto &provider = std::get<std::string>(args[0]);
                std::unique_ptr<ContentSet> next;
                if (!provider.empty())
                    next = std::make_unique<ContentSet>(ContentSet::load({base, root / provider}, &data));
                const auto &rules = next ? *next : content;
                const auto inspected = storage.load(fixture.profile, rules);
                require(inspected && inspected->state.loanInterestNext == saved.loanInterestNext &&
                            inspected->state.worldSchedule == saved.worldSchedule,
                        "Read-only inspection changed the canonical interest queue");
                auto opened = prepareSession(storage, rules, fixture.profile, {});
                fixture.session.publish(opened, rules);
                replacement = std::move(next);
                selected = replacement ? replacement.get() : &content;
                return {};
            }},
            {"save", {}, Nil, [&](auto) -> ScriptValue {
                fixture.session.save(storage, *selected);
                saved = world();
                files = disk(fixture.home);
                return {};
            }},
            {"advance", {Integer}, Boolean, [&](auto args) {
                auto &live = world();
                live.date = static_cast<std::uint32_t>(integer(args[0]));
                live.worldNextUpdate = live.date - 1;
                const auto before = encodeSessionRecord(live, *selected);
                try {
                    auto update = fixture.session.prepareWorldUpdate();
                    fixture.session.commitSecurity(update);
                    return true;
                } catch (const std::exception &) {
                    unchanged = encodeSessionRecord(world(), *selected) == before;
                    return false;
                }
            }},
            {"remember", {}, Nil, [&](auto) -> ScriptValue { reference = world(); return {}; }},
            {"same_reference", {}, Boolean, [&](auto) { return world().sameWorld(reference.value()); }},
            {"same_saved", {}, Boolean, [&](auto) { return world().sameWorld(saved); }},
            {"unchanged", {}, Boolean, [&](auto) { return unchanged; }},
            {"save_unchanged", {}, Boolean, [&](auto) { return disk(fixture.home) == files; }},
            {"loan", {}, Integer, [&](auto) { return std::int64_t(world().account.loan); }},
            {"balance", {}, Integer, [&](auto) { return std::int64_t(world().account.balance); }},
            {"same_rng", {}, Boolean, [&](auto) { return world().randomSeed == random; }},
            {"notices", {}, Integer, [&](auto) { return std::int64_t(world().messages.size() - firstNotice); }},
            {"notice", {Integer, String}, Integer, [&](auto args) {
                const auto &notice = world().messages.at(firstNotice + integer(args[0]) - 1);
                const auto &field = std::get<std::string>(args[1]);
                if (field == "date") return std::int64_t(notice.date);
                return std::get<std::int64_t>(notice.body.arguments.at(field));
            }},
            {"named_interest", {Integer}, Boolean, [&](auto args) {
                const auto &event = eventAt(args[0]);
                return isLoanInterestEvent(event);
            }},
            {"deadline", {Integer}, Integer, [&](auto args) { return std::int64_t(eventAt(args[0]).date); }},
            {"sequence", {Integer}, Integer, [&](auto args) { return std::int64_t(eventAt(args[0]).sequence); }},
            {"next_sequence", {}, Integer, [&](auto) { return std::int64_t(world().worldSchedule->nextSequence); }},
            {"first_deadline", {}, Integer, [&](auto) { return std::int64_t(world().loanInterestNext.value()); }},
            {"same_tail", {}, Boolean, [&](auto) {
                const auto &queue = *world().worldSchedule;
                return queue.records == baseline.records && queue.pendingPlots == baseline.pendingPlots &&
                    queue.missionDueEnabled == baseline.missionDueEnabled &&
                    std::ranges::equal(queue.events | std::views::drop(2), baseline.events | std::views::drop(2));
            }},
        });
        const std::array<ScriptValue, 4> args{std::int64_t(due), std::int64_t(gap),
            std::int64_t(baseline.events.front().sequence), std::int64_t(baseline.nextSequence)};
        replay.invoke("run", args);
    }
}
void cutoffReplay(const IcuData &data, const ContentSet &content, const fs::path &base, const fs::path &root) {
    Fixture fixture(content, root / "cutoff-replay");
    auto &state = *fixture.session.state();
    const auto due = state.date - 2;
    Test::setInterestDeadline(state, due);
    state.worldNextUpdate = state.date - 1;
    auto &queue = *state.worldSchedule;
    for (auto &event : queue.events)
        if (!isLoanInterestEvent(event)) event.date = due + 3 * period;
    std::ranges::sort(queue.events, [](const auto &a, const auto &b) {
        return std::tie(a.date, a.sequence) < std::tie(b.date, b.sequence);
    });
    const auto retainedSequence = queue.nextSequence;
    queue.insertPack(due + 1, Test::basePackEvent("loan-interest"));
    const auto firstNotice = state.messages.size();
    const SessionStorage storage(fixture.home);
    fixture.session.save(storage, content);
    const auto files = disk(fixture.home);
    std::vector<SessionState> ticks;
    bool unchanged = false;
    const auto tick = [&](const ScriptValue &index) -> const SessionState & {
        return ticks.at(std::get<std::int64_t>(index));
    };
    const auto source = Detail::readFile(root / "dispatch_cutoff.lua", maxScriptSourceBytes);
    using enum ScriptKind;
    ScriptProgram replay(std::string(source.begin(), source.end()), "dispatch_cutoff.lua", {
        {"replay", {String}, String, [&](auto args) {
            const auto &mode = std::get<std::string>(args[0]);
            const auto selected = mode == "default" ? content : ContentSet::load({base, root / mode}, &data);
            auto opening = prepareSession(storage, selected, fixture.profile, {});
            GameSession game;
            game.publish(opening, selected);
            require(game.state()->sameWorld(state), "Cutoff replay changed the pending save during restore");
            ticks.clear();
            const auto before = encodeSessionRecord(*game.state(), selected);
            try {
                auto update = game.prepareWorldUpdate();
                game.commitSecurity(update);
            } catch (const std::exception &error) {
                unchanged = encodeSessionRecord(*game.state(), selected) == before;
                return std::string(error.what());
            }
            ticks.push_back(*game.state());
            if (mode == "cutoff-partial") {
                const auto home = root / "cutoff-continuation";
                fs::copy(fixture.home, home, fs::copy_options::recursive);
                const SessionStorage continuation(home);
                game.save(continuation, selected);
                auto restored = prepareSession(continuation, selected, fixture.profile, {});
                game.publish(restored, selected);
                require(game.state()->sameWorld(ticks.front()), "Restore changed the retained dispatch suffix");
                game.state()->date = game.state()->worldNextUpdate + 1;
                auto update = game.prepareWorldUpdate();
                game.commitSecurity(update);
                ticks.push_back(*game.state());
            }
            return std::string{};
        }},
        {"loan", {Integer}, Integer, [&](auto args) { return std::int64_t(tick(args[0]).account.loan); }},
        {"notices", {Integer}, Integer, [&](auto args) { return std::int64_t(tick(args[0]).messages.size() - firstNotice); }},
        {"noticed_loan", {Integer, Integer}, Integer, [&](auto args) {
            const auto &notice = tick(args[0]).messages.at(firstNotice + std::get<std::int64_t>(args[1]));
            return std::get<std::int64_t>(notice.body.arguments.at("loan"));
        }},
        {"deadline", {Integer, Integer}, Integer, [&](auto args) {
            return std::int64_t(tick(args[0]).worldSchedule->events.at(std::get<std::int64_t>(args[1])).date);
        }},
        {"sequence", {Integer}, Integer, [&](auto args) {
            return std::int64_t(tick(args[0]).worldSchedule->events.front().sequence);
        }},
        {"unchanged", {}, Boolean, [&](auto) { return unchanged; }},
        {"save_unchanged", {}, Boolean, [&](auto) { return disk(fixture.home) == files; }},
    });
    const std::array<ScriptValue, 2> args{std::int64_t(due), std::int64_t(retainedSequence)};
    std::get<std::monostate>(replay.invoke("run", args));
}

void senderReplay(const IcuData &data, const ContentSet &content, const fs::path &base, const fs::path &root) {
    Fixture fixture(content, root / "sender-replay");
    const SessionStorage storage(fixture.home);
    Test::addFinancialWorld(*fixture.session.state());
    fixture.session.save(storage, content);
    auto prepared = prepareSession(storage, content, fixture.profile, {});
    fixture.session.publish(prepared, content);
    auto &state = *fixture.session.state();
    fixture.due();
    const auto due = *state.loanInterestNext;
    auto &queue = *state.worldSchedule;
    for (auto &event : queue.events)
        if (!isLoanInterestEvent(event)) event.date = due + 3 * period;
    std::ranges::sort(queue.events, [](const auto &a, const auto &b) {
        return std::tie(a.date, a.sequence) < std::tie(b.date, b.sequence);
    });
    queue.insertPack(due, Test::basePackEvent("loan-interest"));
    const auto sequence = queue.nextSequence;
    const auto firstNotice = state.messages.size();
    fixture.session.save(storage, content);
    const auto files = disk(fixture.home);
    std::optional<SessionState> accepted;
    bool unchanged = false;
    const auto notice = [&](std::span<const ScriptValue> args) -> const SessionMessage & {
        return accepted->messages.at(firstNotice + std::get<std::int64_t>(args[0]));
    };
    const auto source = Detail::readFile(root / "loan_interest_sender.lua", maxScriptSourceBytes);
    using enum ScriptKind;
    ScriptProgram replay(std::string(source.begin(), source.end()), "loan_interest_sender.lua", {
        {"dispatch", {String, Boolean, Boolean, Integer}, String, [&](auto args) {
            const auto &provider = std::get<std::string>(args[0]);
            const bool legacy = std::get<bool>(args[1]);
            const bool reopen = std::get<bool>(args[2]);
            const auto loan = std::get<std::int64_t>(args[3]);
            std::vector<fs::path> packs{base};
            if (provider != "default") packs.push_back(root / provider);
            if (legacy) packs.push_back(root / "cadence");
            const auto selected = ContentSet::load(packs, &data);
            GameSession game;
            auto opening = prepareSession(storage, selected, fixture.profile, {});
            game.publish(opening, selected);
            require(game.state()->sameWorld(state), "Sender replay changed the pending save during restore");
            require(loan >= 0 && loan <= INT32_MAX, "Invalid replay loan");
            if (loan) game.state()->account.loan = static_cast<std::int32_t>(loan);
            const auto before = encodeSessionRecord(*game.state(), selected);
            try {
                auto update = game.prepareWorldUpdate();
                game.commitSecurity(update);
            } catch (const std::exception &error) {
                unchanged = encodeSessionRecord(*game.state(), selected) == before;
                return std::string(error.what());
            }
            if (reopen) {
                const auto home = root / ("interest-continuation-" + provider + (legacy ? "-legacy" : ""));
                fs::copy(fixture.home, home, fs::copy_options::recursive);
                const SessionStorage continuation(home);
                game.save(continuation, selected);
                auto restored = prepareSession(continuation, selected, fixture.profile, {});
                game.publish(restored, selected);
            }
            accepted = *game.state();
            return std::string{};
        }},
        {"notice_count", {}, Integer, [&](auto) { return std::int64_t(accepted->messages.size() - firstNotice); }},
        {"sender", {Integer}, String, [&](auto args) { return notice(args).sender; }},
        {"noticed_address", {Integer}, String, [&](auto args) {
            return std::get<std::string>(notice(args).body.arguments.at("address"));
        }},
        {"noticed_loan", {Integer}, Integer, [&](auto args) {
            return std::get<std::int64_t>(notice(args).body.arguments.at("loan"));
        }},
        {"loan", {}, Integer, [&](auto) { return std::int64_t(accepted->account.loan); }},
        {"deadline", {Integer}, Integer, [&](auto args) {
            const auto &events = accepted->worldSchedule->events;
            const auto found = std::ranges::find(events, sequence + std::get<std::int64_t>(args[0]), &WorldEvent::sequence);
            return found != events.end() && isLoanInterestEvent(*found) ? std::int64_t(found->date) : 0;
        }},
        {"unchanged", {}, Boolean, [&](auto) { return unchanged; }},
        {"save_unchanged", {}, Boolean, [&](auto) { return disk(fixture.home) == files; }},
    });
    const std::array<ScriptValue, 3> args{state.findComputer(state.account.bank)->name, std::int64_t(due),
                                         state.account.bank};
    std::get<std::monostate>(replay.invoke("run", args));
}

void settlementReplay(const IcuData &data, const ContentSet &content, const fs::path &base, const fs::path &root) {
    Fixture fixture(content, root / "settlement-replay");
    auto &state = *fixture.session.state();
    Test::addFinancialWorld(state);
    Test::addPlayerFinancialAccounts(state);
    fixture.due();
    const auto due = *state.loanInterestNext;
    auto &queue = *state.worldSchedule;
    for (auto &event : queue.events)
        if (!isLoanInterestEvent(event)) event.date = due + 3 * period;
    std::ranges::sort(queue.events, {}, [](const auto &event) { return std::pair{event.date, event.sequence}; });
    const auto sequence = queue.nextSequence;
    const auto firstNotice = state.messages.size();
    const auto &accounts = *state.financial->playerAccounts;
    const SessionStorage storage(fixture.home);
    fixture.session.save(storage, content);
    const auto files = disk(fixture.home);
    nlohmann::json observed{
        {"due", due}, {"sequence", sequence}, {"player_number", state.account.number},
    };
    for (const std::string_view name : {"default", "settlement-reverse", "settlement-duplicate",
                                        "settlement-early", "settlement-incomplete"}) {
        std::vector packs{base};
        if (name != "default") packs.push_back(root / name);
        const auto selected = ContentSet::load(packs, &data);
        GameSession replay;
        auto opened = prepareSession(storage, selected, fixture.profile, {});
        replay.publish(opened, selected);
        const auto before = encodeSessionRecord(*replay.state(), selected);
        auto &result = observed[std::string(name)];
        bool rejected = false;
        try {
            auto update = replay.prepareWorldUpdate();
            replay.commitSecurity(update);
        } catch (const std::exception &) {
            rejected = true;
        }
        const auto &after = *replay.state();
        result["rejected"] = rejected;
        result["checkpoint_unchanged"] = disk(fixture.home) == files;
        if (rejected) {
            result["world_unchanged"] = encodeSessionRecord(after, selected) == before;
            continue;
        }
        result["rng_unchanged"] = after.randomSeed == state.randomSeed;
        const auto &schedule = *after.worldSchedule;
        result["queue"] = SessionRecordCodec::scheduleJson(schedule);
        for (const auto &event : schedule.events)
            if (isLoanInterestEvent(event))
                result["interest_events"].push_back({{"date", event.date}, {"sequence", event.sequence}});
        for (const auto &account : accounts)
            result["loans"].push_back(after.financialAccount(account).value().loan);
        for (const auto &message : std::span(after.messages).subspan(firstNotice))
            result["receipts"].push_back({{"account", std::get<std::int64_t>(message.body.arguments.at("account"))},
                {"loan", std::get<std::int64_t>(message.body.arguments.at("loan"))},
                {"date", message.date}});
        const auto continuationHome = root / ("settlement-saved-" + std::string(name));
        fs::copy(fixture.home, continuationHome, fs::copy_options::recursive);
        const SessionStorage continuation(continuationHome);
        replay.save(continuation, selected);
        auto restored = prepareSession(continuation, selected, fixture.profile, {});
        result["restored"] = restored.state()->sameWorld(*replay.state());
    }
    Test::checkJsonScenario(root / "scheduled_interest_settlement.lua", observed);
}

void selected(const IcuData &data, const fs::path &base, const fs::path &root, const fs::path &examples) {
    for (const auto name : {"loan-interest", "loan-terms"}) {
        const auto content = ContentSet::load({base, examples / (std::string("org.example.") + name)}, &data);
        Fixture f(content, root / (std::string("selected-") + name));
        f.due();
        auto accepted = f.session.prepareWorldUpdate();
        require(accepted.state().account.loan == (name == std::string_view("loan-interest") ? 3005 : 3042),
                "Shared update ignored a selected interest or annual-rate provider");
        f.session.commitSecurity(accepted);
    }
    const auto content = ContentSet::load({base, root / "retired-registry", root / "cadence"}, &data);
    Fixture f(content, root / "selected-cadence");
    f.due();
    const auto due = *f.session.state()->loanInterestNext;
    auto next = f.session.prepareWorldUpdate();
    require(next.state().loanInterestNext == due + 60 && next.state().account.loan == 3005,
            "Host replaced the selected successor with a native period");
    f.session.commitSecurity(next);
}
void failures(const IcuData &data, const ContentSet &content, const fs::path &base, const fs::path &root) {
    for (const auto name : {"second-error", "error", "terms-error", "overflow-charge"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        Fixture f(selected, root / (std::string("failure-") + name));
        if (name == std::string_view("second-error")) {
            armCaught(f.session, selected);
            queueMission(*f.session.state(), selected);
        }
        f.due(1);
        const auto before = f.encoded();
        const auto files = disk(f.home);
        rejects([&] { f.session.prepareWorldUpdate(); });
        rejects([&] { f.session.prepareWorldUpdate(); });
        require(f.encoded() == before && disk(f.home) == files, "Selected failure published a partial world");
    }
    for (const auto name : {"unknown", "error", "oversize"}) {
        Fixture f(content, root / (std::string("sender-") + name));
        f.due();
        f.session.save(SessionStorage(f.home), content);
        const auto selected = ContentSet::load({base, root / "names" / name}, &data);
        auto opening = prepareSession(SessionStorage(f.home), selected, f.profile, {});
        f.session.publish(opening, selected);
        const auto before = encodeSessionRecord(*f.session.state(), selected);
        const auto files = disk(f.home);
        require(!f.session.state()->findComputer(f.session.state()->account.bank), "Legacy name fixture gained a computer");
        rejects([&] { f.session.prepareWorldUpdate(); });
        require(encodeSessionRecord(*f.session.state(), selected) == before && disk(f.home) == files,
                "Invalid legacy name query changed accepted state or files");
        auto captured = *f.session.state();
        Test::addFinancialWorld(captured);
        Test::addPlayerFinancialAccounts(captured);
        captured.worldSchedule.reset();
        auto restored = decodeSessionRecord(encodeSessionRecord(captured, content), f.profile, selected);
        BankLoanTerms terms(selected);
        BankLoanInterest interest(selected, terms);
        auto charged = restored;
        auto settlement = interest.stageEvent(charged, *charged.loanInterestNext, LoanInterestPhase::Live);
        interest.settleEvent(charged, std::move(settlement));
        require(charged.messages.back().sender == restored.findComputer(restored.account.bank)->name &&
                    charged.account.loan == 3050,
                "Changed initializer replaced a saved bank computer name");
    }
    for (const auto kind : {"capacity", "identity"}) {
        Fixture f(content, root / kind);
        f.due(1);
        auto &s = *f.session.state();
        if (kind == std::string_view("capacity")) {
            auto message = s.messages.front();
            for (unsigned id = 2; id <= 255; ++id) {
                message.id = id;
                s.messages.push_back(message);
            }
            s.mail->nextMessageId = 256;
        } else if (kind == std::string_view("identity"))
            s.mail->nextMessageId = UINT32_MAX;
        const auto before = f.encoded();
        rejects([&] { f.session.prepareWorldUpdate(); });
        require(f.encoded() == before, "Late capacity/identity failure published the first event");
    }
    auto token = std::make_shared<std::atomic_bool>(false);
    Fixture cancelled(content, root / "cancelled", token);
    cancelled.due();
    const auto before = cancelled.encoded();
    auto pending = cancelled.session.prepareWorldUpdate();
    token->store(true);
    rejects([&] { cancelled.session.commitSecurity(pending); });
    require(cancelled.encoded() == before, "Cancellation published a prepared charge");
    const auto shared = ContentSet::load({base, root / "terms-shared"}, &data);
    Fixture terms(shared, root / "shared-terms-session");
    terms.due();
    const auto originalTerms = terms.encoded();
    auto heldTerms = terms.session.prepareWorldUpdate();
    rejects([&] { terms.session.bankLoanRate(3000); });
    rejects([&] { terms.session.commitSecurity(heldTerms); });
    require(terms.encoded() == originalTerms, "Retired shared terms allowed a prepared interest charge to publish");
    Fixture computer(content, root / "held-computer");
    auto heldComputer = computer.session.prepareSecurity(SecurityEvent::Update);
    computer.due();
    const auto changedComputer = computer.encoded();
    rejects([&] { computer.session.commitSecurity(heldComputer); });
    require(computer.encoded() == changedComputer, "Computer-only candidate bypassed newly due interest");
    Fixture stale(content, root / "stale");
    stale.due();
    for (const auto field : {"loan", "deadline", "sender", "queue"}) {
        auto pending = stale.session.prepareWorldUpdate();
        auto &s = *stale.session.state();
        if (field == std::string_view("loan"))
            ++s.account.loan;
        else if (field == std::string_view("deadline")) {
            Test::setInterestDeadline(s, *s.loanInterestNext + 1);
        }
        else if (field == std::string_view("sender"))
            s.messages[0].sender = "changed";
        else
            ++s.mail->nextMessageId;
        const auto changed = stale.encoded();
        rejects([&] { stale.session.commitSecurity(pending); });
        require(stale.encoded() == changed, "Stale candidate replaced a changed canonical field");
    }
}
void staleWorldFields(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "stale-world-fields");
    f.due();
    const auto original = *f.session.state();
    const std::pair<const char *, std::function<void(SessionState &)>> changes[]{
        {"profile release", [](auto &s) { s.profile.identity->releases.begin()->second = "9.8.7"; }},
        {"host facts", [](auto &s) { s.hosts.front().targetable = !s.hosts.front().targetable.value_or(false); }},
        {"message arguments", [](auto &s) { s.messages.front().body.arguments["changed"] = std::int64_t(1); }},
        {"saved route", [](auto &s) { s.savedRoute.push_back("127.0.0.1"); }},
        {"draft", [](auto &s) { s.draft.body = "intervening edit"; }},
        {"offer identity", [](auto &s) { ++s.missionBoard->nextMissionId; }},
        {"event identity", [](auto &s) { ++s.worldSchedule->nextSequence; }},
        {"population phase", [](auto &s) { if (s.population) s.population.reset(); else s.population.emplace(); }},
        {"social phase", [](auto &s) { if (s.socialSecurity) s.socialSecurity.reset(); else s.socialSecurity.emplace(); }},
        {"criminal phase", [](auto &s) { if (s.criminal) s.criminal.reset(); else s.criminal.emplace(); }},
    };
    for (const auto &[name, mutate] : changes) {
        auto pending = f.session.prepareWorldUpdate();
        auto &state = *f.session.state();
        mutate(state);
        const auto changed = state;
        bool rejected = false;
        try { f.session.commitSecurity(pending); }
        catch (const std::exception &) { rejected = true; }
        require(rejected, std::string("Stale world accepted: ") + name);
        require(state.sameWorld(changed) && state.generation == changed.generation,
                "Rejected world candidate published partial effects");
        state = original;
    }
}
void benchmark(const ContentSet &content, const fs::path &root) {
    const CompanyWorldSource source{
        [] { return Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; },
        [](std::string_view key) {
            std::string data;
            if (key == "data/wordlist.txt") data = "alpha\nbravo\ncharlie\n";
            else {
                const std::map<std::string_view, std::string_view> pools{
                    {"data/companya.txt", "Company"}, {"data/companyb.txt", "Suffix"},
                    {"data/fornames.txt", "First"}, {"data/surnames.txt", "Last"},
                    {"data/agentaliases.txt", "Alias"}};
                const auto prefix = pools.at(key);
                for (unsigned i = 0; i < 160; ++i) data += std::string(prefix) + std::to_string(i) + '\n';
            }
            return std::vector<std::uint8_t>(data.begin(), data.end());
        }};
    Fixture f(content, root / "benchmark", {}, &source);
    auto &state = *f.session.state();
    state.worldNextUpdate = state.date;
    const auto snapshot = state;
    const auto encoded = encodeSessionRecord(snapshot, content);
    const auto measure = [](const char *name, unsigned count, auto operation) {
        const auto start = std::chrono::steady_clock::now();
        for (unsigned i = 0; i < count; ++i) operation();
        const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        std::cout << name << ": " << ms / count << " ms/operation (" << count << ")\n";
    };
    std::cout << "Synthetic world: " << state.hosts.size() << " hosts, "
              << (state.population ? state.population->people.size() : 0) << " people\n";
    measure("Encoded world guard", 32, [&] { require(encodeSessionRecord(state, content) == encoded, "Guard changed"); });
    measure("Value world guard", 32, [&] { require(state.sameWorld(snapshot), "Guard changed"); });
    measure("Snapshot ordinary update", 128, [&] {
        auto change = f.session.prepareWorldUpdate();
        f.session.commitSecurity(change);
    });
    measure("Ordinary update", 128, [&] {
        auto change = f.session.updateWorld();
        require(!change, "Ordinary frame allocated a world preview");
    });
    measure("World dispatch", 16, [&] {
        state.worldNextUpdate = state.date - 1;
        auto change = f.session.updateWorld();
        require(change.has_value(), "Dispatch omitted its world preview");
        f.session.commitSecurity(*change);
    });
}
void lightweightUpdates(const ContentSet &content, const fs::path &root, bool customGate = false) {
    Fixture reference(content, root / "reference"), live(content, root / "live");
    if(!customGate) {
        Test::captureCaughtTestMachine(reference.session,content,SessionStorage(reference.home));
        Test::captureCaughtTestMachine(live.session,content,SessionStorage(live.home));
    }
    const auto both = [&](auto operation) {
        operation(reference.session);
        operation(live.session);
    };
    const auto tick = [&](bool preview, bool caught = false) {
        const auto original = live.encoded();
        auto expected = reference.session.prepareWorldUpdate();
        auto actual = live.session.updateWorld();
        require(bool(actual) == preview, "Frame preview disagrees with the selected rule");
        if (actual) {
            require(live.encoded() == original && actual->state().sameWorld(expected.state()) &&
                        actual->caught() == caught && actual->outcome() == expected.outcome(),
                    "Frame preparation published effects or changed its result");
            live.session.commitSecurity(*actual);
        } else require(!expected.dispatchesWorld() && !expected.caught(), "Frame bypassed world publication");
        reference.session.commitSecurity(expected);
        require(live.encoded() == reference.encoded(), "Frame and snapshot updates diverged");
    };
    both([](auto &s) { s.state()->worldNextUpdate = s.state()->date; });
    if (customGate) {
        both([](auto &s) { Test::setInterestDeadline(*s.state(), s.state()->date - 1); });
        tick(false);
        tick(true);
        require(live.session.state()->account.loan == 3050, "Selected gate did not release the first due charge");
        both([](auto &s) {
            s.state()->date += 8;
            Test::setInterestDeadline(*s.state(), s.state()->date - 1);
        });
        tick(false);
        tick(true);
        require(live.session.state()->account.loan == 3151, "Selected gate did not release the second due charge");
        return;
    }
    tick(false);
    both([&](auto &s) { queueMission(*s.state(), content); s.state()->date = s.state()->worldNextUpdate + 1; });
    tick(true);
    both([&](auto &s) {
        s.state()->rememberCode({"128.185.0.4", userIdAccessCode("admin", "rosebud")});
        auto connection = s.prepareConnection({"127.0.0.1", "128.185.0.4"}, true, content);
        s.commitConnection(connection);
        s.state()->date = s.state()->worldNextUpdate;
    });
    tick(false);
    both([](auto &s) {
        auto target = s.prepareSecurity(SecurityEvent::PasswordTarget);
        s.commitSecurity(target);
        s.state()->date += 3;
    });
    tick(true, true);
    live.due();
    const auto loan = live.session.state()->account.loan;
    auto pending = live.session.updateWorld();
    require(pending && pending->state().account.loan == 3050 && live.session.state()->account.loan == loan,
            "Due interest did not prepare a deferred charge");
    live.session.state()->draft.body = "changed during presentation preparation";
    const auto changed = live.encoded();
    rejects([&] { live.session.commitSecurity(*pending); });
    require(live.encoded() == changed, "Stale frame candidate published partial effects");
    live.session.state()->draft = reference.session.state()->draft;
    auto held = live.session.updateWorld();
    require(held.has_value(), "Due world lost its preview after rejection");
    live.session.save(SessionStorage(live.home), content);
    const auto generation = live.session.state()->generation;
    live.session.commitSecurity(*held);
    require(live.session.state()->generation == generation && live.session.state()->account.loan == 3050,
            "Frame publication lost the due charge or replaced a newer save generation");
}
void lightweightFailures(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "idle-failure");
    f.session.state()->worldNextUpdate = f.session.state()->date;
    require(!f.session.updateWorld(), "First custom idle tick dispatched");
    const auto original = f.encoded();
    rejects([&] { (void)f.session.updateWorld(); });
    require(f.encoded() == original, "Failed idle rule published state");
}
void openingSweep(const IcuData &data, const ContentSet &content, const fs::path &base, const fs::path &root) {
    Fixture fixture(content, root / "opening-sweep");
    fixture.due();
    auto seed = *fixture.session.state();
    seed.generation = 0;
    seed.bootComplete = false;
    seed.companyWorld.emplace();
    queueMission(seed, content);
    const auto firstMessage = seed.messages.size();
    const auto script = Detail::readFile(root / "opening_world_sweep.lua", maxScriptSourceBytes);
    for (const std::string name : {"default", "opening-events-first", "opening-failed", "opening-duplicate",
                                   "opening-omitted", "opening-selected", "opening-selected-failure",
                                   "opening-selected-foreign", "opening-selected-invalid", "worker-selected-sweep",
                                   "opening-update-failure", "opening-update-initializer",
                                   "opening-interest-deferred", "opening-interest-failure"}) {
        const auto directories = name == "worker-selected-sweep" ? std::vector{root / name} : std::vector{base, root / name};
        const auto selected = name == "default" ? content : ContentSet::load(directories, &data);
        auto candidate = seed;
        SessionSecurity security(selected, candidate, {});
        using enum ScriptKind;
        ScriptProgram scenario(std::string(script.begin(), script.end()), "opening_world_sweep.lua", {
            {"advance", {}, String, [&](auto) -> std::string {
                try {
                    security.advanceOpening(candidate, {});
                    return {};
                } catch (const std::exception &error) {
                    return error.what();
                }
            }},
            {"contains", {String, String}, Boolean, [](auto args) {
                return std::get<std::string>(args[0]).find(std::get<std::string>(args[1])) != std::string::npos;
            }},
            {"unchanged", {}, Boolean, [&](auto) { return candidate.sameWorld(seed); }},
            {"cursor", {}, Integer, [&](auto) { return std::int64_t(candidate.worldNextUpdate); }},
            {"date", {}, Integer, [&](auto) { return std::int64_t(candidate.date); }},
            {"loan", {}, Integer, [&](auto) { return std::int64_t(candidate.account.loan); }},
            {"next_interest", {}, Integer, [&](auto) {
                return std::int64_t(candidate.loanInterestNext.value()) - seed.loanInterestNext.value();
            }},
            {"interest_notices", {}, Integer, [&](auto) {
                return std::int64_t(std::ranges::count_if(std::span(candidate.messages).subspan(firstMessage),
                    [](const auto &message) { return message.subject.key == "hacker-elite:loan-interest.subject"; }));
            }},
            {"speed", {}, Integer, [&](auto) { return std::int64_t(candidate.speed); }},
            {"pending_mail", {}, Integer, [&](auto) { return std::int64_t(candidate.mail->pending.size()); }},
            {"new_messages", {}, Integer, [&](auto) { return std::int64_t(candidate.messages.size() - firstMessage); }},
            {"first_new_subject", {}, String, [&](auto) { return candidate.messages.at(firstMessage).subject.key; }},
        });
        const std::array<ScriptValue, 1> args{name};
        scenario.invoke("run", args);
    }
}
void disconnectedSweep(const IcuData &data, const ContentSet &content, const fs::path &base, const fs::path &root) {
    const auto run = [&](const ContentSet &selected, std::string_view name, bool reverse, bool reject) {
        Fixture fixture(selected, root / (std::string("live-") + std::string(name)));
        fixture.due();
        auto &state = *fixture.session.state();
        queueMission(state, selected);
        const auto firstMessage = state.messages.size();
        const auto before = fixture.encoded();
        if (reject) {
            rejects([&] { fixture.session.prepareWorldUpdate(); });
            require(fixture.encoded() == before, "Failed disconnected sweep published its cursor or effects");
            return;
        }
        auto tick = fixture.session.prepareWorldUpdate();
        const auto &candidate = tick.state();
        require(fixture.encoded() == before && tick.completedMissions() == 1 && candidate.account.loan == 3050 &&
                    candidate.messages.size() > firstMessage + 1 && candidate.worldNextUpdate == state.date + 2,
                "Disconnected sweep omitted work or changed live state before publication");
        const bool interestFirst = candidate.messages[firstMessage].subject.key == "hacker-elite:loan-interest.subject";
        require(interestFirst == reverse, "Disconnected sweep disregarded the selected mail order");
        const auto expected = candidate;
        fixture.session.commitSecurity(tick);
        require(state.sameWorld(expected), "Disconnected sweep publication lost its candidate effects");
    };
    run(content, "default", false, false);
    run(ContentSet::load({base, root / "disconnected-events-first"}, &data), "events-first", true, false);
    for (const auto name : {"failed", "duplicate", "omitted"})
        run(ContentSet::load({base, root / (std::string("disconnected-") + name)}, &data), name, false, true);
}
void disconnectedAdmission(const IcuData &data, const fs::path &base, const fs::path &root) {
    const auto script = Detail::readFile(root / "live_world_sweep.lua", maxScriptSourceBytes);
    for (const std::string name : {"admit-idle-sweep", "skip-idle-sweep", "omit-idle-dispatch",
                                   "admit-idle-default", "decline-snapshot", "decline-unknown-schedule",
                                   "decline-recipient-mail", "missing-recipient-state",
                                   "selected-sweep", "selected-sweep-failure", "selected-sweep-foreign",
                                   "selected-sweep-invalid", "worker-selected-sweep"}) {
        const auto packs = name == "missing-recipient-state" ? std::vector{base}
            : name == "worker-selected-sweep" ? std::vector{root / name}
            : std::vector{base, root / name};
        const auto content = ContentSet::load(packs, &data);
        Fixture fixture(content, root / (name + "-profile"));
        auto &state = *fixture.session.state();
        state.worldNextUpdate = state.date - 1;
        Test::setInterestDeadline(state, state.date + 100);
        require(state.date <= state.worldSchedule->events.front().date && state.mail->pending.empty(),
                "Admission fixture requires an empty due prefix and no mail");
        auto before = fixture.encoded();
        std::optional<SessionSecurityChange> candidate;
        const auto firstMessage = state.messages.size();
        using enum ScriptKind;
        ScriptProgram scenario(std::string(script.begin(), script.end()), "live_world_sweep.lua", {
            {"prepare", {Boolean}, String, [&](auto args) -> std::string {
                try {
                    if (std::get<bool>(args[0]))
                        candidate.emplace(fixture.session.prepareWorldUpdate());
                    else
                        candidate.emplace(fixture.session.prepareLiveWorldUpdate());
                    return {};
                } catch (const std::exception &error) {
                    return error.what();
                }
            }},
            {"has_world", {}, Boolean, [&](auto) { return candidate->preview() || candidate->dispatchesWorld(); }},
            {"contains", {String, String}, Boolean, [](auto args) {
                return std::get<std::string>(args[0]).find(std::get<std::string>(args[1])) != std::string::npos;
            }},
            {"first_new_subject", {}, String, [&](auto) { return candidate->state().messages.at(firstMessage).subject.key; }},
            {"detached_matches", {}, Boolean, [&](auto) {
                auto capture = DetachedWorldUpdate::capture(fixture.session);
                require(capture.has_value(), "Selected bundled sweep could not detach");
                auto detached = std::move(*capture).evaluate(0, {});
                require(DetachedWorldUpdate::reattach(fixture.session, detached), "Detached sweep could not reattach");
                const bool same = detached.state().sameWorld(candidate->state());
                candidate.emplace(std::move(detached));
                return same;
            }},
            {"publish", {}, Nil, [&](auto) -> ScriptValue {
                fixture.session.commitSecurity(candidate.value());
                candidate.reset();
                return {};
            }},
            {"unchanged", {}, Boolean, [&](auto) { return fixture.encoded() == before; }},
            {"cursor", {}, Integer, [&](auto) { return std::int64_t(state.worldNextUpdate); }},
            {"queue_mail", {}, Nil, [&](auto) -> ScriptValue {
                state.worldNextUpdate = state.date - 1;
                queueMission(state, content);
                before = fixture.encoded();
                return {};
            }},
            {"pending_mail", {}, Integer, [&](auto) { return std::int64_t(state.mail->pending.size()); }},
            {"loan", {}, Integer, [&](auto) { return std::int64_t(state.account.loan); }},
            {"speed", {}, Integer, [&](auto) { return std::int64_t(state.speed); }},
            {"forget_recipient_state", {}, Nil, [&](auto) -> ScriptValue {
                state.mail.reset();
                before = fixture.encoded();
                return {};
            }},
            {"forget_schedule", {}, Nil, [&](auto) -> ScriptValue {
                state.worldSchedule.reset();
                before = fixture.encoded();
                return {};
            }},
            {"make_due", {}, Nil, [&](auto) -> ScriptValue {
                fixture.due();
                if (name == "worker-selected-sweep") state.speed = 3;
                before = fixture.encoded();
                return {};
            }},
        });
        const std::array<ScriptValue, 1> args{name};
        scenario.invoke("run", args);
    }
}

void mailOrder(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "mail-order");
    Test::captureCaughtTestMachine(f.session,content,SessionStorage(f.home));
    f.due();
    auto &s = *f.session.state();
    armCaught(f.session, content);
    queueMission(s, content);
    const auto before = f.encoded();
    auto change = f.session.prepareWorldUpdate();
    require(f.encoded() == before && change.caught() && change.outcome() == SecurityCaughtOutcome::Disconnect &&
                change.completedMissions() == 1 && change.state().messages.size() == 4 &&
                formatSessionText(content, "en", change.state().messages[1].subject) == "Mission completed" &&
                change.state().messages.back().sender == "Uplink International Bank" &&
                change.state().messages.back().id == 4 && change.state().account.loan == 3050,
            "Interest ran before recipient mail or fabricated a mission completion");
    f.session.commitSecurity(change);
    require(!s.connected && s.findHost("128.185.0.4")->recentHacks.recent == 1,
            "Interest publication lost the earlier computer result");
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5 && argc != 6)
            return 2;
        const IcuData data{fs::path(argv[1])};
        const fs::path base(argv[2]), root(argv[3]), examples(argv[4]);
        const auto content = ContentSet::load({base}, &data);
        if (argc == 6) {
            const fs::path option(argv[5]);
            if (option == "--benchmark")
                benchmark(content, root);
            else if (option == "--settlement")
                settlementReplay(data, content, base, root);
            else
                return 2;
            return 0;
        }
        registration(data, content, base, root);
        defaults(content, root);
        catchUp(content, root);
        pairedInterest(data, content, base, root);
        cutoffReplay(data, content, base, root);
        senderReplay(data, content, base, root);
        selected(data, base, root, examples);
        failures(data, content, base, root);
        staleWorldFields(content, root);
        mailOrder(content, root);
        openingSweep(data, content, base, root);
        disconnectedSweep(data, content, base, root);
        disconnectedAdmission(data, base, root);
        fs::create_directory(root / "frame-default");
        lightweightUpdates(content, root / "frame-default");
        const auto gate = ContentSet::load({base, root / "idle-gate"}, &data);
        fs::create_directory(root / "frame-custom");
        lightweightUpdates(gate, root / "frame-custom", true);
        lightweightFailures(ContentSet::load({base, root / "idle-error"}, &data), root);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
