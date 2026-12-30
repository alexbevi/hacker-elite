// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "npc_trace_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "scripts/program.h"
#include <algorithm>
#include <atomic>
#include <fstream>
#include <iostream>
#include <map>
#include <span>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
std::string scenario, phase;
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
template <class F> void rejects(F operation, bool script = false) {
    try {
        operation();
    } catch (const ScriptError &error) {
        require(error.reason == ScriptFailure::Runtime, "Trace claim lost its child failure category");
        require(std::string_view(error.what()).find("trace-mail-private") == std::string_view::npos,
                "Trace claim exposed a private error");
        return;
    } catch (const std::exception &error) {
        require(!script, "Trace claim lost its script failure category");
        require(std::string_view(error.what()).find("trace-mail-private") == std::string_view::npos,
                "Trace claim exposed a private error");
        return;
    }
    throw std::runtime_error("Expected trace claim rejection");
}
using Snapshot = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Snapshot snapshot(const fs::path &home) {
    Snapshot result;
    for (const auto &entry : fs::recursive_directory_iterator(home))
        if (entry.is_regular_file())
            result.emplace(
                entry.path().lexically_relative(home),
                std::pair{Detail::readFile(entry.path(), 4 * 1024 * 1024), entry.last_write_time()});
    return result;
}
void write(const fs::path &path, std::span<const std::uint8_t> bytes) {
    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    require(bool(output), "Cannot retain trace claim comparison");
}
struct Fixture {
    const ContentSet &content;
    fs::path home;
    Resources::Reader reader;
    OnboardingProfile profile;
    GameSession game;
    SessionMission mission;
    std::shared_ptr<std::atomic_bool> cancellation = std::make_shared<std::atomic_bool>(false);
    Fixture(const ContentSet &selected, fs::path directory, Resources::Reader resources, const Json &test)
        : content(selected), home(std::move(directory)), reader(std::move(resources)),
          profile{{"Agent", "trace-mail-private-password"},
                  {3, true},
                  OnboardingProfile::Stage::GatewaySelected,
                  captureOnboardingIdentity(content)} {
        fs::create_directories(home);
        phase = "profile";
        OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
                "Trace profile creation failed");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                          SessionRandom(12345));
        phase = "world";
        Test::addNpcTraceWorld(state, 9);
        for (auto &person : state.npcWorld->people)
            person.missions.clear();
        state.npcWorld->people.front().status = test.value("culprit_status", 0);
        Test::useCompanyMission(state);
        mission = state.missions.front();
        mission.type = 6;
        mission.difficulty = 7;
        mission.payment = 101;
        mission.paymentStatus = test.value("status", 0);
        mission.data.clear();
        mission.displayFile.clear();
        mission.target = Test::npcTraceTarget;
        if (test.value("dial_up", false)) {
            Test::addNpcTraceModem(state);
            mission.target = Test::npcTraceModem;
        }
        mission.links = {mission.target};
        mission.description = {std::string(mailRuleTarget),
                               "hacker-elite:mail.authored",
                               {{"value", std::string("Trace fixture")}}};
        mission.traceHacker = test.value("self", false) ? "PLAYER" : state.population->people.front().name;
        if (!test.contains("receiver") || !test.at("receiver").is_null())
            mission.traceReceiver = test.value("receiver", std::string{});
        state.missions = {mission};
        state.missionBoard->offers.clear();
        if (test.value("second", false)) {
            // Native scanning advances its index after removal. Keep an unclaimed
            // middle job so the later query runs after the first private success.
            auto middle = mission;
            middle.id = state.missionBoard->nextMissionId++;
            middle.description.arguments["value"] = std::string("Unclaimed middle trace fixture");
            state.missions.push_back(std::move(middle));
            auto second = mission;
            second.id = state.missionBoard->nextMissionId++;
            second.traceReceiver = "late";
            second.description.arguments["value"] = std::string("Second trace fixture");
            state.missions.push_back(std::move(second));
        }
        auto target = std::ranges::find(state.hosts, Test::npcTraceTarget, &SessionHost::address);
        require(target != state.hosts.end(), "Trace fixture target is absent");
        target->display = 1;
        target->targetable = !test.value("protected_owner", false);
        state.progress = SessionProgress{test.value("initial_lives", Json(0)).is_null()
                                             ? 0
                                             : test.value("initial_lives", Json(0)).get<std::int32_t>(),
                                         17, -5};
        if (test.contains("initial_lives") && test.at("initial_lives").is_null())
            state.progress.reset();
        state.mail->uplinkScore = 100;
        state.uplinkRating = 7;
        state.creditRating = 7;
        state.mail->neuromancerScore = 0;
        state.neuromancerRating = 5;
        state.worldSchedule = WorldSchedule{};
        state.worldSchedule->missionDueEnabled = false;
        state.loanInterestNext = state.date + 100000;
        for (const auto kind :
             {WorldEventKind::LoanInterest, WorldEventKind::MissionGeneration, WorldEventKind::SecurityReset,
              WorldEventKind::OfferExpiry, WorldEventKind::NpcMissionDispatch})
            state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent(worldEventKindName(kind)));
        if (test.contains("admission")) {
            SessionComputer market{
                "128.185.0.8", "Fixture market", "Fixture Company", {0, 5, 9, {}}, 300, true, true, {}};
            market.records.append({{"Name", profile.registration.name},
                                   {"Password", profile.registration.password},
                                   {"Security", "5"}});
            state.companyWorld->computers.push_back(std::move(market));
            state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkInternal, "128.185.0.8");
            for (auto &host : state.hosts)
                if (host.address == "128.185.0.8")
                    host.targetable = false;
            auto criminal =
                std::ranges::find(state.companyWorld->computers, "criminal", &SessionComputer::address);
            criminal->records.append({{"Name", profile.registration.name}, {"Convictions", "None"}});
            mission.contactTerms = SessionMissionContact{111, {}, {}, {}};
            mission.codes = {{Test::npcTraceTarget, "NAME:'fixture', CODE:'trace-fixture'"}};
            const bool contact = test.at("admission").get<std::string>() == "contact";
            state.missions.clear();
            state.missionBoard->offers = {{mission, state.date, mission.description, 2, contact ? -1 : 2}};
            std::erase(state.links, Test::npcTraceTarget);
            target->display = 0;
        }
        state.generation = 0;
        phase = "seed";
        SessionStorage(home).save(state, content);
        phase = "opening";
        auto opening =
            prepareSession(SessionStorage(home), content, profile, {}, cancellation, nullptr, reader);
        game.publish(opening, content);
        game.state()->bootComplete = true;
    }
    std::vector<std::uint8_t> record() const { return encodeSessionRecord(*game.state(), content); }
    bool admit(const Json &test) {
        phase = "admission";
        auto route = game.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
        game.commitConnection(route);
        auto login = game.prepareAuthentication(profile.registration.name, profile.registration.password);
        require(login.has_value(), "Trace board authentication failed");
        game.commitAuthentication(*login);
        const bool contact = test.at("admission").get<std::string>() == "contact";
        const auto before = record();
        const auto money = game.state()->account.balance;
        const auto seed = game.state()->randomSeed;
        if (contact) {
            auto automatic = game.prepareMissionAdmission(mission.id, content);
            require(automatic.outcome() == MissionAdmissionOutcome::ContactRequired,
                    "Trace Contact-only job was automatically accepted");
            game.commitMissionAdmission(automatic);
            auto opening = game.prepareMissionContact(mission.id, content);
            require(opening.outcome() == (test.value("self", false) ? MissionContactOutcome::Denied
                                                                    : MissionContactOutcome::Eligible),
                    "Trace Contact eligibility differs");
            game.commitMissionContact(opening);
            if (test.value("self", false)) {
                require(record() == before, "Denied trace Contact changed the world");
                return false;
            }
            if (test.value("negotiate", false)) {
                auto terms = game.prepareMissionContactQuestion(MissionContactQuestion::MoreMoney);
                game.commitMissionContact(terms);
            }
            auto half = game.prepareMissionContactQuestion(MissionContactQuestion::HalfUpfront);
            game.commitMissionContact(half);
            auto stale = game.prepareMissionContactQuestion(MissionContactQuestion::Agree);
            game.state()->missionBoard->offers.front().mission.traceReceiver = "stale receiver";
            const auto changed = record();
            rejects([&] { game.commitMissionContact(stale); });
            require(record() == changed, "Stale trace Contact published effects");
            game.state()->missionBoard->offers.front().mission.traceReceiver = mission.traceReceiver;
            auto accepted = game.prepareMissionContactQuestion(MissionContactQuestion::Agree);
            require(accepted.outcome() == MissionContactOutcome::Agreed, "Trace Contact agreement failed");
            game.commitMissionContact(accepted);
            rejects([&] { game.commitMissionContact(accepted); });
        } else {
            auto stale = game.prepareMissionAdmission(mission.id, content);
            if (test.value("self", false)) {
                require(stale.outcome() == MissionAdmissionOutcome::Denied, "Player trace was admitted");
                game.commitMissionAdmission(stale);
                require(record() == before, "Denied trace admission changed the world");
                return false;
            }
            game.state()->missionBoard->offers.front().mission.traceReceiver = "stale receiver";
            const auto changed = record();
            rejects([&] { game.commitMissionAdmission(stale); });
            require(record() == changed, "Stale trace admission published effects");
            game.state()->missionBoard->offers.front().mission.traceReceiver = mission.traceReceiver;
            auto accepted = game.prepareMissionAdmission(mission.id, content);
            require(accepted.outcome() == MissionAdmissionOutcome::Accepted,
                    "Trace automatic admission failed");
            game.commitMissionAdmission(accepted);
            rejects([&] { game.commitMissionAdmission(accepted); });
        }
        const auto &state = *game.state();
        require(state.missions.size() == 1 && state.missionBoard->offers.empty() &&
                    state.missions.front().traceHacker == mission.traceHacker &&
                    state.missions.front().traceReceiver == mission.traceReceiver &&
                    state.account.balance == money + test.value("upfront", 0) && state.randomSeed == seed &&
                    state.progress && state.progress->livesRuined == 0 &&
                    std::ranges::find(state.codes, mission.codes.front()) != state.codes.end() &&
                    std::ranges::count(state.links, Test::npcTraceTarget) == 1 &&
                    state.findHost(Test::npcTraceTarget)->display == 1,
                "Trace admission lost captures, grants or selected advance, or ran completion early");
        mission = state.missions.front();
        const auto account = state.account;
        game.save(SessionStorage(home), content);
        auto restored =
            prepareSession(SessionStorage(home), content, profile, {}, cancellation, nullptr, reader);
        game.publish(restored, content);
        game.state()->bootComplete = true;
        require(game.state()->missions == std::vector{mission} && game.state()->account == account,
                "Saved trace admission changed assignment terms or money");
        return true;
    }
    void send(const Json &test) {
        const auto description = formatSessionText(content, "en", mission.description);
        std::string body = description + '\n';
        const auto answer = test.value("answer", std::string("hacker"));
        if (answer == "hacker")
            body += *mission.traceHacker;
        else if (answer == "receiver")
            body += "RECEIVER";
        else if (answer == "unmatched")
            body = "No captured description here";
        else
            body += "wrong";
        SessionDraft draft{mission.contact, "Ignored", body, {}, {{mission.id, description}}};
        if (test.value("second", false)) {
            const auto &second = game.state()->missions.back();
            const auto claim = formatSessionText(content, "en", second.description);
            draft.claims.push_back({second.id, claim});
            draft.body += '\n' + claim;
        }
        auto queued = game.prepareMailSend(std::move(draft), "en");
        require(queued.outcome() == MailAdmission::Queued, "Trace claim was not deferred");
        game.commitMailSend(queued);
        game.state()->worldNextUpdate = game.state()->date - 1;
    }
};
void checkResult(const Json &test, const Json &texts, const SessionState &before, const SessionState &after,
                 const ContentSet &content) {
    const bool complete = test.value("complete", false), caught = test.value("caught", false);
    require(after.missions.size() == (complete ? 0u : 1u) && after.mail->pending.empty(),
            "Trace claim lost assignment or queue ownership");
    require(after.account.balance == before.account.balance + test.value("payment", 0),
            "Trace payment differs from the native fixture");
    const auto &link = before.missions.front().links.front();
    const bool hidden = complete && !test.value("protected_owner", false);
    require(after.findHost(link)->display == unsigned(!hidden), "Trace completion lost native link hiding");
    if (test.value("dial_up", false))
        require(after.findHost(Test::npcTraceTarget)->display == before.findHost(Test::npcTraceTarget)->display &&
                    after.findHost(link)->recentHacks == before.findHost(link)->recentHacks,
                "A modem-linked claim hid the LAN address or counted a hack on the modem");
    require(after.mail->uplinkScore == 100 + (complete ? 7 : 0) &&
                after.mail->neuromancerScore == (complete ? -30 : 0),
            "Trace completion lost its Uplink or native moral delta");
    if (test.contains("lives") && test.at("lives").is_null())
        require(!after.progress, "Trace claim invented unknown progress");
    else
        require(after.progress && after.progress->livesRuined == test.value("lives", 0) &&
                    after.progress->systemsDestroyed == 17 && after.progress->legacySpecialMask() == -5,
                "Trace identification counter changed incorrectly");
    require(after.findHost(Test::npcTraceTarget)->recentHacks.recent ==
                before.findHost(Test::npcTraceTarget)->recentHacks.recent + int(caught),
            "Trace caught prefix ran at the wrong status boundary");
    const auto legal = [](const SessionState &s) {
        return std::ranges::count_if(s.worldSchedule->events,
                                     [](const auto &event) { return event.legal.has_value(); });
    };
    require(legal(after) - legal(before) == (caught ? 2 : 0),
            "Trace completion lost native arrest/warning requests");
    if (caught) {
        const auto arrest = before.date + test.value("arrest_delay", 180u * 60);
        const auto warning = before.date + test.value("warning_delay", 178u * 60);
        const auto rule = test.value("legal_rule", std::string("hacker-elite:world.caught-legal"));
        const auto captures = [&](const WorldEvent &event) {
            return event.legal && event.legal->reason.behavior == rule &&
                   before.missions.front().traceHacker == event.legal->name;
        };
        require(std::ranges::any_of(after.worldSchedule->events,
                                    [&](const auto &event) {
                                        return isArrestEvent(event) && event.date == arrest && captures(event);
                                    }),
                "Trace arrest lost its date, subject or rule");
        require(std::ranges::any_of(after.worldSchedule->events,
                                    [&](const auto &event) {
                                        return isArrestWarningEvent(event) && event.date == warning && captures(event) &&
                                               event.legal->wrappedDate == arrest;
                                    }),
                "Trace arrest warning lost its captured request");
    }
    if (test.contains("reply")) {
        require(after.messages.size() == before.messages.size() + 1,
                "Trace retry added rewards or extra mail");
        require(formatSessionText(content, "en", after.messages.back().body) ==
                    texts.at(test.at("reply").get<std::string>()).get<std::string>(),
                "Trace retry text differs from the native fixture");
        require(after.missions == before.missions && after.financial == before.financial &&
                    after.randomSeed == before.randomSeed,
                "Trace retry changed captured assignments, money or RNG");
    }
    if (!complete && !test.contains("reply"))
        require(after.messages == before.messages, "Unmatched trace claim produced mail");
}
void order(const ContentSet &content, const Fixture &f) {
    MailRule rule(content);
    MailInput input;
    input.agent = "Agent";
    input.date = f.game.state()->date;
    input.balance = 1000;
    input.ratings = {100, 0, 7, 5, 7};
    const auto description = formatSessionText(content, "en", f.mission.description);
    input.submission = {"PLAYER",
                        f.mission.contact,
                        {f.mission.contact,
                         "",
                         description + '\n' + *f.mission.traceHacker,
                         {},
                         {{f.mission.id, description}}}};
    MailMission captured;
    captured.mission = f.mission;
    captured.employerName = "Fixture Company";
    input.missions.push_back(std::move(captured));
    std::vector<std::string> operations;
    input.recordLifeRuined = [&](const MailEvaluation &effects, const SessionMission &) {
        require(effects.responses.empty() && effects.balance == 1000 && effects.ratings == input.ratings,
                "Identification ran after common completion effects");
        operations.push_back("identify");
    };
    input.changeBalance = [&](std::int32_t current, std::int32_t amount, const SessionText &) {
        require(operations == std::vector<std::string>{"identify"}, "Payment preceded identification");
        operations.push_back("payment");
        return current + amount;
    };
    input.traceConsequence = [&](const MailEvaluation &effects, const SessionMission &) {
        require(effects.ratings.uplinkScore == 107 && effects.ratings.neuromancerScore == -30,
                "Trace consequence preceded common ratings");
        operations.push_back("consequence");
        return effects.balance;
    };
    const auto result = rule.process(MailEvent::Recipient, input);
    require(result && result->completed == std::vector{f.mission.id} &&
                operations == std::vector<std::string>{"identify", "payment", "consequence"},
            "Native trace completion order differs");
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            return 2;
        const IcuData data{fs::path(argv[1])};
        const fs::path base = argv[2], root = argv[3];
        Json vectors;
        std::ifstream(root / "vectors.json") >> vectors;
        Resources resources;
        resources.load(root / "dataset", ResourceVariant::MacOS);
        const auto selected = [&](std::string_view name) {
            return fs::exists(root / name / "manifest.json") ? ContentSet::load({base, root / name}, &data)
                                                             : ContentSet::load({base}, &data);
        };
        if (std::string_view(argv[4]) == "restart") {
            const auto content = selected("full");
            const auto home = root / "restart";
            OnboardingProfile profile;
            require(OnboardingProfiles(home).load("Agent", profile).succeeded(),
                    "Trace restart profile is absent");
            const auto before = snapshot(home);
            const auto failing = selected("query-error");
            auto inspect =
                prepareSession(SessionStorage(home), failing, profile, {}, {}, nullptr, resources.reader());
            require(snapshot(home) == before, "Trace inspection executed a query or wrote storage");
            auto opening =
                prepareSession(SessionStorage(home), content, profile, {}, {}, nullptr, resources.reader());
            GameSession game;
            game.publish(opening, content);
            auto pending = game.prepareWorldUpdate();
            game.commitSecurity(pending);
            require(encodeSessionRecord(*game.state(), content) ==
                        Detail::readFile(root / "expected.bin", 4 * 1024 * 1024),
                    "Fresh-process trace completion changed the full world");
            require(snapshot(home) == before, "Fresh-process trace continuation wrote storage");
            std::cout << "Saved trace completion and quiescent failing-provider inspection passed\n";
            return 0;
        }
        for (const auto &test : vectors.at("cases")) {
            const auto name = test.at("name").get<std::string>();
            scenario = name;
            phase = "fixture";
            const auto content = selected(name);
            Fixture f(content, root / (name + "-saved"), resources.reader(), test);
            if (test.contains("admission") && !f.admit(test))
                continue;
            if (test.value("abandon", false)) {
                const auto before = *f.game.state();
                auto pending = f.game.prepareMissionAbandonment(f.mission.id);
                f.game.commitMailSend(pending);
                require(f.game.state()->missions.empty() && f.game.state()->progress == before.progress &&
                            f.game.state()->account == before.account &&
                            f.game.state()->worldSchedule == before.worldSchedule,
                        "Trace abandonment ran success effects");
                continue;
            }
            phase = "order";
            if (name == "full")
                order(content, f);
            phase = "send";
            f.send(test);
            if (test.value("dial_up", false)) {
                const auto queued = *f.game.state();
                const SessionStorage storage(f.home);
                f.game.save(storage, content);
                auto saved = prepareSession(storage, content, f.profile, {}, f.cancellation, nullptr, f.reader);
                require(saved.state()->sameWorld(queued), "The modem link or claim changed on reopen");
                f.game.publish(saved, content);
            }
            if (name == "full") {
                f.game.save(SessionStorage(f.home), content);
                fs::create_directory(root / "restart");
                for (const auto &entry : fs::directory_iterator(f.home))
                    if (entry.is_regular_file())
                        fs::copy_file(entry.path(), root / "restart" / entry.path().filename());
            }
            const auto before = *f.game.state();
            const auto original = f.record();
            const auto disk = snapshot(f.home);
            if (test.value("cancel_before", false)) {
                f.cancellation->store(true);
                rejects([&] { (void)f.game.prepareWorldUpdate(); });
                require(f.record() == original && snapshot(f.home) == disk,
                        "Cancelled trace claim published effects");
                continue;
            }
            if (test.value("error", false)) {
                rejects([&] { (void)f.game.prepareWorldUpdate(); }, test.value("script_error", false));
                require(f.record() == original && snapshot(f.home) == disk,
                        "Failed trace claim published partial effects");
                continue;
            }
            phase = "dispatch";
            auto pending = f.game.prepareWorldUpdate();
            require(f.record() == original && snapshot(f.home) == disk,
                    "Trace preparation changed accepted state or storage");
            checkResult(test, vectors.at("texts"), before, pending.state(), content);
            if (test.value("cancel_prepared", false)) {
                f.cancellation->store(true);
                rejects([&] { f.game.commitSecurity(pending); });
                require(f.record() == original && snapshot(f.home) == disk,
                        "Cancelled trace publication changed the world");
                continue;
            }
            if (name == "stale") {
                ++f.game.state()->creditRating;
                const auto changed = f.record();
                rejects([&] { f.game.commitSecurity(pending); });
                require(f.record() == changed, "Stale trace claim changed the world");
                --f.game.state()->creditRating;
                pending = f.game.prepareWorldUpdate();
            }
            require(pending.completedMissions() == std::uint32_t(test.value("complete", false)),
                    "Trace completion count differs");
            const auto expectedWorld = encodeSessionRecord(pending.state(), content);
            f.game.commitSecurity(pending);
            const auto actualWorld = f.record();
            if (actualWorld != expectedWorld) {
                const auto expected = Json::parse(expectedWorld.begin() + 8, expectedWorld.end() - 4);
                const auto actual = Json::parse(actualWorld.begin() + 8, actualWorld.end() - 4);
                std::string paths;
                for (const auto &difference : Json::diff(expected, actual))
                    paths += " " + difference.at("path").get<std::string>();
                throw std::runtime_error("Trace publication discarded prepared world fields:" + paths);
            }
            rejects([&] { f.game.commitSecurity(pending); });
            require(snapshot(f.home) == disk, "Trace publication wrote a profile implicitly");
            if (name == "full") {
                write(root / "expected.bin", f.record());
                const auto lives = f.game.state()->progress;
                const auto balance = f.game.state()->account;
                f.send(test);
                auto repeated = f.game.prepareWorldUpdate();
                f.game.commitSecurity(repeated);
                require(f.game.state()->progress == lives && f.game.state()->account == balance,
                        "Duplicate delivered claim repeated identification or rewards");
            }
        }
        std::cout << vectors.at("cases").size() << " trace claim cases and native effect order passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << scenario << ' ' << phase << ": " << error.what() << '\n';
        return 1;
    }
}
