// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "debug/session_encoding.h"
#include "game/access_codes.h"
#include "mail_rule_fixture.h"
#include "game/game_session.h"
#include "game/mission_contribution.h"
#include "active_caught_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "company_world_fixture.h"
#include "npc_trace_fixture.h"
#include "software_market_world_fixture.h"
#include "debug/log.h"
#include "resources/detail.h"
#include "scripts/program.h"
#include <fstream>
#include <iostream>
#include <map>
#include <source_location>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool ok, const char *why) {
    if (!ok) throw std::runtime_error(why);
}
template <class F> void rejects(F operation, std::source_location location = std::source_location::current()) {
    try {
        operation();
    } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("mail-private-marker") == std::string_view::npos,
                "Mail failure disclosed the composed body");
        return;
    }
    throw std::runtime_error("Expected world publication rejection at line " + std::to_string(location.line()));
}
auto disk(const fs::path &root) {
    std::map<fs::path, std::string> files;
    for (const auto &entry : fs::recursive_directory_iterator(root))
        if (entry.is_regular_file()) {
            std::ifstream input(entry.path(), std::ios::binary);
            files.emplace(entry.path().lexically_relative(root),
                          std::string(std::istreambuf_iterator<char>(input), {}));
        }
    return files;
}
void contributionClaims(const ContentSet &content) {
    SessionMission plain{};
    plain.id = 17;
    plain.type = 1;
    plain.contact = "internal@Uplink.net";
    plain.data = "survey.dat";
    plain.definition = "org.example.plain:survey";
    auto sealed = plain;
    sealed.id = 18;
    sealed.definition = "org.example.sealed:survey";

    MailSubmission submission{"PLAYER", plain.contact,
        {plain.contact, "Report", "Identical captions", FileData{"survey.dat", 1, 2},
         {{plain.id, "Identical caption"}}}};
    const auto evaluate = [&](const SessionMission &mission) {
        return evaluateMissionContribution(content, mission, submission).claim;
    };
    require(evaluate(plain) == ContributionClaim::Complete && evaluate(sealed) == ContributionClaim::Unrelated,
            "The same mailbox and wording routed the reply to the wrong instance");
    submission.draft.claims[0].mission = sealed.id;
    require(evaluate(plain) == ContributionClaim::Unrelated && evaluate(sealed) == ContributionClaim::Incomplete,
            "The second mission used the first definition's completion rule");
    submission.draft.attachment->encrypted = 1;
    require(evaluate(sealed) == ContributionClaim::Complete, "The selected mission evaluator did not receive attachment facts");
    submission.draft.attachment->title = "other.dat";
    require(evaluate(sealed) == ContributionClaim::Incomplete, "The evaluator accepted a different file");
    submission.mailbox = "other@example.net";
    require(evaluate(sealed) == ContributionClaim::Unrelated, "A different recipient handled the mission claim");
    submission.mailbox = sealed.contact;
    submission.sender = "another agent";
    require(evaluate(sealed) == ContributionClaim::Unrelated, "An unrelated sender handled the Player mission claim");
    submission.sender = "PLAYER";
    sealed.definition.reset();
    require(evaluate(sealed) == ContributionClaim::Unrelated, "An ordinary mission entered the contribution evaluator");
}

struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
    Resources::Reader resources;
    Fixture(const ContentSet &selected, fs::path directory, ScriptCancellation cancellation = {}, bool company = false,
            std::function<void(SessionState &)> configure = {}, Resources::Reader runtime = {})
        : content(selected), home(std::move(directory)), profile{{"Agent", "mail-private-marker"},
                                                                 {3, true},
                                                                 OnboardingProfile::Stage::GatewaySelected,
                                                                 captureOnboardingIdentity(content)}, resources(std::move(runtime)) {
        fs::create_directory(home);
        const OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Profile setup failed");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(
            SessionStorage(home), content, profile,
            [&](ScriptCancellation token) {
                auto state = createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                     SessionRandom(12345), token);
                if (company) { Test::addCompanyWorld(state); Test::useCompanyMission(state); }
                if (configure) configure(state);
                return state;
            },
            cancellation, nullptr, resources);
        session.publish(opening, content);
        session.state()->bootComplete = true;
    }
    void enqueue(bool attached = true, std::string mailbox = "internal@Uplink.net", std::size_t missionIndex = 0) {
        auto &state = *session.state();
        const auto &mission = state.missions.at(missionIndex);
        const auto claim = formatSessionText(content, "en", mission.description);
        SessionDraft draft{mission.contact, "Ignored subject", "Reply\n" + claim, {}, {{mission.id, claim}}};
        if (attached) draft.attachment = FileData{"Uplink test data", 1, 6, 0, 0, 1, 0};
        auto &mail = *state.mail;
        mail.pending.push_back({mail.nextQueueId++, state.date, "PLAYER", std::move(mailbox), std::move(draft)});
    }
    void restore(GameSession &destination, const ContentSet *selected = nullptr) {
        const auto &active = selected ? *selected : content;
        auto opening = prepareSession(SessionStorage(home), active, profile, {}, {}, nullptr, resources);
        destination.publish(opening, active);
    }
};
void accountChangeMail(const IcuData &icu, const fs::path &base, const fs::path &root, bool restart, bool logging) {
    if (logging) Debug::configure({3, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Tracing)});
    const auto selected = [&](std::string_view scenario) {
        const auto pack = root / ("claim-" + std::string(scenario));
        return ContentSet::load({base, fs::exists(pack) ? pack : root / "claim-default"}, &icu);
    };
    const auto output = [&](std::string_view scenario, const SessionState &state, const ContentSet &content) {
        const auto bytes = encodeSessionRecord(state, content);
        const auto path = root / (std::string(scenario) + "-continued.bin");
        if (restart) {
            std::ifstream input(path, std::ios::binary);
            const std::vector<std::uint8_t> expected(std::istreambuf_iterator<char>(input), {});
            if (bytes != expected) {
                std::ofstream actual(root / (std::string(scenario) + "-actual.bin"), std::ios::binary);
                actual.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
                throw std::runtime_error("Fresh-process account-change continuation differs: " + std::string(scenario));
            }
        } else {
            std::ofstream file(path, std::ios::binary);
            file.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
        }
    };
    for (const auto name : {"balance", "outgoing", "incoming", "deleted", "half", "paid", "unchanged", "incorrect",
                            "visible", "unmatched", "custom", "declined", "omitted", "abandon", "stale", "query-error",
                            "late-error", "caught-error", "caught-late-error", "legacy", "missing", "auto-full",
                            "auto-half", "auto-paid", "contact-half", "admit-custom", "contact-custom"}) {
        const std::string_view scenario = name;
        const bool contacting = scenario == "contact-half" || scenario == "contact-custom";
        const bool admitting = scenario.starts_with("auto-") || contacting || scenario == "admit-custom";
        const auto content = selected(scenario);
        const auto home = root / (std::string(name) + "-saved");
        if (restart) {
            if (scenario == "stale" || scenario == "abandon" || scenario.ends_with("error") || scenario == "legacy" || scenario == "missing") continue;
            OnboardingProfile profile;
            require(OnboardingProfiles(home).load("Agent", profile).succeeded(), "Missing saved account-change claim");
            auto opening = prepareSession(SessionStorage(home), content, profile, {});
            GameSession session; session.publish(opening, content);
            auto change = session.prepareWorldUpdate(); session.commitSecurity(change);
            output(scenario, *session.state(), content);
            continue;
        }
        Fixture f(content, home, {}, false, [admitting](SessionState &state) {
            if (admitting) Test::addFinancialMarketWorld(state);
            else Test::addFinancialWorld(state);
            Test::useCompanyMission(state);
        });
        auto &session = f.session; auto &state = *session.state();
        auto &mission = state.missions.front();
        mission.type = 7; mission.data.clear(); mission.displayFile.clear();
        mission.accountChange = AccountChangeObjective{{Test::companyInternal, 50}, {Test::companyInternal, 3}, 500, 2000, 300};
        if (scenario == "missing") mission.accountChange->source.number = 99999;
        mission.difficulty = 2; mission.payment = 1001;
        if (scenario == "incoming") mission.links.insert(mission.links.begin(), Test::companyPublic);
        mission.paymentStatus = scenario == "half" || scenario == "auto-half" || scenario == "admit-custom" ? 1 :
            scenario == "paid" || scenario == "auto-paid" ? 2 : 0;
        state.mail->uplinkScore = 35; state.uplinkRating = 5;
        state.mail->neuromancerScore = 0; state.neuromancerRating = 5;
        state.missionBoard = SessionMissionBoard{2, {}};
        const auto due = state.worldSchedule->missionDueEnabled;
        state.worldSchedule = WorldSchedule{}; state.worldSchedule->missionDueEnabled = due;
        for (const auto kind : {WorldEventKind::MissionGeneration, WorldEventKind::SecurityReset, WorldEventKind::OfferExpiry,
                                WorldEventKind::LoanInterest, WorldEventKind::NpcMissionDispatch, WorldEventKind::RecentHackCheck})
            state.worldSchedule->insertPack(state.date + 100000, Test::basePackEvent(worldEventKindName(kind)));
        if (due && *due) state.worldSchedule->insertPack(state.date + 100000, Test::basePackEvent("mission-due-check"));
        state.loanInterestNext = state.date + 100000;
        auto &bank = state.financial->banks.front(); auto entries = bank.accounts.entries();
        for (auto &entry : entries) if (entry.number == 50 || entry.number == 3) {
            auto &value = std::get<OwnedFinancialAccount>(entry.value);
            value.balance = entry.number == 50 ? 2000 : 300; value.logs = {};
            if (scenario == "balance" || scenario == "half" || scenario == "paid" || scenario == "declined" ||
                scenario == "stale" || scenario == "omitted" || scenario == "late-error" || scenario == "caught-late-error")
                value.balance += entry.number == 50 ? -500 : 500;
            if (scenario == "incorrect") value.balance += entry.number == 50 ? -200 : 100;
            if ((entry.number == 50 && (scenario == "outgoing" || scenario == "deleted" || scenario == "visible")) ||
                (entry.number == 3 && scenario == "incoming")) {
                value.logs.append({state.date, "unknown", "claim-private-actor", entry.number == 50 ? 6 : 7, 0,
                    {std::string(Test::companyInternal) + (entry.number == 50 ? " 3" : " 50"), "500", "claim-private-owner"}});
                auto pairs = value.logs.entries();
                if (scenario == "deleted") pairs[0].visible.reset();
                if (scenario == "visible") pairs[0].original->data[1] = "499";
                value.logs = AccessLogBank::restore(std::move(pairs));
            }
        }
        bank.accounts = FinancialBank::restore(std::move(entries), bank.accounts.previousNumber());
        if (admitting) {
            auto offer = SessionMissionOffer{mission, state.date, mission.description, 2, contacting ? -1 : 2};
            offer.mission.id = 2;
            offer.mission.codes = {{Test::companyInternal, "NAME:'50', CODE:'private-bank-password-50'"}};
            offer.mission.contactTerms = SessionMissionContact{1111, {}, {}, {}};
            const auto objective = offer.mission.accountChange;
            state.missions.clear(); state.missionBoard = SessionMissionBoard{3, {offer}};
            std::erase(state.links, Test::companyInternal);
            std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address)->display = 0;
            auto connection = session.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
            session.commitConnection(connection);
            auto authentication = session.prepareAuthentication(state.profile.registration.name, state.profile.registration.password);
            require(authentication.has_value(), "Account-change board authentication failed");
            session.commitAuthentication(*authentication);
            const auto account = state.account;
            const auto random = state.randomSeed;
            if (contacting) {
                state.uplinkRating = 10; state.mail->uplinkScore = 220;
                auto automatic = session.prepareMissionAdmission(2, content);
                require(automatic.outcome() == MissionAdmissionOutcome::ContactRequired,
                        "Contact-only account change was automatically accepted");
                session.commitMissionAdmission(automatic);
                auto opening = session.prepareMissionContact(2, content);
                require(opening.outcome() == MissionContactOutcome::Eligible, "Typed account-change Contact was rejected");
                session.commitMissionContact(opening);
                if (scenario == "contact-custom") {
                    auto money = session.prepareMissionContactQuestion(MissionContactQuestion::MoreMoney);
                    session.commitMissionContact(money);
                    require(state.missionBoard->offers.front().mission.payment == 1223,
                            "Selected account-change negotiation fell back to the default amount");
                }
                auto half = session.prepareMissionContactQuestion(MissionContactQuestion::HalfUpfront);
                session.commitMissionContact(half);
                auto stale = session.prepareMissionContactQuestion(MissionContactQuestion::Agree);
                ++state.missionBoard->offers.front().mission.accountChange->amount;
                const auto changed = encodeSessionRecord(state, content);
                rejects([&] { session.commitMissionContact(stale); });
                require(encodeSessionRecord(state, content) == changed, "Stale Contact objective published payment or grants");
                --state.missionBoard->offers.front().mission.accountChange->amount;
                auto agreed = session.prepareMissionContactQuestion(MissionContactQuestion::Agree);
                require(agreed.outcome() == MissionContactOutcome::Agreed, "Typed account-change agreement failed");
                session.commitMissionContact(agreed);
                rejects([&] { session.commitMissionContact(agreed); });
            } else {
                auto stale = session.prepareMissionAdmission(2, content);
                ++state.missionBoard->offers.front().mission.accountChange->amount;
                const auto changed = encodeSessionRecord(state, content);
                rejects([&] { session.commitMissionAdmission(stale); });
                require(encodeSessionRecord(state, content) == changed, "Stale automatic objective published payment or grants");
                --state.missionBoard->offers.front().mission.accountChange->amount;
                auto accepted = session.prepareMissionAdmission(2, content);
                require(accepted.outcome() == MissionAdmissionOutcome::Accepted, "Typed account-change admission failed");
                session.commitMissionAdmission(accepted);
                rejects([&] { session.commitMissionAdmission(accepted); });
            }
            const auto accepted = state.missions.front();
            const auto upfront = scenario == "admit-custom" ? 17 : contacting ? accepted.payment / 2 :
                accepted.paymentStatus == 1 ? 500 : accepted.paymentStatus == 2 ? 1001 : 0;
            require(state.missions.size() == 1 && accepted.id == 2 && accepted.accountChange == objective &&
                    state.missionBoard->offers.empty() && state.account.balance == account.balance + upfront &&
                    state.account.logs.size() == account.logs.size() + (upfront ? 1 : 0) && state.randomSeed == random &&
                    std::ranges::find(state.codes, offer.mission.codes.front()) != state.codes.end() &&
                    std::ranges::count(state.links, Test::companyInternal) == 1 && state.findHost(Test::companyInternal)->display == 1,
                    "Account-change assignment lost its objective, terms, grants, native advance or RNG");
            auto source = session.prepareConnection({"127.0.0.1", Test::companyInternal}, true, content);
            session.commitConnection(source);
            auto login = session.prepareAuthentication("50", "private-bank-password-50");
            require(login.has_value(), "Granted account-change source could not authenticate");
            session.commitAuthentication(*login);
            const auto request = *accepted.accountChange;
            auto transfer = session.prepareBankTransfer(BankTransferRequest{request.source, request.destination, request.amount}, content);
            require(transfer.outcome() == SessionBankTransferOutcome::Transferred, "Accepted account-change job could not settle its transfer");
            session.commitBankTransfer(transfer, content);
            require(state.financialAccount(request.source)->balance == 1500 && state.financialAccount(request.destination)->balance == 800,
                    "Account-change settlement changed the captured amount or endpoints");
            auto disconnect = session.prepareConnection({"127.0.0.1"}, false, content);
            session.commitConnection(disconnect);
        }
        const auto assigned = state.missions.front();
        if (scenario == "abandon") {
            const auto before = encodeSessionRecord(state, content);
            auto failure = session.prepareMissionAbandonment(assigned.id);
            require(encodeSessionRecord(state, content) == before && failure.state().missions.empty() &&
                    failure.state().account == state.account && failure.state().financial == state.financial &&
                    failure.state().missionBoard == state.missionBoard && failure.state().randomSeed == state.randomSeed &&
                    failure.state().mail->uplinkScore == 31 && failure.state().mail->neuromancerScore == 0 &&
                    formatSessionText(content, "en", failure.state().messages.back().subject) == "Mission FAILED",
                    "Typed account-change abandonment lost ordinary failure or created transfer consequences");
            session.commitMailSend(failure);
            continue;
        }
        const auto description = formatSessionText(content, "en", assigned.description);
        SessionDraft draft{assigned.contact, "claim-private-subject", scenario == "unmatched" ? "other claim" : description, {}, {{assigned.id, description}}};
        auto sent = session.prepareMailSend(std::move(draft), "en"); session.commitMailSend(sent);
        state.date = state.worldNextUpdate + 1;
        session.save(SessionStorage(home), content);
        const auto before = encodeSessionRecord(state, content);
        const auto files = disk(home);
        if (scenario.ends_with("error") || scenario == "legacy" || scenario == "missing") {
            rejects([&] { session.prepareWorldUpdate(); });
            require(encodeSessionRecord(state, content) == before && disk(home) == files,
                    "Failed account-change query/consequence consumed the claim or published partial effects");
            continue;
        }
        auto dropped = session.prepareWorldUpdate();
        require(encodeSessionRecord(state, content) == before && disk(home) == files,
                "Account-change preparation published or saved early");
        if (scenario == "stale") {
            ++state.account.balance;
            const auto changed = encodeSessionRecord(state, content);
            rejects([&] { session.commitSecurity(dropped); });
            require(encodeSessionRecord(state, content) == changed && disk(home) == files,
                    "Stale account-change completion published a reward or offer");
            continue;
        }
        auto change = session.prepareWorldUpdate();
        const auto &after = change.state();
        const bool retry = scenario == "unchanged" || scenario == "incorrect" || scenario == "visible" || scenario == "unmatched";
        require(change.completedMissions() == (retry ? 0u : 1u) && after.mail->pending.empty() &&
                after.financial == state.financial && after.worldSchedule == state.worldSchedule,
                "Claim did not preserve actual account values, histories, loans or scheduled events");
        if (retry) {
            require(after.missions == state.missions && after.account == state.account && after.missionBoard == state.missionBoard &&
                    after.randomSeed == state.randomSeed && after.mail->uplinkScore == 35 && after.mail->neuromancerScore == 0,
                    "Retry/unmatched claim changed gameplay");
            if (scenario != "unmatched")
                require(formatSessionText(content, "en", after.messages.back().subject) == "Mission NOT completed" &&
                    formatSessionText(content, "en", after.messages.back().body) == std::string(scenario == "incorrect" ?
                        "A transfer seem to have occured, verify the amount transfered." : "The transfer has not occured.") +
                        "\n\nTHIS IS AN AUTOMATED RESPONSE.  PLEASE DO NOT REPLY.",
                    "Account-change retry lost its native reason");
            else require(after.messages == state.messages, "Unmatched description produced a reply");
        } else {
            const auto reward = assigned.paymentStatus == 1 ? assigned.payment / 2 : assigned.paymentStatus == 2 ? 0 : assigned.payment;
            require(after.missions.empty() && after.account.balance == state.account.balance + reward &&
                    after.account.logs.size() == state.account.logs.size() + (assigned.paymentStatus == 2 ? 0 : 1) &&
                    after.mail->uplinkScore == state.mail->uplinkScore + 2 && after.mail->neuromancerScore == -10 &&
                    after.neuromancerRating == 4 && after.findHost(assigned.target)->display == 0,
                    "Account-change completion lost native payment/status, scores, link hiding or removal");
            const auto &objective = *assigned.accountChange;
            if (scenario == "omitted") {
                require(after.missionBoard == state.missionBoard && after.randomSeed == state.randomSeed,
                        "Omitted custom consequence silently invoked the default factory");
            } else {
                const auto expected = MissionGeneration(content).playerMoneyTransferred(state,
                    {objective.source, objective.destination, objective.amount});
                require(after.missionBoard == expected.state.missionBoard && after.randomSeed == expected.state.randomSeed,
                        "Player completion rerolled an NPC chance gate or changed factory facts/RNG");
            }
            if (scenario != "declined" && scenario != "omitted") {
                const auto &investigation = after.missionBoard->offers.back();
                require(investigation.mission.traceReceiver == "Other owner" && investigation.mission.npcPriority == true &&
                        investigation.mission.traceHacker == "PLAYER" && investigation.mission.codes.size() == 1,
                        "Account-change investigation lost receiver, Player culprit, priority or grant");
            }
            if (scenario == "balance") {
                unsigned calls = 0;
                SessionMail direct(content);
                const auto result = direct.prepare(state, [&](const SessionState &candidate, const SessionMission &captured) {
                    ++calls;
                    require(candidate.account.balance == state.account.balance + 1001 && candidate.mail->uplinkScore == 37 &&
                            candidate.mail->neuromancerScore == -10 && candidate.missions == state.missions &&
                            candidate.findHost(captured.target)->display == 1,
                            "Investigation ran before payment/ratings or after hiding/removal");
                    return MissionGeneration(content).playerMoneyTransferred(candidate,
                        {captured.accountChange->source, captured.accountChange->destination, captured.accountChange->amount});
                });
                require(calls == 1 && result.completed == 1, "Account-change consequence did not compose once");
            }
        }
        session.commitSecurity(change);
        const auto accepted = encodeSessionRecord(state, content);
        rejects([&] { session.commitSecurity(dropped); });
        require(encodeSessionRecord(state, content) == accepted && disk(home) == files,
                "Duplicate completion changed state or implicitly saved");
        output(scenario, state, content);
    }
    std::cout << "Account-change deferred claims, rewards, investigations, rollback and saved continuation passed\n";
}
void defaults(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "default");
    auto &s = f.session;
    require(s.state()->mail && s.state()->mail->uplinkScore == 1 && s.state()->mail->neuromancerScore == 0 &&
                s.state()->findHost("128.185.0.4")->targetable == false &&
                !s.state()->findHost("128.185.0.8")->targetable,
            "Selected initialization guessed missing facts");
    f.enqueue();
    f.enqueue();
    const auto before = encodeSessionRecord(*s.state(), content);
    const auto files = disk(f.home);
    rejects([&] { s.prepareSecurity(SecurityEvent::Update); });
    auto discarded = s.prepareWorldUpdate();
    auto accepted = s.prepareWorldUpdate();
    require(encodeSessionRecord(*s.state(), content) == before && accepted.completedMissions() == 1 &&
                accepted.state().mail->pending.size() == 1 && accepted.state().messages.size() == 3 &&
                accepted.state().account.logs.size() == 1 && accepted.state().missions.empty(),
            "World preparation published early or consumed more than one recipient head");
    s.commitSecurity(accepted);
    rejects([&] { s.commitSecurity(accepted); });
    rejects([&] { s.commitSecurity(discarded); });
    require(s.state()->account.balance == 3000 && s.state()->uplinkRating == 2 && s.state()->creditRating == 10 &&
                s.state()->mail->uplinkScore == 2 && s.state()->findHost("128.185.0.4")->display == 1 &&
                s.state()->links.size() == 5 && disk(f.home) == files,
            "Default effects or explicit-save ownership differ");
    require(s.state()->messages[1].sender == "internal@Uplink.net" &&
                formatSessionText(content, "en", s.state()->messages[1].subject) == "Mission completed" &&
                !formatSessionText(content, "en", s.state()->messages[2].body).empty(),
            "Published messages lost order, sender or deferred localization");
    const auto completed = encodeSessionRecord(*s.state(), content);
    rejects([&] { s.save(SessionStorage(f.home / "missing"), content); });
    require(encodeSessionRecord(*s.state(), content) == completed, "Failed save changed accepted effects");
    s.save(SessionStorage(f.home), content);
    GameSession restarted;
    const auto saved = disk(f.home);
    f.restore(restarted);
    require(disk(f.home) == saved, "Restore wrote upgraded files");
    for (GameSession *owner : {&s, &restarted}) {
        owner->state()->date = owner->state()->worldNextUpdate;
        auto boundary = owner->prepareWorldUpdate();
        require(boundary.state().mail->pending.size() == 1, "Reload consumed at the strict world boundary");
        owner->commitSecurity(boundary);
        ++owner->state()->date;
        auto second = owner->prepareWorldUpdate();
        require(second.completedMissions() == 0 && second.state().messages.size() == 3 &&
                    second.state().account.logs.size() == 1 && second.state().mail->pending.empty(),
                "Duplicate queued submission repeated a reward or response");
        owner->commitSecurity(second);
    }
    require(encodeSessionRecord(*s.state(), content) == encodeSessionRecord(*restarted.state(), content),
            "Uninterrupted and restarted dispatch differ");
}
void deletionDelivery(const ContentSet &content, const IcuData &icu, const fs::path &base, const fs::path &root) {
    const auto setup = [](Fixture &fixture) {
        auto &state = *fixture.session.state();
        state.missions.front().type = 2;
        state.missions.front().difficulty = 2;
        state.mail->uplinkScore = 35; state.uplinkRating = 5;
        state.mail->neuromancerScore = 27; state.neuromancerRating = 5;
    };
    const auto send = [&](Fixture &fixture) {
        auto &state = *fixture.session.state();
        const auto &mission = state.missions.front();
        SessionDraft draft{mission.contact, "Ignored subject",
            "Claim\n" + formatSessionText(fixture.content, "en", mission.description), {}, {}};
        auto pending = fixture.session.prepareMailSend(draft, "en");
        require(pending.outcome() == MailAdmission::Queued && pending.state().missions == state.missions &&
                    pending.state().account == state.account,
                "Deletion Send completed inline or required an attachment");
        fixture.session.commitMailSend(pending);
    };
    Fixture fixture(content, root / "deletion-default", {}, true);
    auto &session = fixture.session;
    Test::addNpcTraceModem(*session.state(), Test::companyInternal);
    session.save(SessionStorage(fixture.home), content);
    fixture.restore(session);
    setup(fixture);
    auto &state = *session.state();
    state.missions.front().target = Test::npcTraceModem;
    state.missions.front().links = {Test::npcTraceModem};
    const auto initialRng = state.randomSeed;
    send(fixture);
    state.date = state.worldNextUpdate + 1;
    const auto before = encodeSessionRecord(state, content);
    const auto files = disk(fixture.home);
    auto incomplete = session.prepareWorldUpdate();
    require(incomplete.completedMissions() == 0 && incomplete.state().missions == state.missions &&
                incomplete.state().mail->pending.empty() && incomplete.state().account == state.account &&
                incomplete.state().mail->neuromancerScore == 27 &&
                incomplete.state().messages.back().body.key == "hacker-elite:mail.incomplete.not-deleted" &&
                encodeSessionRecord(state, content) == before && disk(fixture.home) == files,
            "Deferred present-file claim lost retry state or published early");
    session.commitSecurity(incomplete);
    send(fixture);
    auto &bank = *std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address)->files;
    const auto targetId = bank.entries().front()->id;
    require(state.gateway.files.insert({"Fixture data", 1, 1, 7, 0, 1, 0}, 0).has_value(),
            "Cannot retain a player-side backup");
    require(bank.erase(targetId) && bank.insert({"fixture data", 1, 1, 9, 3, 2, 0}).has_value(),
            "Cannot erase target while retaining a different-case filename");
    state.date = state.worldNextUpdate + 1;
    session.save(SessionStorage(fixture.home), content);
    GameSession reopened; fixture.restore(reopened);
    const auto saved = disk(fixture.home);
    for (auto *owner : {&session, &reopened}) {
        const auto beforeAccount = owner->state()->account;
        const auto player = owner->state()->gateway.files;
        auto result = owner->prepareWorldUpdate();
        require(result.completedMissions() == 1 && result.state().missions.empty() &&
                    result.state().mail->pending.empty() && result.state().account.balance == beforeAccount.balance + 101 &&
                    result.state().account.logs.size() == beforeAccount.logs.size() + 1 &&
                    result.state().mail->neuromancerScore == 32 && result.state().neuromancerRating == 6 &&
                    result.state().mail->uplinkScore == 37 && result.state().gateway.files == player &&
                    result.state().randomSeed == initialRng && result.state().findHost(Test::npcTraceModem)->display == 0,
                "Deletion observed Send-time data, attachment/backup state or changed native rewards/RNG");
        owner->commitSecurity(result);
    }
    require(encodeSessionRecord(state, content) == encodeSessionRecord(*reopened.state(), content) &&
                disk(fixture.home) == saved, "Deletion reload path diverged or implicitly saved");
    Fixture stale(content, root / "deletion-stale", {}, true); setup(stale);
    auto &staleState = *stale.session.state();
    auto &staleBank = *std::ranges::find(staleState.hosts, Test::companyInternal, &SessionHost::address)->files;
    require(staleBank.erase(staleBank.entries().front()->id), "Cannot prepare absent target");
    send(stale); staleState.date = staleState.worldNextUpdate + 1;
    auto pending = stale.session.prepareWorldUpdate();
    require(std::ranges::find(staleState.hosts, Test::companyInternal, &SessionHost::address)->files->insert(
                {"Fixture data", 0, 0, 0, 0, 1, 0}).has_value(), "Cannot replace target");
    const auto replaced = encodeSessionRecord(staleState, content);
    rejects([&] { stale.session.commitSecurity(pending); });
    require(encodeSessionRecord(staleState, content) == replaced,
            "Stale deletion completion ignored changed target-bank contents");
    auto retry = stale.session.prepareWorldUpdate();
    require(retry.completedMissions() == 0 && retry.state().missions.size() == 1,
            "Same-title non-Data replacement did not count as a present deletion target");
    stale.session.commitSecurity(retry);
    for (const auto variant : {"unknown", "all", "error"}) {
        const auto selected = std::string_view(variant) == "error" ?
            ContentSet::load({base, root / "deletion-error"}, &icu) : content;
        Fixture blocked(selected, root / (std::string("deletion-blocked-") + variant), {}, true); setup(blocked);
        auto &input = *blocked.session.state();
        if (std::string_view(variant) == "unknown")
            std::ranges::find(input.hosts, Test::companyInternal, &SessionHost::address)->files.reset();
        if (std::string_view(variant) == "all") {input.missions.front().data = "ALL";input.news.reset();}
        send(blocked); input.date = input.worldNextUpdate + 1;
        const auto original = encodeSessionRecord(input, selected);
        const auto originalFiles = disk(blocked.home);
        rejects([&] { blocked.session.prepareWorldUpdate(); });
        require(encodeSessionRecord(input, selected) == original && disk(blocked.home) == originalFiles,
                "Unknown/ALL/failed deletion rule consumed its queue or published a partial reward");
    }
    const auto custom = ContentSet::load({base, root / "deletion-custom"}, &icu);
    Fixture changed(custom, root / "deletion-custom-session", {}, true); setup(changed);
    send(changed); changed.session.state()->date = changed.session.state()->worldNextUpdate + 1;
    const auto bankBefore = changed.session.state()->findHost(Test::companyInternal)->files;
    auto customResult = changed.session.prepareWorldUpdate();
    require(customResult.completedMissions() == 1 &&
                customResult.state().findHost(Test::companyInternal)->files == bankBefore,
            "Selected custom deletion predicate was overridden by C++ absence policy");
    changed.session.commitSecurity(customResult);
    Fixture abandoned(content, root / "deletion-abandon", {}, true); setup(abandoned);
    auto &abandonState = *abandoned.session.state();
    abandonState.missions.front().paymentStatus = 2;
    const auto account = abandonState.account;
    const auto source = abandonState.findHost(Test::companyInternal)->files;
    auto failure = abandoned.session.prepareMissionAbandonment(abandonState.missions.front().id);
    require(failure.state().missions.empty() && failure.state().account == account &&
                failure.state().mail->uplinkScore == 31 && failure.state().mail->neuromancerScore == 27 &&
                failure.state().neuromancerRating == 5 && failure.state().findHost(Test::companyInternal)->files == source,
            "Deletion abandonment refunded payment, changed Neuromancer score or deleted target data");
    abandoned.session.commitMailSend(failure);
}
void fineAbandonment(const ContentSet &content,const fs::path &root) {
    Fixture fixture(content,root/"fine-abandonment",{},true);
    auto &state=*fixture.session.state();auto &mission=state.missions.front();const auto original=mission;
    mission.type=20;mission.data.clear();mission.displayFile.clear();
    mission.fine=FineObjective{{mission.target,INT32_MIN},"Captured payer",INT32_MIN,1,mission.description};
    const auto before=encodeSessionRecord(state,content);const auto files=disk(fixture.home);
    SessionMail mail(content);
    const auto prepared=mail.prepareAbandonment(state,mission.id);
    require(mail.active()&&encodeSessionRecord(state,content)==before&&disk(fixture.home)==files&&
        prepared.state.missions.empty()&&prepared.state.messages.size()==state.messages.size()+1&&
        prepared.state.worldSchedule->events.size()==state.worldSchedule->events.size()+2&&
        prepared.state.account==state.account,
        "Fine abandonment did not stage legal requests, failure mail and removal privately");
    mission=original;
    require(mail.prepareAbandonment(state,mission.id).outcome==MailAdmission::MissionAbandoned,
        "Fine abandonment retired ordinary mail policy");
}
void parkMailWorldEvents(SessionState &state) {
    require(state.worldSchedule->missionDueEnabled.has_value(), "File claim fixture requires the prepared daily fine phase");
    const auto deadline = state.date + 100000;
    for (auto &event : state.worldSchedule->events)
        event.date = deadline;
    std::ranges::sort(state.worldSchedule->events, {}, &WorldEvent::sequence);
    state.loanInterestNext = deadline;
}
void allDeletion(const IcuData &icu, const fs::path &base, const fs::path &root, bool restart, bool logging) {
    if(logging)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
    Resources assets;assets.load(root/"dataset",ResourceVariant::MacOS);const auto resources=assets.reader();
    const auto selected=[&](const char *name) {
        return std::string_view(name)=="default"||std::string_view(name)=="other-link"||std::string_view(name)=="modem-news" ?
            ContentSet::load({base},&icu):ContentSet::load({base,root/name},&icu);
    };
    const auto output=[&](std::string_view name,const SessionState &state,const ContentSet &content) {
        const auto bytes=encodeSessionRecord(state,content);const auto path=root/(std::string(name)+"-continued.bin");
        if(restart) {
            std::ifstream input(path,std::ios::binary);const std::vector<std::uint8_t> expected(std::istreambuf_iterator<char>(input),{});
            require(bytes==expected,"Fresh-process ALL completion diverged in world, RNG, queue or rewards");
        } else {std::ofstream file(path,std::ios::binary);file.write(reinterpret_cast<const char *>(bytes.data()),bytes.size());}
    };
    for(const auto name:{"default","all-custom","all-declined","other-link","modem-news"}) {
        const auto content=selected(name);const bool custom=std::string_view(name)=="all-custom";
        const bool declined=std::string_view(name)=="all-declined",other=std::string_view(name)=="other-link";
        const bool modem = std::string_view(name) == "modem-news";
        const auto targetAddress = modem ? Test::npcTraceModem : Test::companyInternal;
        const auto home=root/(std::string(name)+"-saved");
        if(restart) {
            OnboardingProfile profile;require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"ALL saved profile missing");
            auto opening=prepareSession(SessionStorage(home),content,profile,{}, {},nullptr,resources);
            GameSession session;session.publish(opening,content);
            auto change=session.prepareWorldUpdate();session.commitSecurity(change);output(name,*session.state(),content);continue;
        }
        Fixture f(content,home,{},true,[](SessionState &state) {
            auto computer=std::ranges::find(state.companyWorld->computers,Test::companyInternal,&SessionComputer::address);
            computer->security.action=0;
            auto publicComputer=std::ranges::find(state.companyWorld->computers,Test::companyPublic,&SessionComputer::address);
            publicComputer->security.action=0;publicComputer->logs.emplace();
            publicComputer->logs->append({state.date,Test::companyInternal,"PLAYER",4,2,{}});
        },resources);
        auto &session=f.session;
        if (modem) {
            Test::addNpcTraceModem(*session.state(), Test::companyInternal);
            session.save(SessionStorage(home), content);
            f.restore(session);
        }
        auto &state=*session.state();auto &mission=state.missions.front();
        mission.type=2;mission.data="ALL";mission.difficulty=2;
        mission.target = targetAddress;
        if(other)mission.links={Test::companyPublic};
        state.mail->uplinkScore=35;state.uplinkRating=5;state.mail->neuromancerScore=27;state.neuromancerRating=5;
        state.missionBoard=SessionMissionBoard{3,{}};
        auto existing=mission;existing.id=2;existing.type=6;existing.data.clear();existing.displayFile.clear();
        existing.target=existing.links.front();existing.traceHacker="PLAYER";
        state.missionBoard->offers.push_back({existing,state.date,existing.description,0,0});
        const auto oldOffer=state.missionBoard->offers.front();
        parkMailWorldEvents(state);
        state.news=std::vector<SessionNews>{{state.date-1000,3,"other-address",{},std::string("Old"),{}},
            {state.date,modem?3:1,Test::companyInternal,{},std::string("Unrelated"),{}}};
        auto &bank=*std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address)->files;
        for(const auto &entry:std::vector(bank.entries()))if(entry)require(bank.erase(entry->id),"Cannot empty ALL fixture bank");
        const auto send=[&] {
            const auto &m=state.missions.front();SessionDraft draft{m.contact,"Ignored",formatSessionText(content,"en",m.description),{}, {}};
            auto queued=session.prepareMailSend(draft,"en");session.commitMailSend(queued);state.date=state.worldNextUpdate+1;
        };
        send();const auto awaitingBefore=encodeSessionRecord(state,content);auto awaiting=session.prepareWorldUpdate();
        require(awaiting.completedMissions()==0&&awaiting.state().account==state.account&&
            awaiting.state().messages.back().body.key=="hacker-elite:mail.incomplete.damage"&&
            encodeSessionRecord(state,content)==awaitingBefore,"ALL inferred completion from an empty file bank or unrelated news");
        session.commitSecurity(awaiting);
        require(bank.insert({"Still present",1,1,0,0,1,0}).has_value(),"Cannot retain unrelated data during ALL claim");
        send();
        state.news->insert(state.news->begin(),{state.date-10000,custom?42:6,targetAddress,{},std::string("Damage"),{}});
        if(std::string_view(name)=="default") {
            std::erase_if(state.worldSchedule->events,[](const auto &event){return isStatelessPackEvent(event, "hacker-elite", "security-reset");});
            state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("security-reset"));
        }
        session.save(SessionStorage(home),content);
        const auto before=encodeSessionRecord(state,content);const auto files=disk(home);
        const auto account=state.account;const auto records=state.findComputer(Test::companyInternal)->records.entries().size();
        const auto random=state.randomSeed;const auto news=state.news;const auto counters=state.findHost(Test::companyInternal)->recentHacks;
        auto stale=session.prepareWorldUpdate();state.news->front().data1="changed-address";
        const auto changed=encodeSessionRecord(state,content);rejects([&]{session.commitSecurity(stale);});
        require(encodeSessionRecord(state,content)==changed,"Stale ALL news published a reward or investigation");
        state.news->front().data1=targetAddress;
        auto complete=session.prepareWorldUpdate();const auto &after=complete.state();
        require(encodeSessionRecord(state,content)==before&&disk(home)==files&&complete.completedMissions()==1&&
            after.missions.empty()&&after.mail->pending.empty()&&after.account.balance==account.balance+101&&
            after.account.logs.size()==account.logs.size()+1&&after.mail->uplinkScore==37&&after.mail->neuromancerScore==32&&
            after.findHost(Test::companyInternal)->recentHacks==counters,
            "ALL completion lost atomic rewards, changed breach counters or published during preparation");
        const bool swept=std::string_view(name)=="default";
        auto expectedBank=bank;if(swept)expectedBank.acknowledgeDeletion();
        require(*after.findHost(Test::companyInternal)->files==expectedBank,"ALL breach lost data or failed to acknowledge destruction");
        if(swept) {
            require(after.news&&after.news->size()==news->size()+1&&std::equal(news->begin(),news->end(),after.news->begin()+1),
                "ALL breach did not retain prior news behind one destruction report");
            const auto &report=after.news->front();const auto *headline=std::get_if<SessionText>(&report.headline);
            require(report.type==3&&report.date==state.date&&report.data1==Test::companyInternal&&report.data2==" "&&
                headline&&headline->behavior=="hacker-elite:world.all-deletion-news"&&report.details,
                "ALL breach produced the wrong destruction metadata or producer");
        }else require(after.news==news,"ALL claim changed news without a due breach check");
        const auto retained=std::ranges::find(after.missionBoard->offers,2,[](const auto &offer){return offer.mission.id;});
        require(after.missionBoard->offers.size()==(declined?1u:2u)&&retained!=after.missionBoard->offers.end()&&*retained==oldOffer,
            "ALL used pending-board deduplication or changed an existing investigation");
        if(!declined) {
            const auto offer=std::ranges::find(after.missionBoard->offers,3,[](const auto &o){return o.mission.id;});
            const unsigned credentials = other || modem ? 0 : 1;
            require(offer!=after.missionBoard->offers.end()&&offer->mission.target==(other?Test::companyPublic:Test::companyInternal)&&
                offer->mission.traceHacker=="PLAYER"&&offer->mission.npcPriority==!custom&&after.randomSeed!=random&&
                after.findComputer(Test::companyInternal)->records.entries().size()==records+credentials&&
                offer->mission.codes.size()==credentials,"ALL lost native first-link factory facts or selected policy");
        } else require(after.randomSeed==random&&after.findComputer(Test::companyInternal)->records.entries().size()==records,
            "Declined ALL investigation fell back to the default factory");
        const auto prepared=encodeSessionRecord(after,content);session.commitSecurity(complete);
        require(encodeSessionRecord(state,content)==prepared,"ALL publication lost prepared records, offer, rewards or RNG");
        output(name,state,content);
    }
    if(!restart)for(const auto name:{"all-error","all-budget","all-host"}) {
        const auto content=selected(name);Fixture f(content,root/(std::string(name)+"-failed"),{},true,{},resources);
        auto &state=*f.session.state();state.missions.front().type=2;state.missions.front().data="ALL";
        state.news=std::vector<SessionNews>{{state.date,3,Test::companyInternal,{},std::string("Damage"),{}}};
        const auto &m=state.missions.front();auto queued=f.session.prepareMailSend({m.contact,"Ignored",formatSessionText(content,"en",m.description),{},{}},"en");
        f.session.commitMailSend(queued);state.date=state.worldNextUpdate+1;
        const auto before=encodeSessionRecord(state,content);const auto saved=disk(f.home);
        rejects([&]{f.session.prepareWorldUpdate();});
        require(encodeSessionRecord(state,content)==before&&disk(f.home)==saved,
            "Failed ALL consequence published rewards, removal, accounts, offers or RNG");
    }
    std::cout<<"ALL deletion news claims, default/custom investigation publication and saved continuation passed\n";
}
void allTheft(const IcuData &icu, const fs::path &base, const fs::path &root, bool restart, bool logging) {
    if(logging) Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
    Resources assets;assets.load(root/"dataset",ResourceVariant::MacOS);const auto resources=assets.reader();
    const auto selected=[&](std::string_view name) {
        return name.starts_with("theft-")?ContentSet::load({base,root/name},&icu):ContentSet::load({base},&icu);
    };
    const auto output=[&](std::string_view name,const SessionState &state,const ContentSet &content) {
        const auto bytes=encodeSessionRecord(state,content);const auto path=root/(std::string(name)+"-continued.bin");
        if(restart) {
            std::ifstream input(path,std::ios::binary);const std::vector<std::uint8_t> expected(std::istreambuf_iterator<char>(input),{});
            if(bytes!=expected) {
                const auto captured=decodeSessionRecord(expected,state.profile,content);
                require(captured.connected==state.connected&&captured.route==state.route,
                    "Fresh-process theft completion connection differs");
            }
            if (bytes != expected)
                throw std::runtime_error("Fresh-process theft completion diverged: " + std::string(name));
        } else {std::ofstream file(path,std::ios::binary);file.write(reinterpret_cast<const char *>(bytes.data()),bytes.size());}
    };
    for(const auto name:{"full","modems","half","paid","partial","partial-half","partial-paid","theft-custom","theft-declined","theft-legacy-mail","theft-omit-consequence","auto-half","contact-half","theft-admission"}) {
        const auto content=selected(name);const std::string_view scenario=name;
        const bool contacting=scenario=="contact-half",customAdmission=scenario=="theft-admission";
        const bool admitting=scenario=="auto-half"||contacting||customAdmission;
        const bool partial=scenario.starts_with("partial")||contacting,custom=scenario=="theft-custom";
        const bool declined = scenario == "theft-declined" || scenario == "theft-omit-consequence";
        const auto startingScore=contacting?220:35;
        const int status=customAdmission||scenario.ends_with("half")?1:scenario.ends_with("paid")?2:0;
        const auto home=root/(std::string(name)+"-saved");
        if(restart) {
            OnboardingProfile profile;require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"Theft saved profile missing");
            auto opening=prepareSession(SessionStorage(home),content,profile,{}, {},nullptr,resources);
            GameSession session;session.publish(opening,content);
            auto change=session.prepareWorldUpdate();session.commitSecurity(change);output(name,*session.state(),content);continue;
        }
        const bool modems = scenario == "modems";
        const auto deliverySite = modems ? "delivery-lan" : Test::companyPublic;
        const auto deliveryAddress = modems ? "0123-456790" : Test::companyPublic;
        Fixture f(content,home,{},true,[](SessionState &state) {
            for(auto &computer:state.companyWorld->computers)computer.security.action=0;
            auto &delivery=*std::ranges::find(state.hosts,Test::companyPublic,&SessionHost::address);
            delivery.files.emplace(20);
        },resources);
        auto &session=f.session;
        if (modems) {
            auto &state = *session.state();
            auto computer = *state.findComputer(Test::companyPublic);
            computer.address = deliverySite;
            computer.name = "Delivery LAN";
            state.companyWorld->computers.push_back(std::move(computer));
            auto host = *state.findHost(Test::companyPublic);
            host.address = deliverySite;
            state.hosts.push_back(std::move(host));
            Test::addNpcTraceModem(state, deliverySite, deliveryAddress);
            Test::addNpcTraceModem(state, Test::companyInternal);
            session.save(SessionStorage(home), content);
            f.restore(session);
        }
        auto &state=*session.state();auto &mission=state.missions.front();
        mission.type=1;mission.data="ALL";mission.difficulty=2;mission.payment=1001;mission.paymentStatus=contacting?0:status;
        if (modems) mission.target = Test::npcTraceModem;
        mission.allFileTheft=AllFileTheftObjective{deliveryAddress,2,10,"SOFTWARE"};
        state.mail->uplinkScore=startingScore;state.uplinkRating=contacting?10:5;state.mail->neuromancerScore=0;state.neuromancerRating=5;
        state.missionBoard=SessionMissionBoard{2,{}};
        parkMailWorldEvents(state);
        state.news=std::vector<SessionNews>{{state.date+100,3,"unrelated"," ",std::string("Retained"),{}}};
        auto &bank=*std::ranges::find(state.hosts,deliverySite,&SessionHost::address)->files;
        if(scenario=="full") {
            const auto cacheContent=selected("theft-cache");
            MailInput input;Test::bindMailArithmetic(input);input.agent="Agent";input.date=state.date;input.balance=1000;
            input.ratings={35,0,5,5,5};
            const auto description=formatSessionText(cacheContent,"en",mission.description);
            input.submission={"PLAYER",mission.contact,{mission.contact,"Ignored",description,{},{{mission.id,description}}}};
            MailMission facts{mission,{},{},{}};unsigned reads=0;
            facts.theftSource=[&] {
                ++reads;FileBank evidence(20);
                require(evidence.insert({"Fixt-softw 0.dat",1,6,0,0,1,0}).has_value(),"Cannot build cached theft evidence");
                if(reads>1)require(evidence.insert({"Fixt-softw 1.dat",1,4,0,0,1,0}).has_value(),"Cannot finish cached evidence");
                return AllFileTheftInput{2,10,1001,"SOFTWARE",std::string("Fixture Company"),std::move(evidence)};
            };
            input.missions.push_back(std::move(facts));MailRule rule(cacheContent);
            const auto first=rule.process(MailEvent::Recipient,input);
            require(first&&reads==1&&first->balance==1600,"Repeated theft queries did not share one captured result");
            const auto second=rule.process(MailEvent::Recipient,input);
            require(second&&reads==2&&second->balance==2001,"Theft result cache escaped its invocation");
        }
        if(admitting) {
            auto offer=SessionMissionOffer{mission,state.date,mission.description,2,contacting?-1:2};
            offer.mission.id=2;offer.mission.links={Test::companyInternal,Test::companyPublic};
            offer.mission.codes={{Test::companyInternal,"NAME:'handoff', CODE:'theft-private-code'"}};
            offer.mission.contactTerms=SessionMissionContact{1001,{},{},{}};
            const auto objective=offer.mission.allFileTheft;
            state.missions.clear();state.missionBoard=SessionMissionBoard{3,{offer}};
            for(const auto &address:offer.mission.links) {
                std::erase(state.links,address);
                std::ranges::find(state.hosts,address,&SessionHost::address)->display=0;
            }
            auto connection=session.prepareConnection({"127.0.0.1","128.185.0.8"},true,content);session.commitConnection(connection);
            auto authentication=session.prepareAuthentication(state.profile.registration.name,state.profile.registration.password);
            require(authentication.has_value(),"ALL theft admission authentication failed");session.commitAuthentication(*authentication);
            const auto account=state.account;const auto random=state.randomSeed;
            if(contacting) {
                auto automatic=session.prepareMissionAdmission(2,content);
                require(automatic.outcome()==MissionAdmissionOutcome::ContactRequired,"Contact-only ALL theft was auto-accepted");
                session.commitMissionAdmission(automatic);
                auto opening=session.prepareMissionContact(2,content);
                require(opening.outcome()==MissionContactOutcome::Eligible,"Known ALL theft objective could not enter Contact");
                session.commitMissionContact(opening);
                auto terms=session.prepareMissionContactQuestion(MissionContactQuestion::HalfUpfront);
                session.commitMissionContact(terms);
                require(state.missionBoard->offers.front().mission.paymentStatus==1,"ALL theft did not retain negotiated half-upfront terms");
                auto stale=session.prepareMissionContactQuestion(MissionContactQuestion::Agree);
                ++state.missionBoard->offers.front().mission.allFileTheft->totalSize;
                const auto changed=encodeSessionRecord(state,content);rejects([&]{session.commitMissionContact(stale);});
                require(encodeSessionRecord(state,content)==changed,"Stale Contact objective published assignment or advance");
                --state.missionBoard->offers.front().mission.allFileTheft->totalSize;
                auto agreed=session.prepareMissionContactQuestion(MissionContactQuestion::Agree);
                require(agreed.outcome()==MissionContactOutcome::Agreed,"ALL theft Contact agreement failed");
                session.commitMissionContact(agreed);rejects([&]{session.commitMissionContact(agreed);});
            } else {
                auto stale=session.prepareMissionAdmission(2,content);
                ++state.missionBoard->offers.front().mission.allFileTheft->totalSize;
                const auto changed=encodeSessionRecord(state,content);rejects([&]{session.commitMissionAdmission(stale);});
                require(encodeSessionRecord(state,content)==changed,"Stale automatic objective published assignment or advance");
                --state.missionBoard->offers.front().mission.allFileTheft->totalSize;
                auto accepted=session.prepareMissionAdmission(2,content);
                require(accepted.outcome()==MissionAdmissionOutcome::Accepted,"Known ALL theft objective could not be auto-accepted");
                session.commitMissionAdmission(accepted);rejects([&]{session.commitMissionAdmission(accepted);});
            }
            require(state.missions.size()==1&&state.missions.front().id==2&&state.missions.front().allFileTheft==objective&&
                state.missions.front().paymentStatus==1&&state.missionBoard->offers.empty()&&
                state.account.balance==account.balance+(customAdmission?17:500)&&state.account.logs.size()==account.logs.size()+1&&state.randomSeed==random&&
                std::ranges::find(state.codes,offer.mission.codes.front())!=state.codes.end(),
                "ALL theft admission lost captured objective, identity, terms, grants or odd half advance");
            for(const auto &address:offer.mission.links)
                require(std::ranges::count(state.links,address)==1&&state.findHost(address)->display==1,
                    "ALL theft admission did not reveal each captured link once");
            auto disconnect=session.prepareConnection({"127.0.0.1"},false,content);session.commitConnection(disconnect);
        }
        const auto send=[&](bool match=true) {
            const auto &m=state.missions.front();SessionDraft draft{m.contact,"Ignored",match?formatSessionText(content,"en",m.description):"Unmatched",{}, {}};
            auto queued=session.prepareMailSend(draft,"en");session.commitMailSend(queued);state.date=state.worldNextUpdate+1;
        };
        if(!custom) {
            send(false);auto unmatched=session.prepareWorldUpdate();
            require(!unmatched.completedMissions()&&unmatched.state().messages==state.messages&&unmatched.state().news==state.news,
                "Unmatched ALL theft mail observed or completed the objective");session.commitSecurity(unmatched);
            const auto retry=[&](std::string_view key) {
                send();auto change=session.prepareWorldUpdate();
                require(!change.completedMissions()&&change.state().missions==state.missions&&change.state().account==state.account&&
                    change.state().news==state.news&&change.state().randomSeed==state.randomSeed&&
                    change.state().messages.back().body.key=="hacker-elite:mail.theft."+std::string(key),
                    "Theft retry changed rewards, mission, news or RNG");
                const std::string expected=key=="missing-files"?"We can't find any of the files on the file server we specified.":
                    key=="encrypted-files"?"We can see some files on the fileserver but they appear to be encrypted.  You need to decrypt them before we make payment.":
                    key=="insufficient-data"?"You haven't copied very much of the data - we'll need more before we pay you.":
                    "You haven't recovered very much data and a lot of it is encrypted - please copy more and decrypt all of it.";
                require(formatMailText(content,"en",change.state().messages.back().body)==expected+
                    "\n\nTHIS IS AN AUTOMATED RESPONSE.  PLEASE DO NOT REPLY.","Theft retry lost native text or suffix");
                session.commitSecurity(change);
            };
            retry("missing-files");
            const auto encrypted=bank.insert({"Fixt-softw 0.dat",1,2,1,0,1,0});require(encrypted.has_value(),"Cannot insert encrypted theft data");
            retry("encrypted-files");
            const auto little=bank.insert({"Fixt-softw 1.dat",1,2,0,0,1,0});require(little.has_value(),"Cannot insert theft data");
            retry("insufficient-encrypted-data");require(bank.erase(*encrypted),"Cannot clear encrypted data");
            retry("insufficient-data");require(bank.erase(*little),"Cannot clear retry data");
        }
        send(); // Evidence is read at deferred delivery, after the original Send.
        require(bank.insert({"Fixt-softw 0.dat",1,6,0,0,1,0}).has_value(),"Cannot fill theft delivery");
        if(!partial)require(bank.insert({"Fixt-softw 1.dat",1,4,0,0,1,0}).has_value(),"Cannot finish theft delivery");
        session.save(SessionStorage(home),content);
        const auto before=encodeSessionRecord(state,content);const auto files=disk(home);const auto originalBank=bank;
        auto stale=session.prepareWorldUpdate();require(bank.insert({"Later",1,1,0,0,1,0}).has_value(),"Cannot change stale evidence");
        const auto changed=encodeSessionRecord(state,content);rejects([&]{session.commitSecurity(stale);});
        require(encodeSessionRecord(state,content)==changed,"Stale delivery evidence published theft completion");bank=originalBank;
        const auto account=state.account;const auto news=*state.news;const auto counters=state.findHost(Test::companyInternal)->recentHacks;
        const auto random=state.randomSeed;auto complete=session.prepareWorldUpdate();const auto &after=complete.state();
        const auto adjusted=custom?794:partial?600:1001;const auto amount=status==0?adjusted:status==1?adjusted/2:0;
        require(complete.completedMissions()==1&&after.missions.empty()&&after.mail->pending.empty()&&
            after.account.balance==account.balance+amount&&after.account.logs.size()==account.logs.size()+(status<2?1:0)&&
            after.mail->uplinkScore==startingScore+2&&after.mail->neuromancerScore==0&&after.findHost(Test::companyInternal)->display==0&&
            after.findHost(Test::companyInternal)->recentHacks==counters&&after.news->size()==(declined?1u:2u)&&
            after.missionBoard->offers.size()==(declined?0u:1u)&&encodeSessionRecord(state,content)==before&&disk(home)==files,
            "Theft completion lost atomic rewards, news, investigation or borrowed state");
        if(partial||custom) {
            const auto &notice=after.messages[after.messages.size()-2];
            require(notice.subject.key=="hacker-elite:mail.theft.partial.subject"&&
                formatMailText(content,"en",notice.body)=="We've reviewed your recent mission to copy data files.\nIt looks like you got most of the files but some are missing.\nWe've decided to reduce your remaining payment to "+std::to_string(adjusted)+"c.",
                "Partial-payment notice lost exact text, amount or order before completion");
        }
        require(after.messages.back().subject.key=="hacker-elite:mail.completed.subject","Theft common reply missing");
        if(declined)require(after.randomSeed==random&&*after.news==news,"Custom decline fell back to default theft consequences");
        else require(after.news->front().type==4&&after.news->front().data1==Test::companyInternal&&after.news->front().data2==" "&&
            after.news->back()==news.front()&&after.randomSeed!=random,"Theft news or native investigation order changed");
        const auto prepared=encodeSessionRecord(after,content);session.commitSecurity(complete);
        require(encodeSessionRecord(state,content)==prepared,"Theft publication changed the prepared candidate");output(name,state,content);
    }
    if(!restart)for(const auto name:{"theft-error","theft-late","theft-caught-error","theft-duplicate-consequence","unknown-objective","unknown-news"}) {
        const auto content=selected(name);Fixture f(content,root/(std::string(name)+"-failed"),{},true,{},resources);
        auto &state=*f.session.state();auto &mission=state.missions.front();mission.type=1;mission.data="ALL";
        mission.allFileTheft=AllFileTheftObjective{Test::companyInternal,1,2,"SOFTWARE"};
        auto &bank=*std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address)->files;
        require(bank.insert({"Fixt-softw 0.dat",1,2,0,0,1,0}).has_value(),"Cannot fill failed theft evidence");
        if(std::string_view(name)=="unknown-objective")mission.allFileTheft.reset();
        if(std::string_view(name)=="unknown-news")state.news.reset();
        const auto description=formatSessionText(content,"en",mission.description);
        auto send=f.session.prepareMailSend({mission.contact,"Ignored",description,{},{}},"en");f.session.commitMailSend(send);
        state.date=state.worldNextUpdate+1;const auto before=encodeSessionRecord(state,content);const auto saved=disk(f.home);
        rejects([&]{f.session.prepareWorldUpdate();});
        require(encodeSessionRecord(state,content)==before&&disk(f.home)==saved,"Failed theft completion published a partial result");
    }
    std::cout<<"ALL theft delivery, partial rewards, news/investigation publication and saved continuation passed\n";
}
void companyDelivery(const ContentSet &content, const ContentSet &translated, const fs::path &root) {
    for (const auto status : {0, 1, 2}) {
        Fixture fixture(content, root / ("company-" + std::to_string(status)), {}, true, [](SessionState &state) {
            state.companyWorld->companies.push_back({"Personal Owner", "", "", 0, 0, 0, 0, false});
            state.companyWorld->companies.push_back({"Another Owner", "", "", 0, 0, 0, 0, false});
        });
        auto &session = fixture.session;
        auto &state = *session.state();
        state.missions[0].paymentStatus = status;
        const auto contact = state.missions[0].contact;
        const auto description = formatSessionText(content, "en", state.missions[0].description);
        const SessionDraft draft{contact, "Ignored subject", "Prefix\n" + description + "\nSuffix",
            FileData{"Fixture data", 1, 2, 0, 0, 1.0f, 0}, {}};
        auto stale = session.prepareMailSend(draft, "en");
        state.companyWorld->companies[0].mailbox = "changed-employer@example";
        rejects([&] { session.commitMailSend(stale); });
        state.companyWorld->companies[0].mailbox = contact;
        require(state.mail->pending.empty(), "Changed canonical mailbox published a captured Send");
        for (int i = 0; i < 2; ++i) {
            auto sent = session.prepareMailSend(draft, "en");
            require(sent.outcome() == MailAdmission::Queued && sent.state().missions.size() == 1,
                    "Canonical employer admission bounced or completed inline");
            session.commitMailSend(sent);
        }
        state.date = state.worldNextUpdate + 1;
        session.save(SessionStorage(fixture.home), content);
        GameSession reopened;
        fixture.restore(reopened, &translated);
        const auto amount = status == 0 ? 101 : status == 1 ? 50 : 0;
        for (auto *owner : {&session, &reopened}) {
            const auto before = owner->state()->account;
            auto delivery = owner->prepareWorldUpdate();
            require(delivery.completedMissions() == 1 && delivery.state().mail->pending.size() == 1 &&
                    delivery.state().missions.empty() && delivery.state().account.balance == before.balance + amount &&
                    delivery.state().account.logs.size() == before.logs.size() + (status < 2 ? 1 : 0) &&
                    delivery.state().findHost(Test::companyInternal)->display == 0 &&
                    owner->state()->account == before && owner->state()->missions.size() == 1,
                    "Canonical employer lost deferred payment, targetability or atomic preparation");
            owner->commitSecurity(delivery);
            const auto inbox = owner->state()->messages.size();
            require(owner->state()->messages[1].sender == contact, "Company response lost its raw sender identity");
            owner->state()->date = owner->state()->worldNextUpdate + 1;
            auto duplicate = owner->prepareWorldUpdate();
            require(duplicate.completedMissions() == 0 && duplicate.state().mail->pending.empty() &&
                    duplicate.state().messages.size() == inbox && duplicate.state().account.balance == before.balance + amount,
                    "Post-removal employer queue head bounced or repeated a reward");
            owner->commitSecurity(duplicate);
            auto unmatched = owner->prepareMailSend({contact, {}, "No active job", {}, {}}, "en");
            require(unmatched.outcome() == MailAdmission::Queued, "Employer existence depended on an active job");
            owner->commitMailSend(unmatched);
            owner->state()->date = owner->state()->worldNextUpdate + 1;
            auto consume = owner->prepareWorldUpdate();
            require(consume.state().mail->pending.empty() && consume.state().messages.size() == inbox,
                    "Known employer invented a reply for an unmatched post-removal submission");
            owner->commitSecurity(consume);
        }
        require(encodeSessionRecord(state, content) == encodeSessionRecord(*reopened.state(), translated),
                "Canonical employer outcome changed across reload or display-text replacement");
        require(formatSessionText(translated, "en", reopened.state()->messages[1].body).find("Société Fixture Company") != std::string::npos,
                "Company completion did not resolve its employer through the current display catalog");
    }
}
void failures(const ContentSet &content, const fs::path &base, const IcuData &icu, const fs::path &root) {
    Fixture f(content, root / "stale");
    f.enqueue();
    auto &s = f.session;
    s.state()->population = SessionPopulation{2,
        {{1, "Human", "127.0.0.1", "127.0.0.1", "128.185.0.4", 21, 0, 1, true, {}}}, {}};
    const auto before = *s.state();
    auto queued = s.prepareWorldUpdate();
    s.state()->mail->pending[0].draft.body += " edited";
    rejects([&] { s.commitSecurity(queued); });
    *s.state() = before;
    auto movedPerson = s.prepareWorldUpdate();
    s.state()->population->people[0].remoteHost = "128.185.0.8";
    rejects([&] { s.commitSecurity(movedPerson); });
    *s.state() = before;
    auto balance = s.prepareWorldUpdate();
    ++s.state()->account.balance;
    rejects([&] { s.commitSecurity(balance); });
    *s.state() = before;
    auto saved = s.prepareWorldUpdate();
    s.save(SessionStorage(f.home), content);
    const auto generation = s.state()->generation;
    s.commitSecurity(saved);
    require(s.state()->generation == generation && s.state()->missions.empty() && s.state()->population == before.population,
            "Transport save generation invalidated a current world preparation");
    for (const auto variant : {"error", "missing-argument", "foreign-key", "budget"}) {
        const auto selected = ContentSet::load({base, root / variant}, &icu);
        Fixture broken(selected, root / (std::string(variant) + "-profile"));
        if (std::string_view(variant) == "error") {
            auto &owner = broken.session;
            owner.state()->rememberCode({"128.185.0.4", userIdAccessCode("admin", "rosebud")});
            auto connection = owner.prepareConnection({"127.0.0.1", "128.185.0.4"}, true, selected);
            owner.commitConnection(connection);
            auto target = owner.prepareSecurity(SecurityEvent::PasswordTarget);
            owner.commitSecurity(target);
            owner.state()->date += 3;
        }
        broken.enqueue();
        const auto original = encodeSessionRecord(*broken.session.state(), selected);
        rejects([&] { broken.session.prepareWorldUpdate(); });
        require(encodeSessionRecord(*broken.session.state(), selected) == original,
                "Failed provider published a partial world/queue");
    }
    Fixture unsupported(content, root / "unknown");
    unsupported.enqueue(true, "unavailable@recipient");
    unsupported.enqueue();
    const auto original = encodeSessionRecord(*unsupported.session.state(), content);
    rejects([&] { unsupported.session.prepareWorldUpdate(); });
    require(encodeSessionRecord(*unsupported.session.state(), content) == original, "Unknown mailbox consumed work");
    Fixture missing(content, root / "missing-data");
    missing.enqueue(false);
    auto result = missing.session.prepareWorldUpdate();
    require(result.completedMissions() == 0 && result.state().messages.size() == 2 &&
                result.state().account.logs.empty() && result.state().missions.size() == 1,
            "Missing Data was accepted");
    missing.session.commitSecurity(result);
}
void legacyFacts(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "legacy-facts");
    auto &state = *f.session.state();
    state.mail.reset();
    for (auto &host : state.hosts)
        host.targetable.reset();
    f.session.save(SessionStorage(f.home), content);
    const auto before = disk(f.home);
    const auto date = state.date;
    const auto random = state.randomSeed;
    GameSession restored;
    f.restore(restored);
    require(restored.state()->mail && restored.state()->mail->uplinkScore == 1 &&
                restored.state()->findHost("128.185.0.4")->targetable == false && restored.state()->date == date &&
                restored.state()->randomSeed == random && restored.state()->gateway == state.gateway &&
                restored.state()->messages.size() == 1 && restored.state()->missions.size() == 1 &&
                disk(f.home) == before,
            "Missing fact upgrade regenerated the world or wrote a save");
}
void senderFacts(const ContentSet &content, const fs::path &base, const IcuData &icu, const fs::path &root) {
    Fixture f(content, root / "sender-profile");
    auto missing = *f.session.state();
    missing.messages[0].sender.clear();
    const auto original = encodeSessionRecord(missing, content);
    auto expected = missing;
    expected.messages[0].sender = "Uplink public access system";
    MailRule routing(content);
    require(routing.route(expected.messages[0].sender, missing.profile.registration.name).empty(),
            "Welcome sender was substituted with a known mission mailbox");
    require(encodeSessionRecord(prepareMessageSenders(content, missing), content) ==
                    encodeSessionRecord(expected, content) &&
                encodeSessionRecord(missing, content) == original,
            "Selected sender preparation changed unrelated state or the caller");
    auto foreign = missing;
    foreign.messages[0].from.behavior = std::string(mailRuleTarget);
    foreign.messages[0].subject.behavior = std::string(mailRuleTarget);
    require(prepareMessageSenders(content, foreign).messages[0].sender.empty(),
            "Initializer claimed another producer's message");
    auto unknown = missing;
    unknown.messages[0].subject.key = unknown.messages[0].body.key;
    require(prepareMessageSenders(content, unknown).messages[0].sender.empty(),
            "Unrecognized message was assigned a guessed sender");
    const auto custom = ContentSet::load({base, root / "sender-custom"}, &icu);
    auto changed = prepareMessageSenders(custom, missing);
    require(changed.messages[0].sender == "practice@example", "Custom sender data did not replace the query");
    auto known = missing;
    known.messages[0].sender = "saved@example";
    require(prepareMessageSenders(custom, known).messages[0].sender == "saved@example",
            "Changed selection overwrote a known saved sender");
    const auto unsupported = ContentSet::load({base, root / "sender-unknown"}, &icu);
    require(prepareMessageSenders(unsupported, missing).messages[0].sender.empty(),
            "Unknown custom sender silently used a default");
    const auto files = disk(f.home);
    for (const auto variant : {"error", "host", "oversize", "embedded-nul", "type", "late"}) {
        const auto selected = ContentSet::load({base, root / (std::string("sender-") + variant)}, &icu);
        auto input = missing;
        if (std::string_view(variant) == "late") {
            auto second = input.messages[0];
            second.id = input.mail->nextMessageId++;
            input.messages.push_back(std::move(second));
        }
        const auto before = encodeSessionRecord(input, selected);
        rejects([&] { prepareMessageSenders(selected, input); });
        require(encodeSessionRecord(input, selected) == before && disk(f.home) == files,
                "Failed sender query published partial fields or wrote storage");
        require(prepareMessageSenders(selected, known).messages[0].sender == "saved@example",
                "Known sender activated an unnecessary failing query");
    }
    auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { prepareMessageSenders(content, missing, cancelled); });
    f.session.state()->messages[0].sender.clear();
    f.session.save(SessionStorage(f.home), content);
    const auto saved = disk(f.home);
    GameSession restored;
    f.restore(restored);
    require(restored.state()->messages[0].sender == "Uplink public access system" && disk(f.home) == saved &&
                SessionStorage(f.home).load(f.profile, content)->state.messages[0].sender.empty(),
            "Opening did not prepare the missing sender in memory only");
    restored.save(SessionStorage(f.home), content);
    GameSession replaced;
    f.restore(replaced, &custom);
    require(replaced.state()->messages[0].sender == "Uplink public access system",
            "Saved native sender changed after provider replacement");
}
void combinedWorld(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "caught-world");
    Test::captureCaughtTestMachine(f.session,content,SessionStorage(f.home));
    auto &s = f.session;
    s.state()->rememberCode({"128.185.0.4", userIdAccessCode("admin", "rosebud")});
    auto connection = s.prepareConnection({"127.0.0.1", "128.185.0.4"}, true, content);
    s.commitConnection(connection);
    auto target = s.prepareSecurity(SecurityEvent::PasswordTarget);
    s.commitSecurity(target);
    f.enqueue();
    s.state()->date += 3;
    const auto before = encodeSessionRecord(*s.state(), content);
    auto world = s.prepareWorldUpdate();
    require(world.caught() && world.outcome() == SecurityCaughtOutcome::Disconnect && world.completedMissions() == 1 &&
                !world.state().connected && world.state().missions.empty() &&
                world.state().findHost("128.185.0.4")->recentHacks.recent == 1 &&
                encodeSessionRecord(*s.state(), content) == before,
            "Computer and recipient effects were not one unpublished world candidate");
    s.commitSecurity(world);
    require(!s.state()->connected && s.state()->messages.size() == 3 && s.state()->account.logs.size() == 1 &&
                s.state()->findHost("128.185.0.4")->recentHacks.recent == 1,
            "Combined world publication lost effects");
}
void custom(const ContentSet &base, const ContentSet &selected, const fs::path &root) {
    Fixture f(selected, root / "custom");
    f.enqueue();
    auto result = f.session.prepareWorldUpdate();
    require(result.completedMissions() == 1 && result.state().account.balance == 3025 &&
                result.state().uplinkRating == 3 && result.state().messages.size() == 2 &&
                result.state().findHost("128.185.0.4")->display == 0 && result.state().links.size() == 5,
            "Custom rewards/narrative/targetability fell back or deleted a saved link");
    f.session.commitSecurity(result);
    f.session.save(SessionStorage(f.home), selected);
    GameSession restarted;
    f.restore(restarted);
    require(restarted.state()->account.balance == 3025 && restarted.state()->mail->uplinkScore == 6,
            "Custom effects did not survive save/reload");
    Fixture ordered(selected, root / "ordered");
    auto second = ordered.session.state()->missions[0];
    second.id = static_cast<std::uint32_t>(ordered.session.state()->missionBoard->nextMissionId++);
    second.contact = "training@example";
    second.details.arguments["contact"] = second.contact;
    ordered.session.state()->missions.push_back(second);
    ordered.enqueue(true, "training@example", 1);
    ordered.enqueue();
    auto order = ordered.session.prepareWorldUpdate();
    require(order.completedMissions() == 2 && order.state().account.balance == 3050 &&
                order.state().messages[1].sender == "internal@Uplink.net" &&
                order.state().messages[2].sender == "training@example",
            "Custom mailbox key order became global arrival order");
    Fixture older(base, root / "provider-change");
    older.session.save(SessionStorage(older.home), base);
    GameSession changed;
    older.restore(changed, &selected);
    require(changed.state()->findHost("128.185.0.4")->targetable == false && changed.state()->mail->uplinkScore == 1,
            "Provider change replaced already saved world facts");
}
SessionDraft submission(const ContentSet &content, const SessionState &state, std::string_view locale = "en") {
    const auto &mission = state.missions.front();
    return {mission.contact,
            "Ignored subject",
            "Reply\n" + formatSessionText(content, locale, mission.description),
            FileData{"Uplink test data", 1, 6, 0, 0, 1, 0},
            {}};
}
void admission(const ContentSet &content, const fs::path &root, bool replacement) {
    Fixture f(content, root / (replacement ? "admission-custom" : "admission-default"));
    auto &s = f.session;
    auto *const model = s.state();
    if (replacement) {
        model->missions[0].contact = "training@example";
        model->missions[0].details.arguments["contact"] = model->missions[0].contact;
    }
    model->draft = {"Retained", "Subject", "mail-private-marker", {}, {{1, "Earlier description"}}};
    model->worldNextUpdate = model->date + 2;
    auto draft = submission(content, *model);
    const auto original = encodeSessionRecord(*model, content);
    const auto files = disk(f.home);
    auto abandoned = s.prepareMailSend(draft, "en");
    const auto prepareEncodes = Debug::sessionRecordEncodes();
    auto accepted = s.prepareMailSend(draft, "en");
    require(Debug::sessionRecordEncodes() == prepareEncodes, "Mail admission encoded its source world");
    require(accepted.outcome() == MailAdmission::Queued && accepted.state().mail->pending.size() == 1 &&
                accepted.state().messages.size() == 1 && accepted.state().missions.size() == 1 &&
                accepted.state().account.logs.empty() && accepted.state().draft == SessionDraft{} &&
                accepted.state().worldNextUpdate == model->worldNextUpdate &&
                accepted.state().randomSeed == model->randomSeed && accepted.state().date == model->date &&
                encodeSessionRecord(*model, content) == original && disk(f.home) == files,
            "Admission published early, evaluated a mission inline or advanced the world");
    draft.attachment->title = "Caller edit";
    require(accepted.state().mail->pending[0].draft.attachment->title == "Uplink test data",
            "Admission borrowed Data");
    rejects([&] { s.save(SessionStorage(f.home / "missing"), content); });
    require(encodeSessionRecord(*model, content) == original && disk(f.home) == files,
            "Failed save consumed a mail candidate or changed its draft");
    s.save(SessionStorage(f.home), content);
    const auto generation = model->generation;
    const auto age = ++model->age;
    auto moved = std::move(accepted);
    rejects([&] { s.commitMailSend(accepted); });
    const auto commitEncodes = Debug::sessionRecordEncodes();
    s.commitMailSend(moved);
    rejects([&] { s.commitMailSend(moved); });
    rejects([&] { s.commitMailSend(abandoned); });
    require(Debug::sessionRecordEncodes() == commitEncodes + 1,
            "Mail encoded more than its single capacity check or encoded a stale candidate");
    require(s.state() == model && model->generation == generation && model->age == age &&
                model->draft == SessionDraft{} &&
                model->mail->pending.size() == 1 && model->mail->nextQueueId == 2,
            "Accepted admission replaced session storage, repeated a send or lost a save generation");
    s.save(SessionStorage(f.home), content);
    GameSession restarted;
    f.restore(restarted);
    const auto stored = disk(f.home);
    for (auto *owner : {&s, &restarted}) {
        owner->state()->date = owner->state()->worldNextUpdate;
        auto boundary = owner->prepareWorldUpdate();
        require(boundary.completedMissions() == 0 && boundary.state().mail->pending.size() == 1,
                "Admitted mail ignored the strict world gate");
        owner->commitSecurity(boundary);
        ++owner->state()->date;
        auto delivered = owner->prepareWorldUpdate();
        require(delivered.completedMissions() == 1 && delivered.state().mail->pending.empty() &&
                    delivered.state().missions.empty() && delivered.state().account.logs.size() == 1 &&
                    delivered.state().messages[1].sender ==
                        (replacement ? "training@example" : "internal@Uplink.net") &&
                    delivered.state().account.balance == (replacement ? 3025 : 3000),
                "Admitted manual claim/Data did not reach selected default/custom mission processing");
        owner->commitSecurity(delivered);
    }
    require(encodeSessionRecord(*s.state(), content) == encodeSessionRecord(*restarted.state(), content) &&
                disk(f.home) == stored,
            "Restarted admitted-mail dispatch differs or writes storage without an explicit save");
}
void repeatedCompanyMailbox(const ContentSet &content, const fs::path &root) {
    Fixture fixture(content, root / "repeated-company-mailbox", {}, true, [](SessionState &state) {
        auto &world = *state.companyWorld;
        auto &first = world.companies.front();
        first.type = 3;
        auto second = first;
        auto publicComputer = world.computers.front();
        auto publicHost = *state.findHost(publicComputer.address);
        publicComputer.address = publicHost.address = "10.20.30.42";
        publicComputer.name = "Fixture Second Public";
        second.publicHost = publicComputer.address;
        second.name = "bank:" + second.publicHost;
        second.repeatedName = first.name;
        publicComputer.company = second.name;
        world.companies.push_back(std::move(second));
        world.computers.push_back(std::move(publicComputer));
        state.hosts.push_back(std::move(publicHost));
    });
    auto &session = fixture.session;
    const auto world = *session.state()->companyWorld;
    const auto &mailbox = world.companies.front().mailbox;
    auto sent = session.prepareMailSend({mailbox, "Reply", "I received your message.", {}, {}}, "en");
    require(sent.outcome() == MailAdmission::Queued && sent.state().mail->pending.size() == 1 &&
                sent.state().mail->pending.front().mailbox == mailbox && sent.state().companyWorld == world,
            "A repeated company mailbox did not admit one message or save both companies");
    session.commitMailSend(sent);
    session.save(SessionStorage(fixture.home), content);
    GameSession reopened;
    fixture.restore(reopened);
    require(reopened.state()->companyWorld == world && reopened.state()->mail->pending.size() == 1 &&
                reopened.state()->mail->pending.front().mailbox == mailbox,
            "The repeated mailbox or its single queued message changed on reload");
}
void immediateMail(const ContentSet &content, const fs::path &root) {
    Fixture f(content, root / "immediate-mail");
    auto &s = f.session;
    s.state()->speed = 0;
    for (const auto &recipient : {std::string("PLAYER"), s.state()->profile.registration.name}) {
        const auto before = *s.state();
        const SessionDraft draft{recipient, "Résumé '{subject}'", "mail-private-marker\n{body} O'Connor", {}, {}};
        auto delivered = s.prepareMailSend(draft, "fr");
        require(delivered.outcome() == MailAdmission::Delivered && delivered.state().mail->pending.empty() &&
                    delivered.state().messages.size() == before.messages.size() + 1 &&
                    delivered.state().worldNextUpdate == before.worldNextUpdate,
                "Player/handle delivery was deferred or changed the world gate");
        const auto &message = delivered.state().messages.back();
        require(message.sender == "PLAYER" && message.to == recipient && message.date == before.date &&
                    formatSessionText(content, "en", message.from) == "PLAYER" &&
                    formatSessionText(content, "fr", message.subject) == draft.subject &&
                    formatSessionText(content, "en", message.body) == draft.body,
                "Direct delivery interpreted or translated player-authored text");
        s.commitMailSend(delivered);
    }
    const auto before = *s.state();
    const SessionDraft unknown{
        "unknown@example", "Unused subject", "Unknown\n{body}", FileData{"Uplink test data", 1, 6, 0, 0, 1, 0}, {}};
    auto bounced = s.prepareMailSend(unknown, "en");
    const auto &message = bounced.state().messages.back();
    require(bounced.outcome() == MailAdmission::Bounced && bounced.state().mail->pending.empty() &&
                bounced.state().messages.size() == before.messages.size() + 1 && message.sender == "MAIL SERVER" &&
                formatSessionText(content, "en", message.subject) ==
                    "Failed to deliver this email - unknown recipient" &&
                formatSessionText(content, "en", message.body) == unknown.body &&
                bounced.state().account == before.account && bounced.state().worldNextUpdate == before.worldNextUpdate,
            "Unknown-recipient bounce was deferred, guessed a mailbox or lost its original body");
    s.commitMailSend(bounced);
    s.save(SessionStorage(f.home), content);
    GameSession restored;
    f.restore(restored);
    require(encodeSessionRecord(*restored.state(), content) == encodeSessionRecord(*s.state(), content),
            "Immediate delivery/bounce did not survive save/reload");
    auto withData = unknown;
    withData.to = "PLAYER";
    const auto original = encodeSessionRecord(*s.state(), content);
    rejects([&] { s.prepareMailSend(withData, "en"); });
    require(encodeSessionRecord(*s.state(), content) == original, "Unsupported incoming Data was discarded as success");
    withData.attachment.reset();
    auto retry = s.prepareMailSend(withData, "en");
    s.commitMailSend(retry);
    s.state()->missions.clear();
    const auto messages = s.state()->messages.size();
    auto known = s.prepareMailSend(SessionDraft{"internal@Uplink.net", {}, "No active claim", {}, {}}, "en");
    require(known.outcome() == MailAdmission::Queued, "Mailbox availability depended on an active mission");
    s.commitMailSend(known);
    auto consumed = s.prepareWorldUpdate();
    require(consumed.state().mail->pending.empty() && consumed.state().messages.size() == messages,
            "Unmatched mail to a known recipient bounced or invented a mission");
    s.commitSecurity(consumed);
}
void selectedAdmission(const IcuData &icu, const fs::path &base, const fs::path &root) {
    const auto script = Detail::readFile(root / "mail_admission.lua", maxScriptSourceBytes);
    for (const bool failed : {false, true}) {
        const std::string name = failed ? "failed-mail-admission" : "selected-mail-admission";
        const auto content = ContentSet::load({base, root / name}, &icu);
        Fixture fixture(content, root / (name + "-session"));
        auto &session = fixture.session;
        auto &world = *session.state();
        world.draft = {"Retained", "Subject", "Original body", {}};
        const SessionStorage storage(fixture.home);
        session.save(storage, content);
        const auto before = encodeSessionRecord(world, content);
        const auto files = disk(fixture.home);
        std::optional<SessionMailSend> candidate;
        using enum ScriptKind;
        ScriptProgram scenario(std::string(script.begin(), script.end()), "mail_admission.lua", {
            {"prepare", {String}, String, [&](auto args) -> ScriptValue {
                auto submission = world.draft;
                submission.to = std::get<std::string>(args[0]);
                try {
                    candidate.emplace(session.prepareMailSend(std::move(submission), "en"));
                    return std::string(candidate->outcome() == MailAdmission::Bounced ? "bounce" : "other");
                } catch (const std::exception &error) {
                    return std::string(error.what());
                }
            }},
            {"unchanged", {}, Boolean, [&](auto) {
                return encodeSessionRecord(world, content) == before && disk(fixture.home) == files;
            }},
            {"publish", {}, Nil, [&](auto) -> ScriptValue {
                session.commitMailSend(candidate.value());
                candidate.reset();
                return {};
            }},
            {"inbox_count", {}, Integer, [&](auto) { return std::int64_t(world.messages.size()); }},
            {"queue_count", {}, Integer, [&](auto) { return std::int64_t(world.mail->pending.size()); }},
            {"draft_empty", {}, Boolean, [&](auto) { return world.draft == SessionDraft{}; }},
            {"sender", {}, String, [&](auto) { return world.messages.back().sender; }},
            {"body", {}, String, [&](auto) { return formatSessionText(content, "en", world.messages.back().body); }},
            {"disk_unchanged", {}, Boolean, [&](auto) { return disk(fixture.home) == files; }},
            {"roundtrip", {}, Boolean, [&](auto) {
                session.save(storage, content);
                GameSession reopened;
                fixture.restore(reopened);
                return encodeSessionRecord(*reopened.state(), content) == encodeSessionRecord(world, content);
            }},
        });
        const std::array<ScriptValue, 1> args{failed};
        scenario.invoke("run", args);
    }
}

void claimCapture(const IcuData &icu, const fs::path &base, const fs::path &root) {
    const auto source = Detail::readFile(root / "mail_claim_capture.lua", maxScriptSourceBytes);
    for (const std::string name : {"default", "narrow-claim-capture", "duplicate-claim-capture", "invalid-claim-capture"}) {
        std::vector<fs::path> packs{base, root / "claim-translation"};
        if (name != "default") packs.push_back(root / name);
        const auto content = ContentSet::load(packs, &icu);
        Fixture fixture(content, root / (name + "-claim-session"));
        auto &session = fixture.session;
        auto &world = *session.state();
        const auto first = world.missions.front();
        for (int added = 0; added < 2; ++added) {
            auto mission = first;
            mission.id = static_cast<std::uint32_t>(world.missionBoard->nextMissionId++);
            world.missions.push_back(std::move(mission));
        }
        world.draft = {first.contact, "Subject", "Stored body", {}, {{first.id, "Previously captured résumé"}}};
        const SessionStorage storage(fixture.home);
        session.save(storage, content);
        const auto before = encodeSessionRecord(world, content);
        const auto files = disk(fixture.home);
        std::optional<SessionMailSend> candidate;
        GameSession reopened;
        const auto claims = [&]() -> const std::vector<MissionClaim> & {
            return (reopened.state() ? *reopened.state() : candidate.value().state()).mail->pending.at(0).draft.claims;
        };
        using enum ScriptKind;
        ScriptProgram scenario(std::string(source.begin(), source.end()), "mail_claim_capture.lua", {
            {"prepare", {}, String, [&](auto) -> ScriptValue {
                try {
                    candidate.emplace(session.prepareMailSend(world.draft, "fr"));
                    return std::string(candidate->outcome() == MailAdmission::Queued ? "queued" : "other");
                } catch (const std::exception &error) {
                    return std::string(error.what());
                }
            }},
            {"unchanged", {}, Boolean, [&](auto) {
                return encodeSessionRecord(world, content) == before && disk(fixture.home) == files;
            }},
            {"claim_count", {}, Integer, [&](auto) { return std::int64_t(claims().size()); }},
            {"claim_id", {Integer}, Integer, [&](auto args) {
                return std::int64_t(claims().at(std::get<std::int64_t>(args[0]) - 1).mission);
            }},
            {"claim_text", {Integer}, String, [&](auto args) {
                return claims().at(std::get<std::int64_t>(args[0]) - 1).description;
            }},
            {"mission_id", {Integer}, Integer, [&](auto args) {
                return std::int64_t(world.missions.at(std::get<std::int64_t>(args[0]) - 1).id);
            }},
            {"publish_and_reload", {}, Nil, [&](auto) -> ScriptValue {
                session.commitMailSend(candidate.value());
                session.save(storage, content);
                fixture.restore(reopened);
                return {};
            }},
        });
        const std::array<ScriptValue, 1> args{name};
        scenario.invoke("run", args);
    }
}

void admissionGuards(const ContentSet &content, const fs::path &base, const IcuData &icu, const fs::path &root) {
    Fixture f(content, root / "admission-guards");
    auto &s = f.session;
    const auto initial = *s.state();
    const auto draft = submission(content, initial);
    for (const auto field : {"draft", "date", "queue", "mission", "inbox"}) {
        auto pending = s.prepareMailSend(draft, "en");
        if (std::string_view(field) == "draft")
            s.state()->draft.body = "Changed draft";
        else if (std::string_view(field) == "date")
            ++s.state()->date;
        else if (std::string_view(field) == "queue")
            ++s.state()->mail->nextQueueId;
        else if (std::string_view(field) == "mission")
            s.state()->missions[0].payment = 1;
        else
            s.state()->messages.clear();
        const auto before = encodeSessionRecord(*s.state(), content);
        rejects([&] { s.commitMailSend(pending); });
        require(encodeSessionRecord(*s.state(), content) == before, "Stale admission changed the live world");
        *s.state() = initial;
    }
    s.state()->mail->nextQueueId = UINT32_MAX;
    rejects([&] { s.prepareMailSend(draft, "en"); });
    *s.state() = initial;
    s.state()->mail->nextMessageId = UINT32_MAX;
    rejects([&] { s.prepareMailSend(SessionDraft{"PLAYER", {}, {}, {}, {}}, "en"); });
    *s.state() = initial;
    for (unsigned i = 0; i < 256; ++i)
        s.state()->mail->pending.push_back(
            {s.state()->mail->nextQueueId++, s.state()->date, "PLAYER", draft.to, draft});
    const auto full = encodeSessionRecord(*s.state(), content);
    rejects([&] { s.prepareMailSend(draft, "en"); });
    require(encodeSessionRecord(*s.state(), content) == full, "Full recipient queue evicted mail or changed its draft");
    s.state()->mail->pending.clear();
    auto retry = s.prepareMailSend(draft, "en");
    s.commitMailSend(retry);
    *s.state() = initial;
    while (s.state()->messages.size() < 256) {
        auto message = s.state()->messages.front();
        message.id = s.state()->mail->nextMessageId++;
        s.state()->messages.push_back(std::move(message));
    }
    const auto inbox = encodeSessionRecord(*s.state(), content);
    rejects([&] { s.prepareMailSend(SessionDraft{"PLAYER", {}, {}, {}, {}}, "en"); });
    rejects([&] { s.prepareMailSend(SessionDraft{"unknown", {}, {}, {}, {}}, "en"); });
    require(encodeSessionRecord(*s.state(), content) == inbox, "Full player inbox evicted existing mail");
    s.state()->messages.pop_back();
    auto available = s.prepareMailSend(SessionDraft{"PLAYER", {}, {}, {}, {}}, "en");
    s.commitMailSend(available);
    s.state()->messages.pop_back();
    auto bounceRetry = s.prepareMailSend(SessionDraft{"unknown", {}, {}, {}, {}}, "en");
    s.commitMailSend(bounceRetry);
    for (const auto variant : {"error", "missing-argument", "foreign-key", "budget", "route-host", "route-value"}) {
        const auto selected = ContentSet::load({base, root / variant}, &icu);
        Fixture broken(selected, root / (std::string("send-") + variant));
        const auto before = encodeSessionRecord(*broken.session.state(), selected);
        const auto files = disk(broken.home);
        rejects(
            [&] { broken.session.prepareMailSend(SessionDraft{"unknown", {}, "mail-private-marker", {}, {}}, "en"); });
        require(encodeSessionRecord(*broken.session.state(), selected) == before && disk(broken.home) == files,
                "Failed selected routing/bounce published partial mail or wrote storage");
    }
    // The preflight must measure the world being published, including unrelated
    // growth after the draft was prepared.
    s.state()->messages.pop_back();
    const auto hostCount = s.state()->hosts.size();
    auto oversized = s.prepareMailSend(SessionDraft{"PLAYER", {}, "Check record capacity", {}, {}}, "en");
    for (unsigned i = 1; i <= 22; ++i) {
        auto host = s.state()->hosts.front();
        host.address = "222.111.97." + std::to_string(i);
        host.files.emplace(FileBank::maxCapacity);
        s.state()->hosts.push_back(std::move(host));
    }
    const auto expanded = *s.state();
    try {
        s.commitMailSend(oversized);
        throw std::runtime_error("Mail accepted a world larger than the save record limit");
    } catch (const SessionRecordError &error) {
        require(error.code() == SessionRecordCode::SizeLimit, "Mail capacity returned the wrong rejection");
    }
    require(s.state()->sameWorld(expanded), "Rejected mail capacity check published part of the draft");
    s.state()->hosts.resize(hostCount);
    s.commitMailSend(oversized);
    auto invalidated = s.prepareMailSend(draft, "en");
    s.reset();
    rejects([&] { s.commitMailSend(invalidated); });
    GameSession empty;
    rejects([&] { empty.prepareMailSend(draft, "en"); });
    auto cancellation = std::make_shared<std::atomic_bool>(false);
    Fixture cancelled(content, root / "admission-cancelled", cancellation);
    auto pending = cancelled.session.prepareMailSend(draft, "en");
    const auto before = encodeSessionRecord(*cancelled.session.state(), content);
    cancellation->store(true);
    rejects([&] { cancelled.session.commitMailSend(pending); });
    require(encodeSessionRecord(*cancelled.session.state(), content) == before,
            "Cancelled admission changed the live world");
}
void documentMail(const ContentSet &content, const fs::path &base, const IcuData &icu, const fs::path &root) {
    constexpr std::string_view document = "getting-started.tools";
    constexpr std::string_view subject = "hacker-elite:remote.help.getting-started.tools.subtitle";
    constexpr std::string_view body = "hacker-elite:remote.help.getting-started.tools.body";
    const auto login = [](GameSession &session, const ContentSet &selected) {
        auto connection = session.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, selected);
        session.commitConnection(connection);
        auto authentication = session.prepareAuthentication("Agent", "mail-private-marker");
        require(bool(authentication), "Document fixture could not authenticate");
        session.commitAuthentication(*authentication);
    };
    Fixture f(content, root / "documents");
    auto &s = f.session;
    rejects([&] { s.prepareDocumentMail(document); });
    auto unauthenticated = s.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
    s.commitConnection(unauthenticated);
    rejects([&] { s.prepareDocumentMail(document); });
    login(s, content);
    s.state()->draft = {"retained@fixture", "Retained draft", "Résumé in the draft", {}, {}};
    s.state()->draft.attachment = FileData{"Retained evidence", 1, 1, 0, 0, 1, 0};
    s.state()->draft.claims = {
        {s.state()->missions.front().id, formatSessionText(content, "en", s.state()->missions.front().description)}};
    s.save(SessionStorage(f.home), content);
    const auto files = disk(f.home);
    auto before = *s.state();
    auto discarded = s.prepareDocumentMail(document);
    auto accepted = s.prepareDocumentMail(document);
    require(encodeSessionRecord(*s.state(), content) == encodeSessionRecord(before, content) &&
                accepted.outcome() == MailAdmission::Delivered && disk(f.home) == files,
            "Document preparation published mail or changed storage");
    const auto receipt = accepted.state().messages.back();
    require(receipt.id == before.mail->nextMessageId && receipt.date == before.date && receipt.to == "PLAYER" &&
                receipt.sender == "Uplink Internal Services System" && receipt.links.empty() && receipt.codes.empty() &&
                receipt.from == before.findHost("128.185.0.8")->name && receipt.subject.key == subject &&
                receipt.body.key == body && receipt.subject.behavior == receipt.from.behavior &&
                receipt.body.behavior == receipt.from.behavior && receipt.subject.arguments.empty() && receipt.body.arguments.empty() &&
                formatSessionText(content, "en", receipt.body) == content.catalogs().lookup("en", body).message.text &&
                formatSessionText(content, "fr", receipt.body) ==
                    content.catalogs().lookup("fr", body).message.text,
            "Document receipt lost complete/localizable source, raw sender or native metadata");
    auto expected = before;
    expected.messages.push_back(receipt);
    ++expected.mail->nextMessageId;
    require(encodeSessionRecord(accepted.state(), content) == encodeSessionRecord(expected, content),
            "Document candidate changed more than inbox/identity state");
    s.commitMailSend(accepted);
    rejects([&] { s.commitMailSend(accepted); });
    rejects([&] { s.commitMailSend(discarded); });
    auto duplicate = s.prepareDocumentMail(document);
    s.commitMailSend(duplicate);
    require(s.state()->messages.size() == before.messages.size() + 2 &&
                s.state()->messages.back().id == receipt.id + 1 && s.state()->draft == before.draft &&
                s.state()->worldNextUpdate == before.worldNextUpdate && disk(f.home) == files,
            "Repeated document clicks deduplicated, cleared the draft or consumed the world cursor");
    auto movedFrom = s.prepareDocumentMail(document);
    auto moved = std::move(movedFrom);
    rejects([&] { s.commitMailSend(movedFrom); });
    s.commitMailSend(moved);
    auto staleAccess = s.prepareDocumentMail(document);
    auto authentication = s.prepareAuthentication("Agent", "mail-private-marker");
    require(bool(authentication), "Document fixture could not renew access");
    s.commitAuthentication(*authentication);
    rejects([&] { s.commitMailSend(staleAccess); });
    auto staleInbox = s.prepareDocumentMail(document);
    ++s.state()->mail->nextMessageId;
    rejects([&] { s.commitMailSend(staleInbox); });
    auto unrelatedDraft = s.prepareDocumentMail(document);
    s.state()->draft.body += " edited";
    const auto editedDraft = s.state()->draft;
    s.commitMailSend(unrelatedDraft);
    require(s.state()->draft == editedDraft, "Document delivery overwrote an unrelated draft edit");
    s.state()->draft = before.draft;
    const auto retained = encodeSessionRecord(*s.state(), content);
    rejects([&] { s.prepareDocumentMail("getting-started.introduction"); });
    rejects([&] { s.prepareDocumentMail("hacker-elite:remote.help.getting-started.tools.body"); });
    require(encodeSessionRecord(*s.state(), content) == retained && disk(f.home) == files,
            "Invalid document references changed the live world or storage");
    auto after = *s.state();
    while (s.state()->messages.size() < 256) {
        auto message = receipt;
        message.id = s.state()->mail->nextMessageId++;
        s.state()->messages.push_back(std::move(message));
    }
    const auto full = encodeSessionRecord(*s.state(), content);
    rejects([&] { s.prepareDocumentMail(document); });
    require(encodeSessionRecord(*s.state(), content) == full, "Full inbox partially appended a document");
    *s.state() = after;
    s.state()->mail->nextMessageId = UINT32_MAX;
    rejects([&] { s.prepareDocumentMail(document); });
    *s.state() = after;
    auto acrossSave = s.prepareDocumentMail(document);
    s.save(SessionStorage(f.home), content);
    const auto generation = s.state()->generation;
    s.commitMailSend(acrossSave);
    require(s.state()->generation == generation && s.state()->draft == before.draft,
            "Storage-only generation advance invalidated or changed a document candidate");
    s.save(SessionStorage(f.home), content);
    const auto saved = disk(f.home);
    GameSession restarted;
    f.restore(restarted);
    const auto &restored = restarted.state()->messages.back();
    require(disk(f.home) == saved && restored.sender == receipt.sender &&
                formatSessionText(content, "fr", restored.body) ==
                    content.catalogs().lookup("fr", body).message.text &&
                restarted.state()->draft == before.draft,
            "Document restore rewrote files, lost localization or changed the draft");
    const auto translated = ContentSet::load({base, root / "document-translation"}, &icu);
    require(translated.sha256() == content.sha256() &&
                formatSessionText(translated, "en", restored.body) == "Le document a changé." &&
                formatSessionText(translated, "en", restored.from) == "Autre nom du serveur" &&
                restored.sender == receipt.sender && disk(f.home) == saved,
            "Saved document references became snapshots, changed gameplay identity or replaced the raw sender");
    for (const auto variant : {"custom", "unknown", "error", "host", "oversize", "embedded-nul", "type"}) {
        const auto selected = ContentSet::load({base, root / (std::string("sender-") + variant)}, &icu);
        GameSession custom;
        f.restore(custom, &selected);
        login(custom, selected);
        const auto original = encodeSessionRecord(*custom.state(), selected);
        if (std::string_view(variant) == "custom") {
            auto change = custom.prepareDocumentMail(document);
            custom.commitMailSend(change);
            require(custom.state()->messages.back().sender == "practice@example" &&
                        custom.state()->messages[1].sender == receipt.sender,
                    "Selected sender data was bypassed or overwrote a known saved identity");
        } else {
            rejects([&] { custom.prepareDocumentMail(document); });
            require(encodeSessionRecord(*custom.state(), selected) == original,
                    "Failed selected document sender published partial mail or used a fallback");
        }
        require(disk(f.home) == saved, "Selected document sender wrote storage during preparation");
    }
    auto cancellation = std::make_shared<std::atomic_bool>(false);
    Fixture cancelled(content, root / "document-cancelled", cancellation);
    login(cancelled.session, content);
    auto pending = cancelled.session.prepareDocumentMail(document);
    const auto original = encodeSessionRecord(*cancelled.session.state(), content);
    cancellation->store(true);
    rejects([&] { cancelled.session.commitMailSend(pending); });
    require(encodeSessionRecord(*cancelled.session.state(), content) == original,
            "Cancelled document publication changed the live world");
    for (const auto variant : {"route-host", "route-value", "document-route"}) {
        const auto selected = ContentSet::load({base, root / variant}, &icu);
        GameSession unavailable;
        f.restore(unavailable, &selected);
        login(unavailable, selected);
        const auto before = encodeSessionRecord(*unavailable.state(), selected);
        rejects([&] { unavailable.prepareDocumentMail(document); });
        require(encodeSessionRecord(*unavailable.state(), selected) == before && disk(f.home) == saved,
                "Document delivery bypassed selected routing or published an unsupported recipient");
    }
    for (const auto variant : {"custom", "undeclared", "missing", "partial", "error"}) {
        const auto selected = ContentSet::load({base, root / (std::string("documents-") + variant)}, &icu);
        GameSession custom;
        f.restore(custom, &selected);
        login(custom, selected);
        const auto before = encodeSessionRecord(*custom.state(), selected);
        rejects([&] { custom.prepareDocumentMail(document); });
        require(encodeSessionRecord(*custom.state(), selected) == before && disk(f.home) == saved,
                "Rejected receipt changed the session or fell back to the default document");
        if (std::string_view(variant) == "custom") {
            constexpr auto introduction = "getting-started.introduction";
            require(!custom.canMailDocument(document) && custom.canMailDocument(introduction),
                    "Help availability ignored the selected document rule");
            auto change = custom.prepareDocumentMail(introduction);
            custom.commitMailSend(change);
            const auto &delivered = custom.state()->messages.back();
            require(delivered.subject.key == "hacker-elite:remote.help.getting-started.introduction.subtitle" &&
                        delivered.body.key == "hacker-elite:remote.help.getting-started.introduction.body",
                    "Selected document rule did not control the delivered receipt");
        }
    }
    auto retired = s.prepareDocumentMail(document);
    s.reset();
    rejects([&] { s.commitMailSend(retired); });
    rejects([&] { s.prepareDocumentMail(document); });
}
void abandonment(const ContentSet &content, const fs::path &base, const IcuData &icu, const fs::path &root) {
    struct Vector {
        unsigned rank;
        std::int32_t score;
        unsigned difficulty;
        std::int32_t result;
        unsigned rating, notices;
    };
    unsigned serial = 0;
    for (const auto v : {Vector{0,0,10,0,0,1}, {1,1,10,1,1,1}, {2,2,10,2,2,1}, {2,1000,10,1000,2,1},
                         {3,6,1,4,2,2}, {3,6,0,6,3,1}, {3,6,50,2,2,2}, {4,16,1,14,3,2},
                         {4,20,1,18,4,1}, {16,3000,1,2998,16,1}, {16,INT32_MAX,65535,INT32_MAX-131070,16,1},
                         {3,100,1,98,7,2}, {3,62,1,60,6,3}}) {
        Fixture f(content, root / ("abandon-vector-" + std::to_string(serial++)));
        auto &state = *f.session.state();
        state.uplinkRating = v.rank; state.mail->uplinkScore = v.score;
        state.creditRating = 16;
        state.missions.front().difficulty = v.difficulty;
        const auto assigned = state.missions.front();
        const auto original = state;
        const auto before = encodeSessionRecord(state, content);
        const auto files = disk(f.home);
        auto dropped = f.session.prepareMissionAbandonment(assigned.id);
        require(encodeSessionRecord(state, content) == before && disk(f.home) == files,
                "Abandonment preparation published or saved effects");
        auto prepared = f.session.prepareMissionAbandonment(assigned.id);
        require(prepared.outcome() == MailAdmission::MissionAbandoned && prepared.state().missions.empty() &&
                    prepared.state().mail->uplinkScore == v.result && prepared.state().uplinkRating == v.rating &&
                    prepared.state().messages.size() == original.messages.size() + v.notices &&
                    prepared.state().account == original.account && prepared.state().creditRating == original.creditRating &&
                    prepared.state().neuromancerRating == original.neuromancerRating &&
                    prepared.state().mail->neuromancerScore == original.mail->neuromancerScore,
                "Native abandonment penalty, guard, floor, ratings or notice count differs");
        const auto &failure = prepared.state().messages.back();
        require(failure.sender == "Uplink" &&
                    formatSessionText(content, "en", failure.subject) == "Mission FAILED" &&
                    formatSessionText(content, "en", failure.body).find(formatSessionText(content, "en", assigned.description)) != std::string::npos &&
                    formatSessionText(content, "en", failure.body).find("You abandoned the mission.") != std::string::npos,
                "Failure mail lost its captured description, reason or canonical contact");
        if (v.notices > 1) {
            const auto first = formatSessionText(content, "en", prepared.state().messages[original.messages.size()].subject);
            require(first == (v.notices == 3 ? "Information for Skilled Agents" :
                             v.rating > v.rank ? "Congratulations" : "Uplink WARNING"),
                    "Employer failure mail preceded the native rating messages");
        }
        auto preserved = original;
        preserved.missions.clear(); preserved.messages = prepared.state().messages; preserved.mail = prepared.state().mail;
        preserved.uplinkRating = v.rating;
        require(encodeSessionRecord(preserved, content) == encodeSessionRecord(prepared.state(), content),
                "Failure changed target Data, links, bank, pending claims, IDs, queue or RNG");
        f.session.commitMailSend(prepared);
        const auto after = encodeSessionRecord(state, content);
        rejects([&] { f.session.commitMailSend(prepared); });
        rejects([&] { f.session.commitMailSend(dropped); });
        rejects([&] { f.session.prepareMissionAbandonment(assigned.id); });
        require(encodeSessionRecord(state, content) == after && disk(f.home) == files,
                "Repeated/stale abandonment published or saved twice");
        f.session.save(SessionStorage(f.home), content);
        GameSession reopened; f.restore(reopened);
        require(encodeSessionRecord(*reopened.state(), content) == encodeSessionRecord(state, content),
                "Saved abandonment repeated or lost effects/deadlines");
    }
    for (const auto name : {"abandon-custom", "abandon-error", "abandon-unsupported", "abandon-index",
                            "abandon-duplicate", "abandon-complete", "abandon-omit", "abandon-budget"}) {
        const auto selected = ContentSet::load({base, root / name}, &icu);
        Fixture f(selected, root / (std::string(name) + "-session"));
        auto &state = *f.session.state(); state.uplinkRating = 3; state.mail->uplinkScore = 6;
        state.missions[0].difficulty = 1;
        const auto before = encodeSessionRecord(state, selected);
        const auto files = disk(f.home);
        if (std::string_view(name) == "abandon-custom") {
            auto prepared = f.session.prepareMissionAbandonment(1);
            require(prepared.state().mail->uplinkScore == 5 && prepared.state().account.balance == state.account.balance + 17 &&
                        prepared.state().account.logs.size() == state.account.logs.size() + 1,
                    "Custom failure consequences fell back to native policy");
            f.session.commitMailSend(prepared); f.session.save(SessionStorage(f.home), selected);
            GameSession reopened; f.restore(reopened);
            require(encodeSessionRecord(*reopened.state(), selected) == encodeSessionRecord(state, selected),
                    "Custom failure consequence was lost on reopen");
        } else {
            rejects([&] { f.session.prepareMissionAbandonment(1); });
            rejects([&] { f.session.prepareMissionAbandonment(1); });
            require(encodeSessionRecord(state, selected) == before && disk(f.home) == files,
                    "Invalid/unsupported failure outcome published or fell back");
        }
    }
    rejects([&] { ContentSet::load({base, root / "retired-v3"}, &icu); });
    {
        Fixture f(content, root / "abandon-middle-assignment");
        auto &state = *f.session.state();
        const auto first = state.missions.front();
        for (unsigned i = 0; i < 2; ++i) {
            auto mission = first; mission.id = state.missionBoard->nextMissionId++;
            state.missions.push_back(mission);
        }
        auto offered = first; offered.id = state.missionBoard->nextMissionId++;
        state.missionBoard->offers.push_back({offered, state.date, offered.details, 0, 0});
        const auto third = state.missions.back();
        const auto board = state.missionBoard;
        auto prepared = f.session.prepareMissionAbandonment(state.missions[1].id);
        f.session.commitMailSend(prepared);
        require(state.missions == std::vector<SessionMission>{first,third} && state.missionBoard == board,
                "Abandonment removed a different assignment, reordered survivors or changed available offers/IDs");
    }
    for (const bool translated : {false, true}) {
        const auto selected = ContentSet::load(translated ? std::vector<fs::path>{base, root / "company-translation"}
                                                         : std::vector<fs::path>{base}, &icu);
        Fixture company(selected, root / (translated ? "abandon-company-translated" : "abandon-company"), {}, true);
        auto &state = *company.session.state();
        const auto employer = state.companyWorld->companies.front().name;
        auto prepared = company.session.prepareMissionAbandonment(state.missions.front().id);
        require(prepared.state().messages.back().sender == employer &&
                    formatSessionText(selected, "en", prepared.state().messages.back().from) ==
                        formatSessionText(selected, "en", state.missions.front().employer),
                "Failure sender used the contact mailbox or translated company caption as its identity");
    }
    for (const auto scenario : {"unknown-employer", "inbox-full", "message-id"}) {
        Fixture f(content, root / (std::string("abandon-bounds-") + scenario));
        auto &state = *f.session.state();
        state.uplinkRating = 3; state.mail->uplinkScore = 6; state.missions.front().difficulty = 1;
        if (scenario == std::string_view("unknown-employer")) {
            state.missions.front().contact = "unknown@example.net";
            state.missions.front().details.arguments["contact"] = state.missions.front().contact;
        } else if (scenario == std::string_view("message-id")) state.mail->nextMessageId = UINT32_MAX;
        else {
            while (state.messages.size() < 255) {
                auto message = state.messages.front(); message.id = state.mail->nextMessageId++;
                state.messages.push_back(std::move(message));
            }
        }
        const auto before = encodeSessionRecord(state, content);
        rejects([&] { f.session.prepareMissionAbandonment(state.missions.front().id); });
        require(encodeSessionRecord(state, content) == before, "Failure bounds published a partial penalty or notice");
    }
    {
        Fixture overflow(content, root / "abandon-score-wrapping");
        auto &state = *overflow.session.state();
        state.uplinkRating = 3; state.mail->uplinkScore = INT32_MIN; state.missions.front().difficulty = 1;
        const auto before = encodeSessionRecord(state, content);
        const auto messages = state.messages.size();
        auto wrapped = overflow.session.prepareMissionAbandonment(state.missions.front().id);
        require(wrapped.state().mail->uplinkScore == INT32_MAX - 1 && wrapped.state().uplinkRating == 16 &&
                wrapped.state().creditRating == 16 && wrapped.state().missions.empty() &&
                wrapped.state().messages.size() == messages + 2 &&
                wrapped.state().messages[messages].subject.key == "hacker-elite:mail.uplink.subject" &&
                wrapped.state().messages[messages + 1].subject.key == "hacker-elite:mail.failed.subject" &&
                encodeSessionRecord(state, content) == before,
                "Abandonment did not preserve native score wrapping and ordered notices");
        overflow.session.commitMailSend(wrapped);
        require(state.mail->uplinkScore == INT32_MAX - 1 && state.uplinkRating == 16 && state.missions.empty(),
                "Wrapped abandonment was not published atomically");
    }
    for (const auto field : {"mission", "date", "draft", "queue", "account"}) {
        Fixture f(content, root / (std::string("abandon-stale-") + field));
        auto pending = f.session.prepareMissionAbandonment(1);
        auto &state = *f.session.state();
        if (field == std::string_view("mission")) ++state.missions.front().difficulty;
        if (field == std::string_view("date")) ++state.date;
        if (field == std::string_view("draft")) state.draft.body = "Other claim";
        if (field == std::string_view("queue")) ++state.worldSchedule->nextSequence;
        if (field == std::string_view("account")) ++state.account.balance;
        const auto before = encodeSessionRecord(state, content);
        rejects([&] { f.session.commitMailSend(pending); });
        require(encodeSessionRecord(state, content) == before, "Stale failure command changed the live world");
    }
    Fixture f(content, root / "abandon-retired-claim");
    f.enqueue();
    const auto retired = f.session.state()->missions.front();
    f.session.state()->draft.claims = {{retired.id, formatSessionText(content, "en", retired.description)}};
    auto failure = f.session.prepareMissionAbandonment(retired.id); f.session.commitMailSend(failure);
    auto replacement = retired; replacement.id = f.session.state()->missionBoard->nextMissionId++;
    f.session.state()->missions.push_back(replacement);
    f.session.save(SessionStorage(f.home), content);
    GameSession reopened; f.restore(reopened);
    const auto balance = reopened.state()->account.balance;
    auto world = reopened.prepareWorldUpdate(); reopened.commitSecurity(world);
    require(reopened.state()->missions == std::vector<SessionMission>{replacement} &&
                reopened.state()->account.balance == balance && reopened.state()->mail->pending.empty() &&
                reopened.state()->draft.claims.front().mission == retired.id,
            "Retired saved claim completed a new mission with the same description");
    auto token = std::make_shared<std::atomic_bool>(false);
    Fixture cancelled(content, root / "abandon-cancelled", token);
    auto pending = cancelled.session.prepareMissionAbandonment(1);
    const auto before = encodeSessionRecord(*cancelled.session.state(), content);
    token->store(true);
    rejects([&] { cancelled.session.commitMailSend(pending); });
    require(encodeSessionRecord(*cancelled.session.state(), content) == before, "Cancelled failure command published");
    cancelled.session.reset();
    rejects([&] { cancelled.session.commitMailSend(pending); });
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5) return 2;
        const IcuData icu{fs::path(argv[1])};
        const auto base = fs::path(argv[2]), root = fs::path(argv[3]), example = fs::path(argv[4]);
        if (example == "--account-change" || example == "--account-change-logged" || example == "--account-change-restart") {
            accountChangeMail(icu, base, root, example == "--account-change-restart", example == "--account-change-logged"); return 0;
        }
        if(example=="--all"||example=="--all-logged"||example=="--all-restart") {
            allDeletion(icu,base,root,example=="--all-restart",example=="--all-logged");return 0;
        }
        if(example=="--theft"||example=="--theft-logged"||example=="--theft-restart") {
            allTheft(icu,base,root,example=="--theft-restart",example=="--theft-logged");return 0;
        }
        const auto content = ContentSet::load({base}, &icu);
        contributionClaims(ContentSet::load({base, root / "plain", root / "sealed"}, &icu));
        defaults(content, root);
        deletionDelivery(content, icu, base, root);
        fineAbandonment(content,root);
        const auto companyTranslation = ContentSet::load({base, root / "company-translation"}, &icu);
        companyDelivery(content, companyTranslation, root);
        failures(content, base, icu, root);
        combinedWorld(content, root);
        legacyFacts(content, root);
        senderFacts(content, base, icu, root);
        const auto selected = ContentSet::load({base, example}, &icu);
        custom(content, selected, root);
        admission(content, root, false);
        admission(selected, root, true);
        repeatedCompanyMailbox(content, root);
        immediateMail(content, root);
        selectedAdmission(icu, base, root);
        claimCapture(icu, base, root);
        admissionGuards(content, base, icu, root);
        documentMail(content, base, icu, root);
        abandonment(content, base, icu, root);
        std::cout << "Mail admission/world publication, duplicate/stale guards, atomicity and default/custom restart "
                     "passed\n";
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
