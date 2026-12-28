// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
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
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
std::string stage;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &error) {
        require(std::string_view(error.what()).find("dispatch-private") == std::string_view::npos, "Private failure escaped");
        return;
    }
    throw std::runtime_error("Expected dispatch rejection");
}
auto files(const fs::path &root) {
    std::map<fs::path,std::vector<std::uint8_t>> values;
    for (const auto &p : fs::directory_iterator(root)) if (p.is_regular_file())
        values[p.path().filename()] = Detail::readFile(p.path(),4*1024*1024);
    return values;
}
enum class Scenario {
    Clear, Caught, Repeated, Custom, Unsupported, Failure, LaterUnsupported, SkippedEvent, ChangedEvent, DuplicateEvent, MailFirst, Reselected
};
void run(const fs::path &data, const fs::path &base, const fs::path &root) {
    IcuData icu(data); const auto defaults = ContentSet::load({base},&icu);
    const auto exercise = [&](std::string_view name, Scenario scenario, const ContentSet &rules) {
        stage = name;
        const auto home = root/name; fs::create_directory(home);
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
        for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::MissionGeneration,
                WorldEventKind::SecurityReset, WorldEventKind::RecentHackCheck,
                WorldEventKind::NpcMissionDispatch, WorldEventKind::OfferExpiry})
            seed.worldSchedule->insertPack(seed.date + 1000, Test::basePackEvent(worldEventKindName(kind)));
        const BankTransferSubmission request{{Test::companyInternal,"50"},
            {seed.account.bank,std::to_string(seed.account.number)},500};
        const auto receipt = scenario == Scenario::Caught || scenario == Scenario::Repeated;
        if (receipt) seed.financial->banks[0].accounts.appendLog(50,{seed.date-100,"unknown","Captured",6,0,
            {request.destination.bank+" "+request.destination.account,"500",{}}});
        const BankRobberyEventData event{request,seed.date-120};
        queueBankRobberyAttempt(*seed.worldSchedule, seed.date - 1, event);
        // Equal and later dates must survive the due-prefix pass unchanged.
        queueBankRobberyAttempt(*seed.worldSchedule, seed.date, event);
        queueBankRobberyAttempt(*seed.worldSchedule, seed.date + 5, event);
        if (receipt || scenario == Scenario::Failure) {
            auto second = event; second.transfer.source.account = "050"; second.transfer.amount = 2;
            queueBankRobberyAttempt(*seed.worldSchedule, seed.date - 1, second);
        }
        if (scenario == Scenario::Repeated) {
            BankRobberyEventData last{{request.destination,{Test::companyInternal,"3"},777},seed.date-60};
            seed.account.logs.appendRaw({seed.date-50,"unknown","Captured",6,0,{std::string(Test::companyInternal)+" 3","777",{}}});
            queueBankRobberyAttempt(*seed.worldSchedule, seed.date - 1, last);
        }
        for (const auto &queued : seed.worldSchedule->events) {
            if (!isBankRobberyEvent(queued)) continue;
            require(queued.kind == WorldEventKind::Pack &&
                        isStatelessPackEvent(queued, "hacker-elite", "bank-robbery"),
                    "Live bank consequence did not use a named pack event");
        }
        const auto queue = seed.worldSchedule;
        if (scenario == Scenario::Failure) {
            for (auto &queued : seed.worldSchedule->events) {
                auto captured = bankRobberyEventData(queued);
                if (!captured) continue;
                queued.kind = WorldEventKind::BankRobbery;
                queued.robbery = std::move(captured);
                queued.pack.reset();
            }
        }
        SessionStorage storage(home);
        storage.save(seed, defaults);
        const auto disk = files(home);
        auto opening = prepareSession(storage,rules,profile,{});
        require(opening.state()->worldSchedule == queue && files(home) == disk, "Opening consumed a saved robbery or wrote slots");
        GameSession game; game.publish(opening,rules); auto &state = *game.state();
        if (scenario == Scenario::LaterUnsupported)
            state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("npc-dispatch"));
        if (scenario == Scenario::MailFirst) {
            const auto mailbox = state.companyWorld->companies.front().mailbox;
            const auto actor = state.findActor(mailbox);
            require(actor.has_value(),"Mail fixture has no canonical actor");
            auto *inbox = state.findIncomingMail(*actor);
            require(inbox != nullptr,"Mail fixture has no canonical mailbox");
            *inbox = SessionIncomingMail{};
            state.mail->pending.push_back({state.mail->nextQueueId++,state.date-1,"PLAYER",mailbox,
                {mailbox,"Subject","Body",{},{}},0});
        }
        const auto before = encodeSessionRecord(state,rules);
        if (scenario == Scenario::Unsupported || scenario == Scenario::Failure || scenario == Scenario::LaterUnsupported ||
            scenario == Scenario::SkippedEvent || scenario == Scenario::ChangedEvent || scenario == Scenario::DuplicateEvent) {
            rejects([&] { game.prepareWorldUpdate(); });
            require(encodeSessionRecord(state,rules) == before && files(home) == disk, "Failed event pass published partial effects");
            if (scenario == Scenario::Failure) {
                auto restored = prepareSession(storage, defaults, profile, {});
                require(restored.state()->worldSchedule == queue, "Rejected dispatch lost a saved event");
                GameSession retry;
                retry.publish(restored, defaults);
                auto change = retry.prepareWorldUpdate();
                retry.commitSecurity(change);
                retry.save(storage, defaults);
                auto kept = queue->events;
                std::erase_if(kept, [&](const auto &entry) { return entry.date < seed.date; });
                const auto saved = storage.load(profile, defaults);
                require(saved && saved->state.sameWorld(*retry.state()) && saved->state.worldSchedule->events == kept &&
                            saved->state.mail->uplinkScore == 460 && saved->state.uplinkRating == 12,
                        "A reopened queue did not publish both due outcomes through the active provider");
                const auto notices = std::ranges::count_if(saved->state.messages, [&](const auto &message) {
                    return message.id >= state.mail->nextMessageId && message.subject.key == "hacker-elite:mail.uplink.subject";
                });
                require(notices == 2, "Retried outcomes did not save both rating notices");
            }
            return;
        }
        auto pending = game.prepareWorldUpdate(); const auto after = pending.state();
        require(encodeSessionRecord(state,rules) == before && files(home) == disk, "Dispatch preparation published early");
        auto kept = state.worldSchedule->events;
        std::erase_if(kept,[&](const auto &entry) { return entry.date < state.date; });
        require(after.worldSchedule->events == kept && after.worldSchedule->nextSequence == state.worldSchedule->nextSequence,
            "Dispatch changed exact/future payloads, order or queue identity");
        require(after.account == state.account && after.financial == state.financial && after.randomSeed == state.randomSeed,
            "Robbery dispatch changed balances, logs or RNG");
        const auto fatal = receipt || scenario == Scenario::Reselected;
        const auto score = scenario == Scenario::Custom ? 167 : scenario == Scenario::MailFirst ? 1050 : scenario == Scenario::Reselected ? 160 : 310;
        require(after.mail->uplinkScore == score && after.mail->neuromancerScore == (scenario == Scenario::Custom ? -19 : -16),
            "Dispatch bypassed selected outcomes or mail-first ordering");
        if (fatal) {
            require(after.obituary && after.speed == 0, "Fatal dispatch omitted the terminal candidate");
            if (scenario == Scenario::Caught) {
                require(after.obituary == prepareBankRobberyOutcome(rules,state,event).state.obituary && after.obituary->uplink == 9,
                    "Later clear event rewrote the earlier frozen obituary");
            } else if (scenario == Scenario::Repeated) {
                require(after.obituary->uplink == 11 &&
                    std::get<std::string>(after.obituary->reason.arguments.at("computer")) == "Current customer bank",
                    "Repeated fatal event did not recapture current facts and reason");
            }
            rejects([&] { game.commitSecurity(pending); });
            ++state.account.balance; rejects([&] { game.completeTerminal(pending,storage,rules); }); --state.account.balance;
            fs::create_directory(home/"Agent.state1");
            rejects([&] { game.completeTerminal(pending,storage,rules); }); fs::remove(home/"Agent.state1");
            require(encodeSessionRecord(state,rules) == before && files(home) == disk, "Failed terminal publication changed live state or slots");
            game.completeTerminal(pending,storage,rules);
            require(prepareTerminalSession(storage,rules,profile)->obituary() == after.obituary, "Frozen terminal reload reevaluated capture");
        } else {
            require(!after.obituary && after.speed == 1, "Clear result invented a terminal state");
            ++state.account.balance; rejects([&] { game.commitSecurity(pending); }); --state.account.balance;
            game.commitSecurity(pending); storage.save(state,rules);
            auto restored = prepareSession(storage,rules,profile,{}); game.publish(restored,rules);
        }
        require(game.state()->sameWorld(after) && storage.load(profile,rules)->state.sameWorld(after), "Publication or saved continuation lost event effects");
    };
    exercise("clear",Scenario::Clear,defaults);
    exercise("caught",Scenario::Caught,defaults);
    exercise("repeated",Scenario::Repeated,defaults);
    exercise("later-unsupported",Scenario::LaterUnsupported,defaults);
    for (const auto &[name,scenario] : std::vector<std::pair<std::string,Scenario>>{
            {"custom",Scenario::Custom},{"unsupported",Scenario::Unsupported},{"failure",Scenario::Failure},
            {"skipped-event",Scenario::SkippedEvent},{"legacy-event",Scenario::Clear},
            {"changed-event",Scenario::ChangedEvent},{"duplicate-event",Scenario::DuplicateEvent},
            {"mail-first",Scenario::MailFirst},{"reselected",Scenario::Reselected}}) {
        const auto rules = ContentSet::load({base,root/name},&icu); exercise("profile-"+name,scenario,rules);
    }
    std::cout << "Saved robbery dispatch, due boundaries, mail/order, frozen captures, private rollback and checked publication passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try { require(argc == 4,"Expected DATA BASE ROOT"); run(fs::path(argv[1]),fs::path(argv[2]),fs::path(argv[3])); return 0; }
    catch (const std::exception &error) { std::cerr << stage << ": " << error.what() << '\n'; return 1; }
}
