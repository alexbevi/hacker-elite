// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "session_record_frame.h"
#include "financial_world_fixture.h"
#include "game/bank_robbery_admission.h"
#include "game/bank_robbery_outcome.h"
#include "game/game_session.h"
#include "game/npc_mission_dispatch.h"
#include "game/player_financial.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "game/terminal_session.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <map>
#include <memory>
#include <ranges>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
std::string stage;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
auto files(const fs::path &root) {
    std::map<fs::path,std::vector<std::uint8_t>> values;
    for (const auto &p : fs::directory_iterator(root)) if (p.is_regular_file())
        values[p.path().filename()] = Detail::readFile(p.path(),4*1024*1024);
    return values;
}
using enum ScriptKind;
using Args = std::span<const ScriptValue>;

const std::string &text(Args args, std::size_t index = 0) {
    return std::get<std::string>(args[index]);
}

void run(const fs::path &data, const fs::path &base, const fs::path &root, const fs::path &script) {
    IcuData icu(data);
    const auto defaults = ContentSet::load({base}, &icu);
    const auto bytes = Detail::readFile(script, maxScriptSourceBytes);
    const std::string source(bytes.begin(), bytes.end());
    std::vector<std::array<std::string, 3>> cases;
    ScriptProgram registry(source, "bank_robbery_dispatch.lua", {
        {"case", {String, String, String}, Nil, [&](Args args) -> ScriptValue {
            cases.push_back({text(args), text(args, 1), text(args, 2)});
            return {};
        }},
    });
    registry.invoke("cases", {});
    require(!cases.empty(), "Missing dispatch cases");
    for (const auto &[name, overlay, fixture] : cases) {
        stage = name;
        const auto replacement = overlay.empty() ? std::nullopt
            : std::optional(ContentSet::load({base, root / overlay}, &icu));
        const auto &rules = replacement ? *replacement : defaults;
        const auto home = root / ("profile-" + name); fs::create_directory(home);
        OnboardingProfile profile{{"Agent","dispatch-private-key"},{3,true},
            OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(defaults)};
        OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Profile fixture failed");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto seed = createSession(defaults,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
        Test::addFinancialWorld(seed); seed = preparePlayerFinancial(defaults,seed,true);
        seed.companyWorld->companies.front().administrator = "";
        seed.gateway.definitionValue = 15000; seed.progress = SessionProgress{3,4,5};
        seed.bootComplete = true; seed.speed = 1; seed.worldNextUpdate = 0;
        seed.uplinkRating = 9; seed.neuromancerRating = 4; seed.creditRating = 10;
        seed.mail->uplinkScore = 160; seed.mail->neuromancerScore = -16;
        seed = prepareNpcWorld(defaults, seed);
        seed.worldSchedule = WorldSchedule{}; seed.worldSchedule->missionDueEnabled = false; seed.loanInterestNext = seed.date+1000;
        for (const auto *name : {"loan-interest", "mission-generation",
                "security-reset", "recent-hack-check",
                "npc-dispatch", "offer-expiry"})
            seed.worldSchedule->insertPack(seed.date + 1000, Test::basePackEvent(name));
        const BankTransferSubmission request{{Test::companyInternal,"50"},
            {seed.account.bank,std::to_string(seed.account.number)},500};
        const auto receipt = fixture == "receipt" || fixture == "repeated";
        if (receipt) seed.financial->banks[0].accounts.appendLog(50,{seed.date-100,"unknown","Captured",6,0,
            {request.destination.bank+" "+request.destination.account,"500",{}}});
        const BankRobberyEventData event{request,seed.date-120};
        queueBankRobberyAttempt(*seed.worldSchedule, seed.date - 1, event);
        // Equal and later dates must survive the due-prefix pass unchanged.
        queueBankRobberyAttempt(*seed.worldSchedule, seed.date, event);
        queueBankRobberyAttempt(*seed.worldSchedule, seed.date + 5, event);
        if (receipt || fixture == "legacy-save" || fixture == "renamed-save") {
            auto second = event; second.transfer.source.account = "050"; second.transfer.amount = 2;
            queueBankRobberyAttempt(*seed.worldSchedule, seed.date - 1, second);
        }
        if (fixture == "repeated") {
            BankRobberyEventData last{{request.destination,{Test::companyInternal,"3"},777},seed.date-60};
            seed.account.logs.appendRaw({seed.date-50,"unknown","Captured",6,0,{std::string(Test::companyInternal)+" 3","777",{}}});
            queueBankRobberyAttempt(*seed.worldSchedule, seed.date - 1, last);
        }

        if (fixture == "renamed-save") {
            auto due = seed.worldSchedule->events | std::views::reverse;
            const auto renamed = std::ranges::find_if(due, [&](const WorldEvent &queued) {
                return isBankRobberyEvent(queued) && queued.date < seed.date;
            });
            require(renamed != due.end() && renamed->pack.has_value(), "Missing saved attempt to rename");
            renamed->pack->owner = "org.example.flow";
            renamed->pack->name = "copied-robbery";
        }
        const auto queue = *seed.worldSchedule;
        SessionStorage storage(home);
        const auto slot = storage.save(seed, fixture == "renamed-save" ? rules : defaults).slot;
        if (fixture == "legacy-save") {
            const auto path = home / ("Agent.state" + std::to_string(slot));
            const auto saved = Detail::readFile(path, 4 * 1024 * 1024);
            auto body = nlohmann::json::parse(saved.begin() + 8, saved.end() - 4);
            for (auto &row : body.at("state").at("world_schedule").at("events")) {
                if (row.at("kind") != "pack-stateless") continue;
                const auto &pack = row.at("pack");
                if (pack.at("owner") != "hacker-elite" || pack.at("name") != "bank-robbery") continue;
                auto payload = nlohmann::json::parse(pack.at("payload").get<std::string>());
                row["kind"] = "bank-robbery";
                row["robbery"] = std::move(payload);
                row.erase("pack");
            }
            Test::writeSessionWireFrame(path, body);
            const auto inspected = storage.load(profile, defaults);
            require(inspected && inspected->state.sameWorld(seed), "Legacy robbery inspection changed the queue or world");
        }
        const auto disk = files(home);
        const auto *active = &rules;
        auto game = std::make_unique<GameSession>();
        const auto reopen = [&] {
            auto opening = prepareSession(storage, *active, profile, {});
            game->publish(opening, *active);
        };
        reopen();
        auto &state = *game->state();
        auto initialQueue = state.worldSchedule;
        if (fixture == "mail") {
            const auto mailbox = state.companyWorld->companies.front().mailbox;
            const auto actor = state.findActor(mailbox);
            require(actor.has_value(),"Mail fixture has no canonical actor");
            auto *inbox = state.findIncomingMail(*actor);
            require(inbox != nullptr,"Mail fixture has no canonical mailbox");
            *inbox = SessionIncomingMail{};
            state.mail->pending.push_back({state.mail->nextQueueId++,state.date-1,"PLAYER",mailbox,
                {mailbox,"Subject","Body",{},{}},0});
        }

        if (fixture == "later")
            state.worldSchedule->insertPack(state.date - 1, Test::basePackEvent("npc-dispatch"));
        const auto before = encodeSessionRecord(state, rules);
        const auto firstNotice = state.mail->nextMessageId;
        std::optional<SessionSecurityChange> pending;
        std::optional<SessionState> preview;
        std::string error;
        bool instructionLimit = false;
        const auto attempt = [&](const auto &operation) {
            error.clear();
            instructionLimit = false;
            try {
                operation();
                return true;
            } catch (const ScriptError &why) {
                instructionLimit = why.reason == ScriptFailure::Instructions;
                error = why.what();
            } catch (const std::exception &why) {
                error = why.what();
            }
            require(error.find("dispatch-private") == std::string::npos, "Private failure escaped");
            return false;
        };
        const auto queueMatches = [&](const SessionState &candidate) {
            auto expected = queue.events;
            std::erase_if(expected, [&](const auto &event) { return event.date < seed.date; });
            return candidate.worldSchedule->events == expected &&
                   candidate.worldSchedule->nextSequence == queue.nextSequence;
        };
        const auto saved = [&] { return storage.load(profile, *active); };
        ScriptProgram suite(source, "bank_robbery_dispatch.lua", {
            {"named_events", {}, Boolean, [&](Args) {
                return std::ranges::all_of(queue.events, [](const auto &event) {
                    return !isBankRobberyEvent(event) || (event.kind == WorldEventKind::Pack &&
                           isStatelessPackEvent(event, "hacker-elite", "bank-robbery"));
                });
            }},
            {"saved_queue_opened", {}, Boolean, [&](Args) { return initialQueue == queue; }},
            {"disk_unchanged", {}, Boolean, [&](Args) { return files(home) == disk; }},
            {"world_unchanged", {}, Boolean, [&](Args) {
                return encodeSessionRecord(*game->state(), *active) == before;
            }},
            {"error", {}, String, [&](Args) { return error; }},
            {"instruction_limit", {}, Boolean, [&](Args) { return instructionLimit; }},
            {"prepare", {}, Boolean, [&](Args) {
                return attempt([&] {
                    pending.emplace(game->prepareWorldUpdate());
                    preview.emplace(pending->state());
                });
            }},
            {"due_prefix_only", {}, Boolean, [&](Args) { return queueMatches(preview.value()); }},
            {"finance_unchanged", {}, Boolean, [&](Args) {
                const auto &after = preview.value();
                const auto &live = *game->state();
                return after.account == live.account && after.financial == live.financial &&
                       after.randomSeed == live.randomSeed;
            }},
            {"uplink_score", {}, Integer, [&](Args) { return std::int64_t(preview.value().mail->uplinkScore); }},
            {"neuromancer_score", {}, Integer, [&](Args) { return std::int64_t(preview.value().mail->neuromancerScore); }},
            {"uplink_rating", {}, Integer, [&](Args) { return std::int64_t(preview.value().uplinkRating); }},
            {"speed", {}, Integer, [&](Args) { return std::int64_t(preview.value().speed); }},
            {"terminal", {}, Boolean, [&](Args) { return preview.value().obituary.has_value(); }},
            {"obituary_uplink", {}, Integer, [&](Args) { return std::int64_t(preview.value().obituary.value().uplink); }},
            {"obituary_computer", {}, String, [&](Args) {
                return std::get<std::string>(preview.value().obituary.value().reason.arguments.at("computer"));
            }},
            {"same_initial_obituary", {}, Boolean, [&](Args) {
                const auto expected = prepareBankRobberyOutcome(*active, *game->state(), event, bankRobberyOutcomeTarget);
                return preview.value().obituary == expected.state.obituary;
            }},
            {"commit", {Boolean}, Boolean, [&](Args args) {
                return attempt([&] {
                    if (std::get<bool>(args.front())) game->completeTerminal(pending.value(), storage, *active);
                    else game->commitSecurity(pending.value());
                });
            }},
            {"balance_delta", {Integer}, Nil, [&](Args args) -> ScriptValue {
                game->state()->account.balance += static_cast<int>(std::get<std::int64_t>(args.front()));
                return {};
            }},
            {"block_slot", {Boolean}, Nil, [&](Args args) -> ScriptValue {
                if (std::get<bool>(args.front())) fs::create_directory(home / "Agent.state1");
                else fs::remove(home / "Agent.state1");
                return {};
            }},
            {"save", {}, Nil, [&](Args) -> ScriptValue { game->save(storage, *active); return {}; }},
            {"reopen", {Boolean}, Nil, [&](Args args) -> ScriptValue {
                if (std::get<bool>(args.front())) {
                    active = &defaults;
                    game = std::make_unique<GameSession>();
                }
                reopen();
                initialQueue = game->state()->worldSchedule;
                return {};
            }},
            {"published", {}, Boolean, [&](Args) {
                const auto snapshot = saved();
                return snapshot && game->state()->sameWorld(preview.value()) && snapshot->state.sameWorld(preview.value());
            }},
            {"frozen_reload", {}, Boolean, [&](Args) {
                const auto restored = prepareTerminalSession(storage, *active, profile);
                return restored && restored->obituary() == preview.value().obituary;
            }},
            {"rating_notices", {}, Integer, [&](Args) {
                const auto snapshot = saved();
                return std::int64_t(std::ranges::count_if(snapshot.value().state.messages, [&](const auto &message) {
                    return message.id >= firstNotice && message.subject.key == "hacker-elite:mail.uplink.subject";
                }));
            }},
        });
        const std::array<ScriptValue, 1> args{name};
        suite.invoke("run", args);
    }
    std::cout << "Lua bank robbery dispatch scenarios passed: " << cases.size() << '\n';
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try { require(argc == 5,"Expected DATA BASE ROOT SCENARIO"); run(fs::path(argv[1]),fs::path(argv[2]),fs::path(argv[3]), fs::path(argv[4])); return 0; }
    catch (const std::exception &error) { std::cerr << stage << ": " << error.what() << '\n'; return 1; }
}
