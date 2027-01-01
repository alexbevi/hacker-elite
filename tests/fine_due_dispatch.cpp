// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "debug/log.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "lua_json_scenario.h"
#include "scheduled_event_fixture.h"
#include "session_record_frame.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

using namespace HackerElite;
namespace {
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
Json describe(const SessionState &state, bool includeReason) {
    Json missions = Json::array(), events = Json::array();
    for (const auto &mission : state.missions) missions.push_back(mission.id);
    for (const auto &event : state.worldSchedule->events) {
        const bool bundled = event.pack.owner == "hacker-elite";
        Json item{{"kind", bundled ? event.pack.name : "pack"}, {"date", event.date}, {"sequence", event.sequence}};
        if (!bundled) {
            item["owner"] = event.pack.owner;
            item["name"] = event.pack.name;
        }
        if (event.seizure) {
            const auto &reason = event.seizure->reason;
            item["amount"] = std::get<std::int64_t>(reason.arguments.at("amount"));
            if (includeReason) {
                item["producer"] = reason.behavior;
                item["reason"] = reason.key;
            }
        }
        events.push_back(std::move(item));
    }
    return {{"missions", missions}, {"events", events}, {"next", state.worldSchedule->nextSequence},
        {"world_next", state.worldNextUpdate}, {"messages", state.messages.size()}};
}
Json run(const ContentSet &content, const fs::path &root, const Json &cases, bool includeReason) {
    Json output = Json::array();
    for (const auto &test : cases) {
        const auto home = root / ("profile-" + std::to_string(output.size())); fs::create_directory(home);
        OnboardingProfile profile{{"Agent", "fine-dispatch-private"}, {3, true},
            OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)};
        OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Profile fixture failed");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        SessionStorage storage(home);
        auto opening = prepareSession(storage, content, profile, [&](ScriptCancellation token) {
            return createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345), token);
        });
        GameSession session; session.publish(opening, content);
        auto &initial = *session.state(); initial.bootComplete = true; initial.speed = 1;
        const auto ordinary = initial.missions.front(); initial.missions.clear();
        std::uint32_t id = 1;
        for (const auto &row : test.value("missions", Json::array())) {
            auto mission = ordinary; mission.id = id++;
            if (!row.is_null()) {
                mission.type = 20; mission.data.clear(); mission.displayFile.clear();
                mission.target = initial.account.bank;
                mission.fine = FineObjective{{mission.target,50}, "Agent", row.value("amount",500), row.value("due",1u), ordinary.details};
                mission.paymentStatus = -1; mission.payment = 0;
            }
            initial.missions.push_back(std::move(mission));
        }
        initial.missionBoard = SessionMissionBoard{id,{}};
        initial.date = test.value("now",100000u); initial.worldNextUpdate = 0;
        initial.gateway.instanceId = 17;
        initial.loanInterestNext = 4000000000u;
        initial.worldSchedule.emplace(); auto &schedule = *initial.worldSchedule;
        schedule.insertPack(*initial.loanInterestNext, Test::basePackEvent("loan-interest"));
        schedule.insertPack(test.value("event",99999u), Test::basePackEvent("mission-due-check"));
        schedule.missionDueEnabled = true;
        if (test.contains("extra_event")) {
            const auto &extra = test.at("extra_event");
            schedule.insertPack(extra.at("date").get<std::uint32_t>(),
                {extra.at("owner").get<std::string>(), extra.at("name").get<std::string>(), "", true});
        }
        const bool paired = test.contains("second_event");
        if (paired) schedule.insertPack(test.at("second_event").get<std::uint32_t>(), Test::basePackEvent("mission-due-check"));
        const auto continueAt = test.value("continue_at", 0u);
        const bool reload = test.value("reload", false);
        if (paired || reload || continueAt) {
            // Retain every other startup phase so opening cannot synthesize one.
            if (initial.companyWorld) schedule.insertPack(4000000001u, Test::basePackEvent("mission-generation"));
            schedule.insertPack(4000000002u, Test::basePackEvent("security-reset"));
            schedule.insertPack(4000000003u, Test::basePackEvent("offer-expiry"));
        }
        if (test.value("capacity", false)) while (schedule.events.size() < 256)
            schedule.insertLegal(arrestEventName, 4000000004u, {"Captured", ordinary.details, {}, {}});
        if (test.value("last_sequence", false)) schedule.nextSequence = UINT64_MAX-1;
        if (test.value("paid", false)) {
            const auto &mission = initial.missions.front(); const auto claim = formatSessionText(content,"en",mission.description);
            initial.mail->pending.push_back({initial.mail->nextQueueId++, initial.date-1, "PLAYER", mission.contact,
                {mission.contact,"Ignored","Confirm\n"+claim,{},{{mission.id,claim}}}});
        }
        initial.validate(content);
        if (paired) {
            auto expected = initial;
            session.save(storage, content);
            const auto selected = storage.load(profile, content);
            require(selected.has_value(), "Cannot read saved daily fixture");
            Test::writeLegacyRecurringRows(home / ("Agent.state" + std::to_string(selected->slot)),
                                           selected->record, {"mission-due-check"});
            auto restored = prepareSession(storage, content, profile, {});
            require(restored.state()->sameWorld(expected), "Opening changed the paired daily deadlines or sequence");
            session.publish(restored, content);
        }
        auto &state = *session.state();
        const auto before = encodeSessionRecord(state,content); const auto messages = state.messages.size();
        Debug::configure(test.value("logging",false) ? Debug::Configuration{3,
            (std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)) |
            (std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Mission))} : Debug::Configuration{});
        try {
            auto pending = session.prepareWorldUpdate();
            require(encodeSessionRecord(state,content) == before, "Preparation changed the live world");
            auto after = pending.state();
            const bool preservesFacts = after.randomSeed == state.randomSeed && after.account == state.account &&
                after.financial == state.financial && after.uplinkRating == state.uplinkRating &&
                after.neuromancerRating == state.neuromancerRating;
            if (test.value("stale",false)) {
                ++state.worldSchedule->nextSequence;
                bool rejected = false; try { session.commitSecurity(pending); } catch (const std::exception &) { rejected = true; }
                --state.worldSchedule->nextSequence;
                require(rejected && encodeSessionRecord(state, content) == before, "Stale daily candidate published");
                output.push_back({{"stale", true}, {"preserves_facts", preservesFacts}});
                continue;
            }
            const auto completed = pending.completedMissions();
            session.commitSecurity(pending);
            require(state.sameWorld(after), "Daily publication lost part of its candidate");
            auto item = describe(state, includeReason); item["message_delta"] = state.messages.size()-messages;
            item["completed"] = completed;
            item["preserves_facts"] = preservesFacts;
            const auto encoded = encodeSessionRecord(state,content);
            require(decodeSessionRecord(encoded,profile,content).sameWorld(state), "Daily candidate lost saved cursor or requests");
            if (reload) {
                storage.save(state,content);
                auto restored = prepareSession(storage,content,profile,{}); session.publish(restored,content);
                require(session.state()->worldSchedule == after.worldSchedule, "Opening changed the known cursor");
            }
            if (reload || continueAt) {
                auto &live = *session.state();
                live.date = continueAt ? continueAt : live.date + 200000;
                live.worldNextUpdate = 0;
                const auto snapshot = encodeSessionRecord(live,content);
                if (test.value("expect_continuation_error", false)) {
                    const auto saved = storage.load(profile, content);
                    require(saved.has_value(), "Saved continuation requires a selected save");
                    bool rejected = false;
                    try {
                        (void)session.prepareWorldUpdate();
                    } catch (const std::exception &) {
                        rejected = true;
                    }
                    require(rejected && encodeSessionRecord(live,content) == snapshot,
                            "Failed saved continuation published a partial world");
                    (void)storage.verifyCurrent(profile, content, *saved);
                    item["continuation_rejected"] = true;
                } else {
                    auto next = session.prepareWorldUpdate();
                    require(encodeSessionRecord(live,content) == snapshot, "Saved continuation mutated before publication");
                    session.commitSecurity(next); item["continued"] = describe(live, includeReason);
                }
            }
            output.push_back(std::move(item));
        } catch (const std::exception &) {
            if (!test.value("expect_error",false)) throw;
            require(encodeSessionRecord(state,content) == before, "Failed daily candidate published a partial world");
            output.push_back({{"error",true}});
        }
    }
    return output;
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        if (argc == 4 && fs::path(argv[1]) == "--verify") {
            const fs::path transcript(argv[2]);
            std::ifstream input(transcript);
            const auto results = Json::parse(input);
            Test::checkJsonScenario(fs::path(argv[3]), results, {.hostCalls = 4096});
            return 0;
        }
        require(argc==4 || argc==5,"Expected DATA BASE ROOT [REPLACEMENT] or --verify RESULTS SCENARIO");
        const IcuData data{fs::path(argv[1])}; std::vector<fs::path> packs{fs::path(argv[2])};
        if (argc==5) packs.emplace_back(argv[4]); const auto content=ContentSet::load(packs,&data);
        const fs::path root(argv[3]); Json cases; std::ifstream(root/"cases.json") >> cases;
        const auto scenario = root / "scenario.lua";
        const bool check = fs::exists(scenario);
        const auto results = run(content, root, cases, check);
        if (check) Test::checkJsonScenario(scenario, results);
        std::cout << results.dump() << '\n';
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
