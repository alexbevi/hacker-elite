// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <algorithm>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool condition) {
    if (!condition) throw std::runtime_error("Invalid pack simulation test state");
}

void checkDispatchPolicy(const WorldSchedule &schedule, const fs::path &file) {
    const auto bytes = Detail::readFile(file, maxScriptSourceBytes);
    using enum ScriptKind;
    ScriptProgram scenario(std::string(bytes.begin(), bytes.end()), "world_dispatch_policy.lua", {
        {"record_text", {String, String}, String, [&](auto args) -> ScriptValue {
            const auto &record = schedule.records.at(std::get<std::string>(args[0]));
            return std::get<std::string>(record.fields.at(std::get<std::string>(args[1])));
        }},
        {"pending_payloads", {String}, String, [&](auto args) -> ScriptValue {
            const auto &owner = std::get<std::string>(args[0]);
            std::string payloads;
            for (const auto &event : schedule.events)
                if (event.pack && event.pack->owner == owner) payloads += event.pack->payload;
            return payloads;
        }},
    });
    require(std::holds_alternative<std::monostate>(scenario.invoke("check")));
}

void checkInterestRule(const SessionState &state, const fs::path &file, bool deferred) {
    const auto bytes = Detail::readFile(file, maxScriptSourceBytes);
    ScriptProgram scenario(std::string(bytes.begin(), bytes.end()), "selected_loan_interest.lua", {
        {"event_date", {ScriptKind::String, ScriptKind::String}, ScriptKind::Integer, [&](auto args) -> ScriptValue {
            const auto &owner = std::get<std::string>(args[0]);
            const auto &name = std::get<std::string>(args[1]);
            const auto &events = state.worldSchedule->events;
            const auto event = std::ranges::find_if(events, [&](const auto &entry) {
                return entry.pack && entry.pack->owner == owner && entry.pack->name == name;
            });
            require(event != events.end());
            return std::int64_t(event->date);
        }},
    });
    require(!state.messages.empty());
    const auto &notice = state.messages.back();
    const std::array<ScriptValue, 5> args{std::int64_t(state.account.loan), notice.subject.behavior,
                                          notice.subject.key, std::int64_t(notice.date), std::int64_t(state.date)};
    require(std::holds_alternative<std::monostate>(scenario.invoke(deferred ? "check_deferred" : "check", args)));
}

void checkOpeningEvents(const SessionState &state, const fs::path &file, const fs::path &mode) {
    const auto bytes = Detail::readFile(file, maxScriptSourceBytes);
    const auto &events = state.worldSchedule->events;
    const auto findEvent = [&](auto args) {
        const auto &owner = std::get<std::string>(args[0]);
        const auto &name = std::get<std::string>(args[1]);
        return std::ranges::find_if(events, [&](const auto &entry) {
            return isStatelessPackEvent(entry, owner, name);
        });
    };
    using enum ScriptKind;
    ScriptProgram scenario(std::string(bytes.begin(), bytes.end()), "opening_seeder_order.lua", {
        {"event_sequence", {String, String}, Integer, [&](auto args) -> ScriptValue {
            const auto event = findEvent(args);
            require(event != events.end());
            return std::int64_t(event->sequence);
        }},
        {"event_date", {String, String}, Integer, [&](auto args) -> ScriptValue {
            const auto event = findEvent(args);
            return event == events.end() ? std::int64_t(-1) : std::int64_t(event->date);
        }},
        {"event_payload", {String, String}, String, [&](auto args) -> ScriptValue {
            const auto event = findEvent(args);
            require(event != events.end());
            return event->pack->payload;
        }},
    });
    if (mode == "check-queue-only-successor") {
        const std::array<ScriptValue, 1> args{std::int64_t(state.date)};
        scenario.invoke("check_queue_only_successor", args);
    } else {
        const std::array<ScriptValue, 1> args{mode == "check-reversed-opening-seeder-order"};
        scenario.invoke("check", args);
    }
}

bool rejectsLater(const fs::path &mode) {
    return mode == "reject-order" || mode == "reject-insertion" || mode == "reject-flow";
}

void advance(GameSession &session, const fs::path &mode) {
    auto &live = *session.state();
    const auto &events = live.worldSchedule->events;
    const auto pending = std::ranges::find_if(events, [](const auto &event) {
        return event.pack && event.pack->owner != "hacker-elite";
    });
    const bool rejectLater = rejectsLater(mode);
    if (mode == "later" || rejectLater) live.date += 120;
    else {
        require(pending != events.end());
        live.date = pending->date + (mode == "equal" ? 0 : 1);
    }
    live.worldNextUpdate = live.date - 1;
    const auto before = live;
    if (mode == "reject" || rejectLater) {
        try {
            session.prepareWorldUpdate();
        } catch (const std::exception &error) {
            const auto message = std::string_view(error.what());
            if (mode == "reject-order" && message.find("Due world-event order") == message.npos) throw;
            if (mode == "reject-insertion" && message.find("Scheduled world event evaluation failed") == message.npos) throw;
            if (mode == "reject-flow" && message.find("World scheduler flow") == message.npos) throw;
            require(live.sameWorld(before));
            return;
        }
        throw std::runtime_error("Unexpected acceptance of broken event");
    }
    auto discarded = session.prepareWorldUpdate();
    auto update = session.prepareWorldUpdate();
    require(live.sameWorld(before) && update.state().sameWorld(discarded.state()));
    session.commitSecurity(update);
    const auto accepted = live;
    try {
        session.commitSecurity(discarded);
    } catch (const std::exception &) {
        require(live.sameWorld(accepted));
        return;
    }
    throw std::runtime_error("Stale world published twice");
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc < 5) return 2;
        const IcuData data{fs::path(argv[1])};
        const fs::path home(argv[2]), mode(argv[3]);
        std::vector<fs::path> packs;
        for (int i = 4; i < argc; ++i) packs.emplace_back(argv[i]);
        const auto content = ContentSet::load(packs, &data);
        const SessionStorage storage(home);
        const OnboardingProfiles profiles(home);
        OnboardingProfile profile;
        if (mode == "new") {
            profile = {{"Agent", "synthetic"}, {3, true}, OnboardingProfile::Stage::GatewaySelected,
                       captureOnboardingIdentity(content)};
            require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded());
        }
        require(profiles.load("Agent", profile).succeeded());
        if (mode == "inspect") {
            require(storage.load(profile, content).has_value());
            return 0;
        }
        auto opening = prepareSession(storage, content, profile, [&](ScriptCancellation cancellation) {
            require(mode == "new");
            return createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                 SessionRandom(12345), cancellation);
        });
        GameSession session;
        session.publish(opening, content);
        if (mode == "open") return 0;
        if (mode == "check-dispatch-policy") {
            checkDispatchPolicy(*session.state()->worldSchedule, home / "world_dispatch_policy.lua");
            return 0;
        }
        if (mode == "check-interest-rule" || mode == "check-interest-deferred") {
            checkInterestRule(*session.state(), home / "selected_loan_interest.lua", mode == "check-interest-deferred");
            return 0;
        }
        if (mode == "check-opening-seeder-order" || mode == "check-reversed-opening-seeder-order" ||
            mode == "check-queue-only-successor") {
            checkOpeningEvents(*session.state(), home / "opening_seeder_order.lua", mode);
            return 0;
        }
        if (mode == "new") {
            auto &state = *session.state();
            state.bootComplete = true;
            if (packs.size() == 1) {
                for (auto &event : state.worldSchedule->events) {
                    const auto kind = Test::legacyFixtureEventKind(event);
                    if (kind == WorldEventKind::Pack) continue;
                    if (kind == WorldEventKind::NpcMissionAttempt)
                        event.agent = std::string(npcAttemptInvestigator(event));
                    if (kind == WorldEventKind::MissionDeadline)
                        event.mission = missionDeadlineAssignment(event);
                    if (kind == WorldEventKind::GatewayExchange)
                        event.exchange = gatewayExchangeOrder(event);
                    if (isHardwareEvent(kind))
                        event.hardware = hardwareEventOrder(event);
                    if (kind == WorldEventKind::BankRobbery)
                        event.robbery = bankRobberyEventData(event);
                    if (kind == WorldEventKind::PlotScene)
                        event.legacyPlot = event.plotScene();
                    event.kind = kind;
                    event.pack.reset();
                }
            }
        }
        else if (mode != "save") advance(session, mode);
        if (mode != "reject" && !rejectsLater(mode)) session.save(storage, content);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
