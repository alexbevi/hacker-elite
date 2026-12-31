// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "game/incoming_mail.h"
#include "game/plot.h"
#include "game/console_operation.h"
#include "game/access_codes.h"
#include "game/session_mail.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "game/session_random.h"
#include "game/game_session.h"
#include "profiles/onboarding_identity.h"
#include "profiles/onboarding_profile.h"
#include "resources/detail.h"
#include "scripts/program.h"
#include "software_market_world_fixture.h"
#include "actor_world_fixture.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <iostream>
#include <limits>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &error) {
        require(std::string_view(error.what()).find("incoming-private-marker") == std::string_view::npos,
                "Incoming provider error exposed private data"); return;
    }
    throw std::runtime_error("Expected incoming-mail rejection");
}
void legacyDeliveryClaim(const ContentSet &legacy, const ContentSet &exact, SessionState world) {
    constexpr auto contact = "dispatch@survey.net";
    world = prepareWorldSchedule(legacy, world, false);
    world.progress = SessionProgress{};
    auto &assignment = world.missions.front();
    assignment.type = 0;
    assignment.specialMission = 17;
    assignment.contact = contact;
    assignment.links = {Test::companyInternal};
    const std::string wording = "Survey [relay].%";
    const auto fallback = formatSessionText(legacy, "en", assignment.description);
    SessionDraft draft{contact, "Legacy claim", "Report: " + wording, {}, {{assignment.id, wording}}};
    const auto handled = [&](const ContentSet &content) {
        return runPlotReply(content, world, contact, draft).handled;
    };

    require(handled(legacy) && !handled(exact), "The selected delivery rule did not decide the literal claim");
    draft.body = wording;
    require(handled(exact), "The replacement claim rule did not accept the exact captured wording");
    draft.body = fallback;
    require(!handled(legacy), "Delivery used the current description instead of captured wording");
    draft.claims.clear();
    require(handled(legacy), "Delivery lost the saved English fallback for an older draft");

    draft.body = wording;
    draft.claims = {{assignment.id, wording}};
    assignment.links.push_back(Test::companyPublic);
    require(!handled(exact), "Delivery returned a link from an ambiguous assignment");
    assignment.links = {Test::companyInternal};
    assignment.contact = "elsewhere@survey.net";
    require(!handled(exact), "Delivery accepted a claim for another contact");
}

void campaignContact(const ContentSet &selected, const ContentSet &skipScope, const ContentSet &widenScope,
                     const SessionState &seed, const fs::path &home) {
    constexpr auto contact = "dispatch@survey.net";
    auto input = seed;
    input.generation = 0;
    input.companyWorld->companies.front().mailbox = contact;
    input.setCampaignProgramVersion("revelation", 0.1f);
    input.progress = SessionProgress{};
    input.campaignState.set(baseCampaignOwner, campaignSiteVisitedKey, 1);
    input.bootComplete = true;
    fs::create_directory(home);
    auto checkpoint = input.profile;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Cannot create the campaign contact checkpoint");
    const SessionStorage storage(home);
    storage.save(input, selected);
    auto opening = prepareSession(storage, selected, input.profile, {});
    GameSession game;
    game.publish(opening, selected);
    const auto send = [&](std::string_view body) {
        auto queued = game.prepareMailSend({contact, "Survey", std::string(body), {}}, "en");
        require(queued.outcome() == MailAdmission::Queued, "The custom campaign contact could not receive mail");
        game.commitMailSend(queued);
    };
    const auto update = [&] {
        auto &world = *game.state();
        world.worldNextUpdate = world.date - 1;
        const auto before = world;
        auto candidate = game.prepareWorldUpdate();
        require(world.sameWorld(before), "Campaign contact published before acceptance");
        game.commitSecurity(candidate);
    };
    auto &world = *game.state();
    const auto before = world;
    send("Ordinary request");
    update();
    require(world.mail->pending.empty() && world.missions == before.missions &&
                world.worldSchedule == before.worldSchedule && world.randomSeed == before.randomSeed &&
                world.campaignState == before.campaignState,
            "A campaign reply that passed to ordinary mail leaked its prepared effects");

    send("Request a survey");
    update();
    require(world.mail->pending.empty() && world.missions.size() == before.missions.size() + 1 &&
                world.missions.back().specialMission == 17 && world.missions.back().payment == 271 &&
                world.missions.back().contact == contact && world.worldSchedule->pendingPlots.size() == 1 &&
                world.worldSchedule->pendingPlots.front().date == world.date + 600 &&
                world.worldSchedule->pendingPlots.front().act == 30,
            "The selected campaign rule could not issue and schedule its first objective from mail");
    game.save(storage, selected);
    auto reopened = prepareSession(storage, selected, input.profile, {});
    require(reopened.state()->sameWorld(world), "The initial assignment or its follow-up changed on reload");
    game.publish(reopened, selected);

    auto &resumed = *game.state();
    const auto assigned = resumed;
    const auto request = SessionDraft{contact, "Survey", "Withdraw the duplicate survey", {}};
    auto duplicate = assigned;
    require(!runPlotReply(selected, duplicate, contact, request).handled && duplicate.sameWorld(assigned),
            "The selected pack withdrew a pending objective");
    duplicate.progress->completedObjectives.insert(17);
    require(runPlotReply(selected, duplicate, contact, request).handled && duplicate.missions == before.missions &&
                duplicate.account == assigned.account && duplicate.progress->completedObjectives.contains(17),
            "The selected pack could not withdraw a completed assignment independently of settlement");
    send("Unverified survey");
    update();
    require(resumed.mail->pending.empty() && resumed.missions == assigned.missions &&
                resumed.account.balance == assigned.account.balance,
            "A report that failed the pack's success condition settled the assignment");
    send("Verified survey: Survey the relay");
    const auto submission = resumed;
    const auto skipped = SessionMail(skipScope).prepare(resumed);
    require(skipped.state.mail->pending.empty() && skipped.state.missions == submission.missions &&
                skipped.state.account == submission.account && skipped.state.campaignState == submission.campaignState,
            "A skipped objective changed the campaign assignment or its reward");
    rejects([&] { (void)SessionMail(widenScope).prepare(resumed); });
    require(resumed.sameWorld(submission), "An out-of-scope objective changed the saved submission");
    update();
    require(resumed.mail->pending.empty() && resumed.missions == before.missions &&
                resumed.account.balance == assigned.account.balance + 413 &&
                (resumed.progress->legacySpecialMask() & (1 << 17)) != 0 &&
                resumed.campaignState.get("org.example.flow", "site-visited") == -4 &&
                resumed.campaignState.get(baseCampaignOwner, campaignSiteVisitedKey) == 1,
            "A verified report did not settle with the reward chosen by the pack");
    auto repeat = resumed;
    const auto apply = [&](std::string body) {
        return runPlotReply(selected, repeat, contact, {contact, "Survey", std::move(body), {}}).handled;
    };
    require(apply("Request two more surveys") && repeat.missions.size() == resumed.missions.size() + 2 &&
                repeat.missions.back().payment == 41,
            "The replacement contact could not repeat its completed objective");
    require(apply("Complete one more survey") && repeat.account.balance == resumed.account.balance + 31 &&
                repeat.missions.size() == resumed.missions.size() + 1 && repeat.missions.back().payment == 41,
            "The replacement contact did not pay the earliest assignment");
    require(apply("Complete one more survey") && repeat.account.balance == resumed.account.balance + 72 &&
                repeat.missions == resumed.missions && repeat.progress == resumed.progress && !apply("Complete one more survey"),
            "The replacement contact did not pay both distinct assignments exactly once");

    resumed.uplinkRating = 6;
    resumed.mail->uplinkScore = 89;
    const auto settled = resumed;
    send("Deliver the survey records");
    update();
    require(resumed.mail->pending.empty() && resumed.missions == settled.missions &&
                resumed.account.balance == settled.account.balance + 71 &&
                resumed.mail->uplinkScore == settled.mail->uplinkScore + 3 &&
                resumed.mail->neuromancerScore == settled.mail->neuromancerScore + 5 &&
                resumed.progress->completedObjectives.contains(18) && resumed.messages.size() >= settled.messages.size() + 4 &&
                resumed.messages[settled.messages.size()].subject.key == "org.example.flow:objective" &&
                resumed.messages[settled.messages.size() + 1].subject.key == "org.example.flow:receipt" &&
                resumed.messages[settled.messages.size() + 1].body.arguments ==
                    MessageArguments{{"player", resumed.profile.registration.name}, {"units", std::int64_t(37)}} &&
                resumed.messages[settled.messages.size() + 2].body.key == "org.example.flow:delivery-summary" &&
                resumed.messages[settled.messages.size() + 2].body.arguments == MessageArguments{
                    {"coverage_kind", std::string("partial")}, {"coverage", std::int64_t(61)},
                    {"reader", std::string("alternate")}, {"payment", std::int64_t(71)}} &&
                resumed.messages[settled.messages.size() + 3].subject.key == "hacker-elite:mail.uplink.subject",
            "The selected campaign credit, scores or objective were discarded on ordinary mail fallthrough");
    const auto completed = resumed;
    send("Hold this request");
    const auto held = resumed.mail->pending;
    update();
    require(resumed.mail->pending == held && resumed.missions == completed.missions &&
                resumed.worldSchedule == completed.worldSchedule && resumed.randomSeed == completed.randomSeed &&
                resumed.campaignState == completed.campaignState,
            "A deferred reply consumed its submission or published prepared effects");
    game.save(storage, selected);
    const auto saved = prepareSession(storage, selected, input.profile, {});
    require(saved.state()->sameWorld(resumed), "The settled objective, follow-up or deferred mail changed on reload");
}
void contributedMissionPayment(const ContentSet &content, const SessionState &seed, bool lateFailure) {
    auto state = seed;
    state.bootComplete = true;
    state = prepareMissionContributions(content, state);
    std::vector<std::uint32_t> ids;
    for (const auto &offer : state.missionBoard->offers)
        if (offer.mission.definition) ids.push_back(offer.mission.id);
    require(ids.size() == (lateFailure ? 2 : 1), "Missing contributed payment fixture");
    for (const auto id : ids) assignMissionOffer(content, state, id, std::nullopt, {});
    std::vector<MissionClaim> claims;
    for (const auto id : ids) claims.push_back({id, "Same caption"});
    const auto send = [&](SessionMail &mail, const SessionState &world, const char *file,
                          const std::vector<MissionClaim> &selectedClaims) {
        SessionDraft draft{"internal@Uplink.net", "Report", "Attached", FileData{file, 1, 2}, selectedClaims};
        auto queued = mail.prepareSend(world, std::move(draft), "en");
        require(queued.outcome == MailAdmission::Queued, "Authored mission reply did not reach the mailbox");
        return std::move(queued.state);
    };

    SessionMail mail(content);
    if (lateFailure) {
        // The recipient scan advances after removing a completed assignment.
        const auto first = std::ranges::find(state.missions, ids.front(), &SessionMission::id);
        require(first != state.missions.begin(), "Expected a native assignment before the authored cases");
        std::rotate(first - 1, first, first + 1);
        const auto queued = send(mail, state, "paid-relay.dat", claims);
        const auto saved = encodeSessionRecord(queued, content);
        bool rejected = false;
        try { (void)mail.prepare(queued); }
        catch (const ScriptError &error) {
            rejected = error.reason == ScriptFailure::Instructions;
        }
        require(rejected && !mail.active() && encodeSessionRecord(queued, content) == saved,
                "Late mission error published payment, notices, RNG or a consumed reply");
        return;
    }

    const auto unrelated = mail.prepare(send(mail, state, "paid-relay.dat", {}));
    require(unrelated.completed == 0 && unrelated.state.missions == state.missions &&
                unrelated.state.account.balance == state.account.balance,
            "An attachment without a selected mission earned payment");
    const auto refused = mail.prepare(send(mail, state, "other.dat", claims));
    require(refused.completed == 0 && refused.state.missions == state.missions &&
                refused.state.account.balance == state.account.balance &&
                refused.state.messages.size() == state.messages.size() + 1,
            "An incomplete contribution settled or omitted feedback");
    const auto paid = mail.prepare(send(mail, refused.state, "paid-relay.dat", claims));
    require(paid.completed == 1 && paid.state.missions == seed.missions &&
                paid.state.account.balance == state.account.balance + 71 &&
                paid.state.messages.size() == refused.state.messages.size() + 1,
            "Authored completion did not publish one reward and confirmation");
    const auto restored = decodeSessionRecord(encodeSessionRecord(paid.state, content), state.profile, content);
    SessionMail reopened(content);
    const auto retry = reopened.prepare(send(reopened, restored, "paid-relay.dat", claims));
    require(retry.completed == 0 && retry.state.account.balance == restored.account.balance &&
                retry.state.missions == restored.missions,
            "A repeated authored claim paid again after reopening");
}

void contributedReportProgress(const ContentSet &content, const SessionState &seed, bool lateFailure) {
    auto state = seed;
    state.bootComplete = true;
    state = prepareMissionContributions(content, state);
    auto &board = *state.missionBoard;
    const auto first = board.offers.front().mission.id;
    if (!lateFailure) {
        auto copy = board.offers.front();
        copy.mission.id = static_cast<std::uint32_t>(board.nextMissionId++);
        board.offers.push_back(std::move(copy));
    }
    const auto second = board.offers.back().mission.id;
    for (const auto id : {first, second}) assignMissionOffer(content, state, id, std::nullopt, {});

    const auto send = [&](SessionMail &mail, const SessionState &world, const char *file) {
        SessionDraft draft{"internal@Uplink.net", "Report", "Attached", FileData{file, 1, 2},
                           {{first, "Authored report"}}};
        if (lateFailure) draft.claims.push_back({second, "Related report"});
        return mail.prepareSend(world, std::move(draft), "en").state;
    };
    SessionMail mail(content);
    if (lateFailure) {
        const auto queued = send(mail, state, "two-reports.dat");
        const auto saved = encodeSessionRecord(queued, content);
        bool rejected = false;
        try { (void)mail.prepare(queued); }
        catch (const ScriptError &error) { rejected = error.reason == ScriptFailure::Instructions; }
        require(rejected && encodeSessionRecord(queued, content) == saved,
                "A failed second evaluator published the first assignment's progress");
        return;
    }
    const auto incomplete = mail.prepare(send(mail, state, "two-reports.dat"));
    require(incomplete.completed == 0 && incomplete.state.account.balance == state.account.balance &&
                incomplete.state.missions[incomplete.state.missions.size() - 2].ruleState == 1 &&
                !incomplete.state.missions.back().ruleState,
            "The first report earned payment or changed another instance");
    const auto resumed = decodeSessionRecord(encodeSessionRecord(incomplete.state, content), state.profile, content);
    SessionMail reopened(content);
    const auto wrong = reopened.prepare(send(reopened, resumed, "wrong.dat"));
    require(wrong.completed == 0 && wrong.state.missions == resumed.missions &&
                wrong.state.account.balance == state.account.balance,
            "The wrong file advanced the saved counter");
    const auto paid = reopened.prepare(send(reopened, wrong.state, "two-reports.dat"));
    require(paid.completed == 1 && paid.state.account.balance == state.account.balance + 71 &&
                paid.state.missions.back().id == second && !paid.state.missions.back().ruleState,
            "The second valid report did not settle only the restored assignment");
}

void campaignMailFallback(const ContentSet &content, SessionState input, const auto &select) {
    constexpr auto arc = "internal@ARC.net";
    constexpr auto arunmor = "internal@Arunmor.net";
    struct Case {
        const char *recipient;
        std::optional<PlotScene> phase;
        bool settles;
        int faction = 0;
    };
    constexpr std::array cases{
        Case{arc, PlotScene{1, 1}, true},
        Case{arc, PlotScene{1, 8}, true},
        Case{arc, PlotScene{2, 2}, false},
        Case{arc, PlotScene{2, 3}, false},
        Case{arc, PlotScene{2, 4}, true},
        Case{arc, PlotScene{3, 2}, true},
        Case{arc, PlotScene{4, 1}, false},
        Case{arc, PlotScene{4, 1}, false, -1},
        Case{arc, PlotScene{5, 1}, true},
        Case{arc, PlotScene{6, 1}, true},
        Case{arc, std::nullopt, false},
        Case{arunmor, PlotScene{1, 1}, true},
        Case{arunmor, PlotScene{2, 3}, true},
        Case{arunmor, PlotScene{2, 4}, true},
        Case{arunmor, PlotScene{3, 2}, false},
        Case{arunmor, PlotScene{4, 1}, false},
        Case{arunmor, PlotScene{4, 1}, false, 1},
        Case{arunmor, PlotScene{5, 1}, true},
        Case{arunmor, PlotScene{5, 2}, true},
        Case{arunmor, PlotScene{6, 1}, true},
    };
    input.setCampaignProgramVersion("revelation", 1.0f);
    input = prepareWorldSchedule(content, input, false);
    Test::useCompanyMission(input);
    auto &target = *std::ranges::find(input.companyWorld->computers, Test::companyInternal, &SessionComputer::address);
    target.name = "Arunmor Internal Services Machine";
    target.revelationVersion = 0.0f;
    auto &source = *std::ranges::find(input.hosts, Test::companyInternal, &SessionHost::address)->files;
    require(source.erase(source.entries().front()->id), "Cannot prepare the campaign mailbox deletion claim");
    SessionMail mail(content);
    for (const auto &[recipient, phase, settles, faction] : cases) {
        auto world = input;
        world.plotPhase = phase;
        world.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        world.companyWorld->companies.front().mailbox = recipient;
        auto &mission = world.missions.front();
        mission.type = 2;
        mission.contact = recipient;
        mission.details.arguments["contact"] = mission.contact;
        const auto description = formatSessionText(content, "en", mission.description);
        const auto send = [&](const SessionState &state, std::string body) {
            auto queued = mail.prepareSend(state, {recipient, "Contract update", std::move(body), {}}, "en");
            require(queued.outcome == MailAdmission::Queued, "Campaign address could not receive an ordinary claim");
            return std::move(queued.state);
        };
        auto queued = send(world, description);
        queued = send(queued, "A separate message");
        auto restored = decodeSessionRecord(encodeSessionRecord(queued, content), world.profile, content);
        selectPlotSceneDispatch(content, *restored.worldSchedule);
        require(restored.sameWorld(queued), "Reopening changed the campaign mailbox order");
        const auto delivered = mail.prepare(restored);
        const auto &after = delivered.state;
        const auto &pending = restored.mail->pending;
        require(after.mail->pending == (phase ? std::vector{pending.back()} : pending),
                "Campaign recipient processed the wrong inbox head");
        require(delivered.completed == unsigned(settles) && after.missions.size() == world.missions.size() - settles &&
                    after.account.balance == world.account.balance + (settles ? mission.payment : 0),
                "Campaign contact applied the wrong ordinary settlement");
        if (!settles) {
            require(after.missions == world.missions && after.messages == world.messages,
                    "Campaign contact changed the assignment or sent a reply without settling the claim");
        }
        require(after.plotPhase == phase && after.campaignState == world.campaignState &&
                    after.worldSchedule == restored.worldSchedule && after.randomSeed == world.randomSeed,
                "Ordinary fallthrough changed the campaign or used a draw");
        if (std::string_view(recipient) == arc && phase == PlotScene{1, 1}) {
            const auto before = encodeSessionRecord(restored, content);
            for (const auto *name : {"report-incomplete", "report-failure"}) {
                const auto failedFlow = select(name);
                SessionMail rejected(failedFlow);
                rejects([&] { (void)rejected.prepare(restored); });
                require(encodeSessionRecord(restored, content) == before,
                        "A failed campaign report flow changed accepted mail or settlement");
            }
        }
        if (std::string_view(recipient) == arc && phase == PlotScene{2, 2}) {
            const auto ordinary = select("route-ordinary");
            const auto settled = SessionMail(ordinary).prepare(restored);
            require(settled.completed == 1 && settled.state.account.balance == world.account.balance + mission.payment &&
                        settled.state.mail->pending == std::vector{pending.back()} && settled.state.missions.empty() &&
                        settled.state.campaignState == world.campaignState && settled.state.worldSchedule == restored.worldSchedule,
                    "Replacement routing did not settle only the ordinary claim");
            for (const auto *name : {"route-retain", "legacy-contact", "report-hold"}) {
                const auto retained = select(name);
                require(SessionMail(retained).prepare(restored).state.sameWorld(restored),
                        "Retained campaign report changed the saved candidate");
            }
            const auto legacyPass = select("legacy-contact-pass");
            const auto passed = SessionMail(legacyPass).prepare(restored);
            require(passed.completed == settled.completed && passed.state.sameWorld(settled.state),
                    "Legacy scope replacement did not pass the same captured head to ordinary settlement");
            const auto failing = select("route-failure");
            const auto before = encodeSessionRecord(restored, content);
            SessionMail rejected(failing);
            rejects([&] { (void)rejected.prepare(restored); });
            require(encodeSessionRecord(restored, content) == before, "Failed campaign routing changed the saved report");
        }
    }
}
void arunmorRevelationSubmissions(const ContentSet &content, SessionState input) {
    constexpr auto contact = "internal@Arunmor.net";
    input.plotPhase = PlotScene{3, 2};
    input.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
    input.companyWorld->companies.front().mailbox = contact;
    input.setCampaignProgramVersion("revelation", 1.0f);
    input.setCampaignProgramVersion("faith", 0.5f);
    input = prepareWorldSchedule(content, input, false);
    auto arc = input;
    input.worldSchedule->insertPlotScene(input.date + 86400, {3, 3});
    arc.plotPhase = PlotScene{3, 3};
    arc.campaignState.set(baseCampaignOwner, campaignFactionKey, -1);
    arc.worldSchedule->insertPlotScene(arc.date + 86400, {3, 4});
    const FileData newer{"Revelation", 2, 3, 0, 0, std::nextafter(0.5f, 1.0f), 10};
    SessionMail mail(content);
    const auto reopen = [&](const SessionState &state) {
        auto saved = decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content);
        selectPlotSceneDispatch(content, *saved.worldSchedule);
        require(saved.sameWorld(state), "Reopening changed Arunmor's saved submission");
        return saved;
    };
    const auto deliver = [&](const SessionState &before, std::optional<FileData> attachment) {
        const auto queued = mail.prepareSend(before, {contact, "Program transfer", "For the Faith project.", attachment}, "en");
        require(queued.outcome == MailAdmission::Queued && queued.state.account == before.account &&
                    queued.state.messages == before.messages && queued.state.mail->pending.back().draft.attachment == attachment,
                "Sending Revelation published its purchase or lost the attachment");
        auto result = mail.prepare(reopen(queued.state));
        require(result.completed == 0 && result.state.mail->pending.empty(),
                "Act 3 receipt did not consume the saved submission");
        require(result.state.plotPhase == before.plotPhase && result.state.campaignState == before.campaignState &&
                    result.state.campaignProgramVersion("revelation") == before.campaignProgramVersion("revelation") &&
                    result.state.missions == before.missions && result.state.progress == before.progress &&
                    result.state.worldSchedule == before.worldSchedule && result.state.randomSeed == before.randomSeed,
                "Act 3 submission changed unrelated campaign state");
        return std::move(result.state);
    };
    const auto checkNotice = [](const SessionState &before, const SessionState &after, std::string_view body) {
        require(after.messages.size() > before.messages.size() &&
                    std::ranges::count_if(std::span(after.messages).subspan(before.messages.size()), [&](const auto &message) {
                        return message.sender == "Arunmor" &&
                            message.subject.key == "hacker-elite:plot.revelation-submission.subject" &&
                            message.body.key == body;
                    }) == 1, "Arunmor did not send the expected submission notice");
    };
    const auto checkPurchase = [&](const SessionState &before, const SessionState &after) {
        require(after.campaignProgramVersion("faith") == newer.version &&
                    after.account.balance == before.account.balance + 25000 && after.account.logs != before.account.logs &&
                    after.mail->uplinkScore == before.mail->uplinkScore + 10 &&
                    after.mail->neuromancerScore == before.mail->neuromancerScore + 10,
                "Arunmor did not buy a newer program at its exact binary32 version");
        checkNotice(before, after, "hacker-elite:plot.revelation-submission.purchased");
    };
    const auto paid = deliver(input, newer);
    checkPurchase(input, paid);
    checkPurchase(arc, deliver(arc, newer));

    auto otherFaction = input;
    otherFaction.campaignState.set(baseCampaignOwner, campaignFactionKey, 2);
    checkPurchase(otherFaction, deliver(otherFaction, newer));

    const auto noPurchase = [](const SessionState &before, const SessionState &after) {
        require(after.account == before.account && after.campaignPrograms == before.campaignPrograms &&
                    before.mail->uplinkScore == after.mail->uplinkScore &&
                    before.mail->neuromancerScore == after.mail->neuromancerScore,
                "Arunmor credited a declined submission");
    };
    const SessionDraft submission{contact, "Program transfer", "For the Faith project.", newer};
    const auto first = mail.prepareSend(input, submission, "en");
    require(first.outcome == MailAdmission::Queued, "Cannot queue the first Revelation submission");
    const auto second = mail.prepareSend(first.state, submission, "en");
    require(second.outcome == MailAdmission::Queued && second.state.mail->pending.size() == 2,
            "Cannot queue two Revelation submissions to one inbox");

    const auto firstDispatch = mail.prepare(reopen(second.state));
    checkPurchase(input, firstDispatch.state);
    require(firstDispatch.state.mail->pending == std::vector{second.state.mail->pending.back()} &&
                firstDispatch.state.worldSchedule == input.worldSchedule,
            "The purchase changed the next submission or campaign schedule");

    const auto secondDispatch = mail.prepare(reopen(firstDispatch.state));
    noPurchase(firstDispatch.state, secondDispatch.state);
    checkNotice(firstDispatch.state, secondDispatch.state, "hacker-elite:plot.revelation-submission.already-known");
    require(secondDispatch.state.mail->pending.empty() && secondDispatch.state.worldSchedule == input.worldSchedule,
            "The refusal left a queued submission or changed the campaign schedule");

    auto older = newer;
    older.version = 0.25f;
    for (const auto &program : {newer, older}) {
        const auto declined = deliver(paid, program);
        noPurchase(paid, declined);
        checkNotice(paid, declined, "hacker-elite:plot.revelation-submission.already-known");
    }
    auto allied = input;
    allied.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);
    const auto declined = deliver(allied, newer);
    noPurchase(allied, declined);
    checkNotice(allied, declined, "hacker-elite:plot.revelation-submission.already-known");

    auto wrongType = newer;
    wrongType.type = 1;
    auto wrongTitle = newer;
    wrongTitle.title = "revelation";
    for (const auto &attachment : {std::optional<FileData>{}, std::optional(wrongType), std::optional(wrongTitle)}) {
        const auto ignored = deliver(input, attachment);
        noPurchase(input, ignored);
        require(ignored.messages == input.messages, "Arunmor replied to a malformed submission");
    }
    auto unknownAlignment = input;
    unknownAlignment.campaignState = CampaignState{};
    const auto noAlignment = deliver(unknownAlignment, newer);
    noPurchase(unknownAlignment, noAlignment);
    require(noAlignment.messages == unknownAlignment.messages, "Arunmor inferred a missing faction");
    input.campaignPrograms->erase("faith");
    const auto noFaith = deliver(input, newer);
    noPurchase(input, noFaith);
    require(noFaith.messages == input.messages, "Arunmor inferred a missing Faith version");
}

void arunmorPurchaseWithOrdinaryClaim(const ContentSet &content, SessionState input) {
    constexpr auto contact = "internal@Arunmor.net";
    const FileData newer{"Revelation", 2, 3, 0, 0, 1.0f, 10};
    const FileData older{"Revelation", 2, 3, 2, 1, 0.25f, 10};
    input.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
    input.setCampaignProgramVersion("revelation", 1.0f);
    input.setCampaignProgramVersion("faith", 0.5f);
    input.progress = SessionProgress{};
    input.companyWorld->companies.front().mailbox = contact;
    input = prepareWorldSchedule(content, input, false);
    Test::useCompanyMission(input);
    auto &source = *std::ranges::find(input.hosts, Test::companyInternal, &SessionHost::address)->files;
    require(source.erase(source.entries().front()->id), "Cannot stage Arunmor's ordinary deletion claim");
    input.missions.front().type = 2;
    const auto &mission = input.missions.front();
    const auto claim = formatSessionText(content, "en", mission.description);
    struct SubmissionCase {
        PlotScene phase;
        const FileData &program;
        bool purchased;
    };
    const SubmissionCase cases[]{
        {{2, 3}, newer, true}, {{3, 2}, newer, true},
        {{2, 3}, older, true}, {{3, 2}, older, false},
    };

    SessionMail mail(content);
    for (const auto &[phase, program, purchased] : cases) {
        auto before = input;
        before.plotPhase = phase;
        const SessionDraft submission{contact, "Contract update", claim, program};
        const auto queued = mail.prepareSend(before, submission, "en");
        require(queued.outcome == MailAdmission::Queued, "Cannot submit the program and deletion claim together");
        auto saved = decodeSessionRecord(encodeSessionRecord(queued.state, content), before.profile, content);
        selectPlotSceneDispatch(content, *saved.worldSchedule);
        require(saved.sameWorld(queued.state), "Reopening changed the mixed Arunmor submission");

        const auto result = mail.prepare(saved);
        const auto &after = result.state;
        const auto expectedFaith = purchased ? std::optional{program.version} : before.campaignProgramVersion("faith");
        require(after.mail->pending.empty() && after.campaignProgramVersion("faith") == expectedFaith &&
                    after.messages.size() > before.messages.size(),
                "Arunmor did not finish processing the mixed submission");
        const auto replies = std::span(after.messages).subspan(before.messages.size());
        if (phase.act == 2) {
            require(after.plotPhase == PlotScene{2, 4} && after.progress->completedObjectives.contains(0),
                    "The Act 2 purchase lost its campaign outcome");
            require(result.completed == 1 && after.missions.empty(),
                    "The Act 2 purchase did not settle the ordinary claim");
            require(after.account.balance == before.account.balance + 15000 + mission.payment,
                    "The Act 2 purchase or ordinary claim paid the wrong amount");
            const auto subject = [](const SessionMessage &message) -> const std::string & { return message.subject.key; };
            const auto purchase = std::ranges::find(replies, "hacker-elite:plot.maiden-flight.arunmor-accepted", subject);
            const auto ordinary = std::ranges::find(replies, "hacker-elite:mail.completed.subject", subject);
            require(ordinary != replies.end() && purchase < ordinary,
                    "The Act 2 acknowledgement must precede the ordinary reply");
        } else {
            const auto notice = purchased ? "hacker-elite:plot.revelation-submission.purchased"
                                          : "hacker-elite:plot.revelation-submission.already-known";
            require(result.completed == 0 && after.missions == before.missions &&
                        after.account.balance == before.account.balance + (purchased ? 25000 : 0) &&
                        after.mail->uplinkScore == before.mail->uplinkScore + (purchased ? 10 : 0) &&
                        after.mail->neuromancerScore == before.mail->neuromancerScore + (purchased ? 10 : 0) &&
                        after.plotPhase == phase &&
                        after.progress == before.progress && after.worldSchedule == before.worldSchedule &&
                        after.randomSeed == before.randomSeed &&
                        std::ranges::any_of(replies, [&](const SessionMessage &message) {
                            return message.body.key == notice;
                        }),
                    "The Act 3 reply lost its purchase/refusal or settled the ordinary claim");
        }
    }
}

void unassignedArcReplyAfterReload(const ContentSet &content, SessionState world) {
    constexpr auto contact = "internal@ARC.net";
    const MailboxActor mailbox{"Fixture Company"};
    const SessionDraft report{contact, "Progress report", "Here is my report.", {}};
    world.plotPhase = PlotScene{2, 3};
    world.progress = SessionProgress{};
    world.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
    world.setCampaignProgramVersion("revelation", 0.5f);
    world.setCampaignProgramVersion("faith", 0.5f);
    world.companyWorld->companies.front().mailbox = contact;
    const auto target = [](SessionState &state) -> SessionComputer & {
        const auto found = std::ranges::find(state.companyWorld->computers, Test::companyInternal, &SessionComputer::address);
        require(found != state.companyWorld->computers.end(), "Missing ARC reply fixture target");
        return *found;
    };
    target(world).name = "Arunmor Internal Services Machine";
    target(world).running = false;
    target(world).revelationVersion = 0.0f;
    world = prepareWorldSchedule(content, world, false);
    world.worldSchedule->insertPlotScene(world.date + 60, {2, 2});
    require(std::ranges::none_of(world.missions, [](const auto &mission) { return mission.specialMission == 5; }),
            "Unassigned reply fixture contains the campaign assignment");

    const auto reopen = [&](const SessionState &state) {
        auto saved = decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content);
        selectPlotSceneDispatch(content, *saved.worldSchedule);
        require(saved.sameWorld(state), "Reopen changed the queued ARC replies or campaign state");
        return saved;
    };
    SessionMail mail(content);
    for (unsigned i = 0; i < 3; ++i) {
        if (i == 1) {
            constexpr auto sender = "internal@Arunmor.net";
            world = mail.prepareNotice(world, mailbox, {sender, authoredMailText(sender),
                authoredMailText(report.subject), authoredMailText(report.body)});
        }
        const auto sent = mail.prepareSend(world, report, "en");
        require(sent.outcome == MailAdmission::Queued, "Could not queue the ARC reply");
        world = sent.state;
    }
    const auto verifySilentHead = [&](const SessionState &saved) {
        auto expected = saved;
        expected.mail->pending.erase(expected.mail->pending.begin());
        auto result = mail.prepare(saved);
        require(result.completed == 0 && result.state.sameWorld(expected), "An ineligible ARC reply changed the world");
        return std::move(result.state);
    };
    world = verifySilentHead(reopen(world));
    target(world).revelationVersion = 1.0f;
    target(world).revelationDate = world.date;
    world.plotInfections = std::vector{target(world).address};
    world = reopen(world);
    auto expected = world;
    (*expected.findIncomingMail(mailbox))->messages.clear();
    const auto nonPlayer = mail.prepare(world);
    require(nonPlayer.completed == 0 && nonPlayer.state.sameWorld(expected),
            "A non-Player report advanced the campaign or consumed the next report");
    world = reopen(nonPlayer.state);

    SessionRandom random(world.randomSeed);
    auto schedule = *world.worldSchedule;
    const auto hours = static_cast<std::uint32_t>(6.0 * random.draw(0, INT32_MAX) / 0x1p31);
    schedule.insertPlotScene(world.date + 3600 * (2 + hours), {3, 1});
    const auto result = mail.prepare(world);
    const auto &after = result.state;
    require(result.completed == 0 && after.account == world.account && after.missions == world.missions &&
                after.progress == world.progress && after.mail->uplinkScore == world.mail->uplinkScore &&
                after.mail->neuromancerScore == world.mail->neuromancerScore,
            "ARC awarded a campaign assignment that was absent");
    require(after.plotPhase == PlotScene{2, 4} && after.campaignState.get(baseCampaignOwner, campaignFactionKey) == -1 &&
                after.campaignProgramVersion("revelation") == 1.0f && after.campaignProgramVersion("faith") == 0.1f &&
                after.worldSchedule == schedule && after.randomSeed == random.state(),
            "Valid proof failed to advance the campaign without an assignment");
    require(after.messages.size() == world.messages.size() + 1 && after.messages.back().sender == contact &&
                after.messages.back().subject.key == "hacker-elite:plot.maiden-flight.arc-accepted" &&
                after.mail->pending == std::vector{world.mail->pending.back()},
            "The accepted ARC reply lost its acknowledgement or the later queued report");
    (void)reopen(verifySilentHead(reopen(after)));
}

void actFourClaimOrder(const ContentSet &content, SessionState input, const fs::path &root) {
    struct Case {
        const char *contact;
        int faction;
        std::array<const char *, 3> assignments;
        std::array<const char *, 2> resolved;
    };
    constexpr std::array cases{
        Case{"internal@Arunmor.net", 0, {"tracer", "leader", "infiltration"}, {"tracer-resolved", "leader-resolved"}},
        Case{"internal@ARC.net", -1, {"darwin", "jury", "shiny-hammer"}, {"darwin-resolved", "jury-resolved"}},
    };
    input.plotPhase = PlotScene{4, 9};
    input.setCampaignProgramVersion("revelation", 1.0f);
    input = prepareWorldSchedule(content, input, false);
    const MailboxActor mailbox{"Fixture Company"};
    constexpr auto subject = "Contract update";
    SessionMail mail(content);
    for (const auto &[contact, faction, assignments, resolved] : cases) {
        auto world = input;
        world.companyWorld->companies.front().mailbox = contact;
        world.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        for (const auto *key : resolved)
            world.campaignState.set(baseCampaignOwner, key, 1);
        const auto description = [&](std::size_t index) {
            return content.catalogs().lookup("en", std::string("hacker-elite:plot.") +
                assignments[index] + ".assignment").message.text;
        };
        auto last = description(2);
        if (faction == -1) {
            Test::useCompanyMission(world);
            auto &files = *std::ranges::find(world.hosts, Test::companyInternal, &SessionHost::address)->files;
            require(files.erase(files.entries().front()->id), "Cannot stage ARC's ordinary deletion claim");
            auto &mission = world.missions.front();
            mission.type = 2;
            last += "\n" + formatSessionText(content, "en", mission.description);
        }
        const auto home = root / (faction == -1 ? "arc" : "arunmor");
        fs::create_directories(home);
        world.generation = 0;
        auto checkpoint = world.profile;
        checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
        const OnboardingProfiles profiles(home);
        require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
                "Cannot create the Act 4 checkpoint");
        const SessionStorage storage(home);
        auto slot = storage.save(world, content).slot;
        world = *prepareSession(storage, content, world.profile, {}).state();
        const auto twoClaims = last + "\n" + description(1);
        const auto send = [&](std::string body) {
            auto queued = mail.prepareSend(world, {contact, subject, std::move(body), {}}, "en");
            require(queued.outcome == MailAdmission::Queued, "Cannot queue the Act 4 claims");
            world = std::move(queued.state);
        };
        send(twoClaims + "\n" + description(0));
        auto &inbox = **world.findIncomingMail(mailbox);
        inbox.messages.push_back({inbox.nextMessageId++, world.date, contact, authoredMailText("Agent"),
            authoredMailText("External contract update"), authoredMailText(last), {}, {}, "OTHER"});
        inbox.messages.push_back({inbox.nextMessageId++, world.date, contact, authoredMailText("Agent"),
            authoredMailText(subject), authoredMailText(twoClaims), {}, {}, "PLAYER"});
        send(last);
        const auto reopen = [&](SessionState state) {
            const auto publication = storage.save(state, content);
            require(publication.slot != slot, "Act 4 checkpoint did not alternate save slots");
            slot = publication.slot;
            auto saved = *prepareSession(storage, content, state.profile, {}).state();
            require(saved.generation == state.generation && saved.sameWorld(state),
                    "Reopening changed the order of the Act 4 replies");
            return saved;
        };
        auto saved = reopen(std::move(world));
        // Submit the first Player report, then consume the non-Player copy and saved Player head.
        for (const bool fromInbox : {false, true, true}) {
            auto expected = saved;
            if (fromInbox) {
                auto &messages = (**expected.findIncomingMail(mailbox)).messages;
                messages.erase(messages.begin());
            } else {
                expected.mail->pending.erase(expected.mail->pending.begin());
            }
            auto delivered = mail.prepare(saved);
            require(delivered.completed == 0 && delivered.state.sameWorld(expected),
                    "An Act 4 mailbox update consumed the wrong head or published an early effect");
            saved = reopen(delivered.state);
        }
        if (faction == -1) {
            auto unaligned = saved;
            unaligned.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
            auto expected = unaligned;
            expected.mail->pending.clear();
            const auto suppressed = mail.prepare(unaligned);
            require(suppressed.completed == 0 && suppressed.state.sameWorld(expected),
                    "Unaligned ARC mail evaluated the campaign objective or ordinary claim");

            unaligned.plotPhase = PlotScene{1, 8};
            const auto ordinary = mail.prepare(unaligned);
            require(ordinary.completed == 1 && ordinary.state.missions.empty() &&
                        ordinary.state.mail->pending.empty() &&
                        ordinary.state.account.balance == unaligned.account.balance + unaligned.missions.front().payment,
                    "The ordinary ARC claim did not pay outside Act 4");
        }
        const auto delivered = mail.prepare(saved);
        require(delivered.state.mail->pending.empty() && delivered.state.messages.size() == saved.messages.size() + 1 &&
                    delivered.state.messages.back().subject.key == "hacker-elite:plot.inquiry.unavailable",
                "The lower-priority claim alone did not reach its missing-site outcome");
        auto expected = saved;
        expected.mail->pending.clear();
        ++expected.mail->nextMessageId;
        expected.messages.push_back(delivered.state.messages.back());
        require(delivered.completed == 0 && delivered.state.sameWorld(expected),
                "The missing-site reply changed the world beyond the compatibility notice");
        const auto restored = reopen(delivered.state);
        const auto &notice = restored.messages.back();
        require(notice.sender == "Problems@UplinkCorporation.net" && notice.to == "PLAYER" && notice.date == saved.date,
                "Campaign diagnostic routing or delivery date changed");
        const auto reply = mail.prepareSend(restored, {notice.sender, "Compatibility question", "Can I resume the assignment?", {}}, "en");
        require(reply.outcome == MailAdmission::Bounced && reply.state.mail->pending.empty() &&
                    reply.state.missions == restored.missions,
                "A reply to the campaign compatibility notice entered the mission mailbox");
    }
}

void namedCampaignDelivery(const ContentSet &content, SessionState input) {
    struct Delivery {
        const char *company;
        const char *key;
        const char *fragment;
        const char *program;
        unsigned objective, bulletin;
        int faction, units, payment;
    };
    constexpr std::array cases{
        Delivery{"Arunmor", "infiltration", "REVELATION 1.dat", "faith", 3, 6, 1, 30, 30000},
        Delivery{"ARC", "darwin", "DARWIN 1.dat", "revelation", 6, 10, -1, 45, 15000},
    };
    constexpr auto address = "10.20.30.57";
    constexpr auto laterAddress = "10.20.30.58";
    input.plotPhase = PlotScene{4, 9};
    input.setCampaignProgramVersion("revelation", 1.5f);
    input.setCampaignProgramVersion("faith", 2.0f);
    input.progress.emplace();
    input = prepareWorldSchedule(content, input, false);
    SessionMail mail(content);

    const auto reopen = [&](const SessionState &state) {
        auto saved = decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content);
        selectPlotSceneDispatch(content, *saved.worldSchedule);
        require(saved.sameWorld(state), "Reopening changed the delivery banks or queued reports");
        return saved;
    };
    for (const auto &test : cases) {
        auto world = input;
        const auto contact = std::string("internal@") + test.company + ".net";
        const auto key = std::string("hacker-elite:plot.") + test.key;
        world.companyWorld->companies.front().mailbox = contact;
        world.campaignState.set(baseCampaignOwner, campaignFactionKey, test.faction);

        SessionComputer first{address, std::string(test.company) + " File Server",
                              world.companyWorld->companies.front().name, {2, 0, 1, {}}, 0, false, true, {}};
        auto later = first;
        later.address = laterAddress;
        later.layout = ComputerLayout::FileServer;
        later.running = true;
        world.companyWorld->computers.push_back(std::move(first));
        world.companyWorld->computers.push_back(std::move(later));
        auto firstHost = *world.findHost(Test::companyInternal);
        firstHost.address = address;
        firstHost.files.emplace(100);
        auto secondHost = firstHost;
        secondHost.address = laterAddress;
        require(secondHost.files->insert({test.fragment, 1, 90}).has_value(), "Cannot seed the later delivery bank");
        world.hosts.push_back(std::move(firstHost));
        world.hosts.push_back(std::move(secondHost));

        SessionMission mission;
        mission.id = world.missionBoard->nextMissionId++;
        mission.specialMission = test.objective;
        mission.difficulty = 10;
        mission.payment = test.payment;
        mission.employer = world.missions.front().employer;
        mission.description = {"hacker-elite:world.plot-reply", key + ".assignment", {}};
        mission.details = world.missions.front().details;
        mission.contact = contact;
        mission.details.arguments["contact"] = contact;
        world.missions.push_back(mission);
        const auto description = formatSessionText(content, "en", mission.description);
        const auto queueClaim = [&] {
            auto queued = mail.prepareSend(world, {contact, "Delivery report", description, {}}, "en");
            require(queued.outcome == MailAdmission::Queued, "Cannot queue the named delivery claim");
            world = reopen(queued.state);
        };
        queueClaim();
        auto retry = mail.prepare(world);
        require(retry.state.missions == world.missions && retry.state.account == world.account &&
                    retry.state.worldSchedule == world.worldSchedule && retry.state.randomSeed == world.randomSeed &&
                    retry.state.messages.size() == world.messages.size() + 1 &&
                    retry.state.messages.back().subject.key == key + ".retry",
                "The delivery claim looked past the first matching bank");
        world = std::move(retry.state);
        auto &bank = *std::ranges::find(world.hosts, address, &SessionHost::address)->files;
        require(bank.insert({test.fragment, 1, test.units}).has_value(), "Cannot seed the first delivery bank");
        queueClaim();

        SessionRandom random(world.randomSeed);
        auto queue = *world.worldSchedule;
        const auto hours = (std::uint64_t(random.draw(0, INT32_MAX)) * 6) >> 31;
        queue.insertPlotScene(world.date + 3600 * (2 + hours), {4, test.bulletin});
        auto paid = mail.prepare(world);
        const auto &after = paid.state;
        require(after.account.balance == world.account.balance + test.payment && after.missions == input.missions &&
                    after.progress->completedObjectives.contains(test.objective) &&
                    after.campaignProgramVersion(test.program) == *world.campaignProgramVersion(test.program) + 1.0f &&
                    after.randomSeed == random.state() && after.worldSchedule == queue,
                "The named delivery did not count the files at the offline first match");
        require(after.findHost(address)->files == world.findHost(address)->files &&
                    after.findHost(laterAddress)->files == world.findHost(laterAddress)->files,
                "Claiming a named delivery changed either file bank");
        (void)reopen(after);
    }
}

void leaderReplyAfterReload(const ContentSet &content, SessionState input) {
    constexpr auto contact = "internal@Arunmor.net";
    constexpr auto address = Test::companyInternal;
    input.companyWorld->companies.front().mailbox = contact;
    input.plotPhase = PlotScene{4, 2};
    input.progress.emplace();
    input.setCampaignProgramVersion("revelation", 1.0f);
    input.setCampaignProgramVersion("faith", 2.0f);
    input.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);
    input.uplinkRating = 6;
    input.mail->uplinkScore = 85;
    const auto site = [](SessionState &state) -> SessionComputer & {
        return *std::ranges::find(state.companyWorld->computers, Test::companyInternal, &SessionComputer::address);
    };
    site(input).name = "Arunmor Internal Services Machine";
    site(input).running = false;
    site(input).revelationVersion.reset();
    input = prepareWorldSchedule(content, input, false);

    const auto retained = input.missions;
    SessionMission mission;
    mission.id = input.missionBoard->nextMissionId++;
    mission.specialMission = 2;
    mission.difficulty = 10;
    mission.payment = 30000;
    mission.employer = retained.front().employer;
    mission.description = {"hacker-elite:world.plot-reply", "hacker-elite:plot.leader.assignment", {}};
    mission.details = retained.front().details;
    mission.contact = contact;
    mission.details.arguments["contact"] = mission.contact;
    input.missions.push_back(mission);
    const auto body = formatSessionText(content, "en", mission.description);
    SessionMail mail(content);
    for (const auto title : {"Unknown version report", "Offline infection report", "Repeated report"}) {
        auto queued = mail.prepareSend(input, {contact, title, body, {}}, "en");
        require(queued.outcome == MailAdmission::Queued, "Could not queue the Leader claim");
        input = std::move(queued.state);
    }
    const auto reopen = [&](const SessionState &state) {
        auto saved = decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content);
        selectPlotSceneDispatch(content, *saved.worldSchedule);
        require(saved.sameWorld(state), "Leader mail or proof changed on reopen");
        return saved;
    };
    input = reopen(input);
    auto unknown = mail.prepare(input);
    input.mail->pending.erase(input.mail->pending.begin());
    require(unknown.completed == 0 && unknown.state.sameWorld(input),
            "Unknown proof advanced the Leader assignment or consumed later mail");

    site(input).revelationVersion = 3.0f;
    input = reopen(input);
    SessionRandom random(input.randomSeed);
    const auto hours = (std::uint64_t(random.draw(0, INT32_MAX)) * 6) >> 31;
    const auto deadline = input.date + 3600 * (2 + hours);
    auto queue = *input.worldSchedule;
    queue.insertPlotScene(deadline, {4, 5});
    const auto paid = mail.prepare(input);
    const auto &state = paid.state;
    require(state.missions == retained && state.account.balance == input.account.balance + 30000 &&
                state.progress->completedObjectives.contains(2),
            "Positive proof at the offline site failed to settle the Leader assignment");
    require(state.mail->uplinkScore == input.mail->uplinkScore + 10 &&
                state.mail->neuromancerScore == input.mail->neuromancerScore + 10 &&
                state.campaignProgramVersion("faith") == 3.0f,
            "Leader settlement lost its rating effects or Faith upgrade");
    require(state.worldSchedule == queue && state.randomSeed == random.state(),
            "Leader settlement lost the one-draw bulletin deadline");
    require(state.findComputer(address) && *state.findComputer(address) == site(input),
            "Leader settlement changed the offline target");
    require(state.messages.size() == input.messages.size() + 2 &&
                state.messages[input.messages.size()].subject.key == "hacker-elite:mail.uplink.subject" &&
                state.messages.back().subject.key == "hacker-elite:plot.leader.confirmed" &&
                state.mail->pending.size() == 1 && state.mail->pending.front() == input.mail->pending.back(),
            "Leader settlement lost the notice order or the next queued claim");
    auto expected = reopen(state);
    const auto repeated = mail.prepare(expected);
    expected.mail->pending.clear();
    require(repeated.completed == 0 && repeated.state.sameWorld(expected),
            "A repeated Leader claim changed the saved award or deadline");
}

enum class ReplyEvidence { None, Tracer, Attachment };
void campaignReplies(const ContentSet &base, const ContentSet &selected, const ContentSet &failing,
                     const SessionState &seed, const fs::path &home, ReplyEvidence evidence = ReplyEvidence::None) {
    constexpr auto contact = "internal@Arunmor.net";
    const bool attachment = evidence == ReplyEvidence::Attachment;
    const FileData program{"Survey decoder", 2, 3, 0, 0, std::nextafter(2.25f, 3.0f), 4};
    const SessionActorReference mailbox = MailboxActor{"Fixture Company"};
    auto input = seed;
    input.generation = 0;
    input.companyWorld->companies.front().mailbox = contact;
    input.setCampaignProgramVersion("revelation", 0.1f);
    if (attachment) input.progress = SessionProgress{};
    auto &inbox = **input.findIncomingMail(mailbox);
    inbox.messages.push_back({inbox.nextMessageId++, input.date, contact, authoredMailText("Agent"),
        authoredMailText("Captured report"), authoredMailText("Captured {weather}"), {}, {}, "PLAYER"});
    fs::create_directory(home);
    auto checkpoint = input.profile;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Cannot create the plot-reply checkpoint");
    const SessionStorage storage(home);
    storage.save(input, base);

    auto opening = prepareSession(storage, selected, input.profile, {});
    GameSession sender;
    sender.publish(opening, selected);
    sender.state()->bootComplete = true;
    if (evidence == ReplyEvidence::Tracer) {
        auto absent = *sender.state();
        require(!runPlotReply(selected, absent, contact, {contact, {}, "Captured {weather}", {}}).handled &&
                    absent.sameWorld(*sender.state()),
                "A campaign reply treated an uncaptured tracer address as a match");
        require(runPlotProgram(base, *sender.state(), Test::companyInternal, {"RevelationTracer", 2, 1}, {}).ran &&
                    sender.state()->plotTracerAddress == Test::companyInternal,
                "Tracer failed to record a computer for the saved campaign reply");
    }
    const auto tracerAddress = sender.state()->plotTracerAddress;
    if (attachment) {
        auto document = program;
        document.type = 1;
        auto incorrect = sender.prepareMailSend({contact, "Queued report", "Queued {weather}", document}, "en");
        require(incorrect.outcome() == MailAdmission::Queued, "Cannot queue the non-executable report");
        sender.commitMailSend(incorrect);
    }
    auto queued = sender.prepareMailSend({contact, "Queued report", "Queued {weather}",
                                         attachment ? std::optional{program} : std::nullopt}, "en");
    require(queued.outcome() == MailAdmission::Queued, "Campaign recipient could not queue mail");
    sender.commitMailSend(queued);
    require(sender.state()->mail->pending.front().afterIncoming == inbox.messages.front().id,
            "Campaign submission lost its earlier saved inbox head");
    sender.save(storage, selected);
    const auto held = prepareSession(storage, base, input.profile, {});
    require(SessionMail(base).prepare(*held.state()).state.sameWorld(*held.state()),
            "Campaign reply without a provider was consumed or fell through to ordinary settlement");

    auto brokenOpening = prepareSession(storage, failing, input.profile, {});
    GameSession broken;
    broken.publish(brokenOpening, failing);
    broken.state()->worldNextUpdate = broken.state()->date - 1;
    const auto beforeFailure = *broken.state();
    rejects([&] { (void)broken.prepareWorldUpdate(); });
    require(broken.state()->sameWorld(beforeFailure), "A failed campaign reply published mail, grants, a scene or a faction");

    auto active = prepareSession(storage, selected, input.profile, {});
    GameSession running;
    running.publish(active, selected);
    auto &world = *running.state();
    world.worldNextUpdate = world.date - 1;
    const auto before = world;
    auto first = running.prepareWorldUpdate();
    require(world.sameWorld(before), "Campaign reply published before acceptance");
    running.commitSecurity(first);
    const SessionCode code{Test::companyInternal, userIdAccessCode("station", "report-pass")};
    require((*world.findIncomingMail(mailbox))->messages.empty() && world.mail->pending == before.mail->pending &&
                world.messages.size() == before.messages.size() + 1 && world.messages.back().codes == std::vector{code} &&
                world.links.front() == Test::companyInternal && std::ranges::find(world.codes, code) != world.codes.end() &&
                world.randomSeed == before.randomSeed &&
                world.plotTracerAddress == tracerAddress && !world.campaignState.get(baseCampaignOwner, campaignFactionKey),
            "Captured campaign reply lost its selected effects or bypassed recipient order");
    const auto scheduledDate = world.date + 10000;
    if (attachment) {
        const auto event = std::ranges::find_if(world.worldSchedule->events, isPlotSceneEvent);
        require(event != world.worldSchedule->events.end() && event->date == scheduledDate && event->plotScene() == PlotScene{2, 1},
                "Campaign reply did not queue a runnable follow-up");
        require(world.plotPhase == PlotScene{7, 3}, "Scheduling a successor replaced the current campaign phase");
    } else {
        const auto &pending = world.worldSchedule->pendingPlots;
        require(pending.size() == 1 && pending.front().date == scheduledDate &&
                    pending.front().act == 32 && pending.front().scene == 1,
                "Campaign reply did not retain the follow-up without a selected scene");
    }
    if (attachment)
        require(world.missions.size() == before.missions.size() + 1 && world.missions.back().specialMission == 27 &&
                    world.account == before.account && world.progress == before.progress && world.campaignProgramVersion("faith") == 0.25f,
                "An inbox head without an attachment settled the campaign assignment");
    else require(world.missions == before.missions, "Captured campaign reply changed its assignments");
    running.save(storage, selected);
    auto resumed = prepareSession(storage, selected, input.profile, {});
    running.publish(resumed, selected);
    auto &restored = *running.state();
    if (attachment) {
        require(restored.mail->pending.size() == 2 && restored.mail->pending.back().draft.attachment == program,
                "Reopening changed the captured program");
        restored.date = restored.worldNextUpdate + 1;
        auto incorrect = running.prepareWorldUpdate();
        running.commitSecurity(incorrect);
        require(restored.mail->pending.size() == 1 && restored.mail->pending.front().draft.attachment == program &&
                    restored.missions.back().specialMission == 27 && restored.account == before.account &&
                    restored.progress == before.progress &&
                    restored.campaignProgramVersion("faith") == 0.25f && !restored.campaignState.get(baseCampaignOwner, campaignFactionKey) && restored.plotPhase == PlotScene{7, 3} &&
                    formatSessionText(selected, "en", restored.messages.back().subject) == "Executable required",
                "A non-executable attachment settled the assignment or lost the next submission");
    }
    restored.date = restored.worldNextUpdate + 1;
    auto second = running.prepareWorldUpdate();
    running.commitSecurity(second);
    require(restored.mail->pending.empty(), "Saved campaign submission was not consumed");
    require(std::ranges::count(restored.messages, "Observatory", &SessionMessage::sender) ==
                std::ranges::count(before.messages, "Observatory", &SessionMessage::sender) + 2,
            "Saved campaign submission lost or repeated a notice");
    require(std::ranges::count(restored.codes, code) == 1, "Saved campaign submission lost or repeated a grant");
    require(restored.missions == before.missions, "Saved campaign submission left unexpected assignments");
    if (attachment)
        require(restored.account.balance == before.account.balance + 175 &&
                    restored.account.logs.size() == before.account.logs.size() + 1 &&
                    restored.progress->legacySpecialMask() == (1 << 27) && restored.campaignState.get(baseCampaignOwner, campaignFactionKey) == 1 &&
                    restored.plotPhase == PlotScene{7, 4} &&
                    restored.campaignProgramVersion("faith") == program.version && restored.campaignProgramVersion("revelation") == before.campaignProgramVersion("revelation") &&
                    restored.mail->uplinkScore == before.mail->uplinkScore + 3 &&
                    restored.mail->neuromancerScore == before.mail->neuromancerScore + 3,
                "The saved program did not settle the selected campaign objective");
    const auto publishedMessageCount = restored.messages.size();
    auto ordinary = running.prepareMailSend({restored.findPerson(7)->name, "Ordinary", "No claim", {}}, "en");
    running.commitMailSend(ordinary);
    restored.date = restored.worldNextUpdate + 1;
    auto fallthrough = running.prepareWorldUpdate();
    running.commitSecurity(fallthrough);
    require(restored.mail->pending.empty() && restored.messages.size() == publishedMessageCount,
            "A declined plot callback bypassed ordinary recipient handling");
    if (attachment) {
        const auto settled = restored;
        running.save(storage, selected);
        auto checkpoint = prepareSession(storage, selected, input.profile, {});
        require(checkpoint.state()->sameWorld(settled), "Reopening lost the accepted campaign version");
        running.publish(checkpoint, selected);
        auto duplicate = running.prepareMailSend({contact, "Queued report", "Queued {weather}", program}, "en");
        running.commitMailSend(duplicate);
        running.state()->worldNextUpdate = running.state()->date - 1;
        auto replay = running.prepareWorldUpdate();
        running.commitSecurity(replay);
        require(running.state()->mail->pending.empty() && running.state()->campaignProgramVersion("faith") == settled.campaignProgramVersion("faith") &&
                    running.state()->campaignState.get(baseCampaignOwner, campaignFactionKey) == 1 && running.state()->account == settled.account &&
                    running.state()->missions == settled.missions && running.state()->progress == settled.progress &&
                    formatSessionText(selected, "en", running.state()->messages.back().subject) == "Executable required",
                "An unchanged program version repeated campaign settlement after reopen");
        auto &world = *running.state();
        world.date = scheduledDate + 1;
        world.worldNextUpdate = scheduledDate;
        auto followUp = running.prepareWorldUpdate();
        running.commitSecurity(followUp);
        const FileData toolkit{"Survey Toolkit", 2, 1, 0, 0, 1.25f, 24};
        require(world.plotPhase == PlotScene{2, 1} &&
                    world.messages.back().sender == "Survey Dispatch" && world.messages.back().attachment == toolkit &&
                    std::ranges::any_of(world.gateway.files.entries(), [&](const auto &file) {
                        return file && file->data == toolkit;
                    }),
                "The follow-up scene lost its phase, saved faction or program delivery");
    }
}
void campaignSpecials(const ContentSet &selected, const ContentSet &failing,
                      const SessionState &seed, const fs::path &home) {
    constexpr auto contact = "internal@Arunmor.net";
    constexpr auto dropAddress = "10.20.30.58";
    auto input = seed;
    input.generation = 0;
    input.companyWorld->companies.front().mailbox = contact;
    input.setCampaignProgramVersion("revelation", 0.1f);
    input.progress = SessionProgress{2, 3, 1 << 11};
    input.mail->uplinkScore = 20;
    input.mail->neuromancerScore = 20;
    auto drop = *input.findHost(Test::companyInternal);
    drop.address = dropAddress;
    drop.targetable = false;
    drop.listed = false;
    drop.files.emplace(64);
    require(drop.files->insert({"survey 0", 1, 7, 2}).has_value() &&
                drop.files->insert({"weather log", 1, 4}).has_value(),
            "Cannot seed the incomplete delivery bank");
    const auto discardedId = drop.files->insert({"old index", 1, 1});
    require(discardedId.has_value(), "Cannot seed a sparse delivery bank");
    input.hosts.push_back(std::move(drop));
    SessionComputer server{dropAddress, "Station Survey Drop", input.companyWorld->companies.front().name,
                           {0, 0, 1, {}}, 1, true, true, {}};
    server.layout = ComputerLayout::FileServer;
    server.logs.emplace();
    input.companyWorld->computers.push_back(std::move(server));
    fs::create_directory(home);
    auto checkpoint = input.profile;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Cannot create the special-assignment checkpoint");
    const SessionStorage storage(home);
    storage.save(input, selected);
    auto opening = prepareSession(storage, selected, input.profile, {});
    GameSession game;
    game.publish(opening, selected);
    auto &first = *game.state();
    first.bootComplete = true;
    first.worldNextUpdate = first.date - 1;
    first.worldSchedule->insertPlotScene(first.date - 1, {7, 1});
    const auto before = first;
    auto prepared = game.prepareWorldUpdate();
    require(first.sameWorld(before), "Special assignment published before acceptance");
    game.commitSecurity(prepared);
    require(first.missions.size() == before.missions.size() + 1 && first.missions.back().specialMission == 31 &&
                first.missions.back().type == 0 && first.missions.back().payment == 700 && first.missions.back().difficulty == 3 &&
                first.missions.back().id == before.missionBoard->nextMissionId && first.progress == before.progress,
            "Selected scene lost the typed assignment, identity or terms");
    SessionRandom firstDraw(before.randomSeed);
    firstDraw.draw(1, 1);
    require(first.randomSeed == firstDraw.state(), "First special assignment lost its draw");
    game.save(storage, selected);
    auto loaded = prepareSession(storage, selected, input.profile, {});
    require(loaded.state()->sameWorld(first), "Reopen lost the assigned objective or its repeat callback");
    game.publish(loaded, selected);
    auto &world = *game.state();
    world.date = before.date + 61;
    const auto assigned = world;
    auto repeat = game.prepareWorldUpdate();
    game.commitSecurity(repeat);
    require(world.missions == assigned.missions && world.missionBoard == assigned.missionBoard &&
                world.randomSeed == assigned.randomSeed && world.hosts == assigned.hosts &&
                std::ranges::none_of(world.worldSchedule->events, [](const auto &event) { return event.plotScene() == PlotScene{7, 1}; }),
            "A repeat callback changed the assigned objective, drew again or stayed in the queue");
    auto premature = game.prepareMailSend({contact, "Report", "Station survey", {}}, "en");
    game.commitMailSend(premature);
    world.worldNextUpdate = world.date - 1;
    const auto incomplete = world;
    auto retry = game.prepareWorldUpdate();
    game.commitSecurity(retry);
    require(world.missions == incomplete.missions && world.progress == incomplete.progress &&
                world.account == incomplete.account && world.mail->pending.empty() &&
                world.messages.size() == incomplete.messages.size() + 1 &&
                formatSessionText(selected, "en", world.messages.back().subject) == "Survey delivery incomplete",
            "Incomplete bank was paid or lost the retry notice");
    auto &bank = *std::ranges::find(world.hosts, dropAddress, &SessionHost::address)->files;
    require(bank.insert({"survey 0", 1, 4}).has_value() && bank.insert({"survey 0", 1, 9}).has_value() &&
                bank.insert({"survey 1", 1, 6}).has_value() && bank.insert({"survey 9", 1, 9}).has_value() &&
                bank.erase(*discardedId) && !bank.at(2) && bank.entries().size() == 7,
            "Cannot prepare ordered delivery files and a sparse slot");
    std::ranges::find(world.companyWorld->computers, dropAddress, &SessionComputer::address)->running = false;
    auto queue = game.prepareMailSend({contact, "Report", "Station survey", {}}, "en");
    require(queue.outcome() == MailAdmission::Queued, "Could not queue the special assignment reply");
    game.commitMailSend(queue);
    game.save(storage, selected);

    auto failure = prepareSession(storage, failing, input.profile, {});
    GameSession rejected;
    rejected.publish(failure, failing);
    rejected.state()->worldNextUpdate = rejected.state()->date - 1;
    const auto accepted = *rejected.state();
    rejects([&] { (void)rejected.prepareWorldUpdate(); });
    require(rejected.state()->sameWorld(accepted), "A late reply error published a settlement or consumed the head");

    auto restored = prepareSession(storage, selected, input.profile, {});
    require(restored.state()->sameWorld(world), "Typed special assignment or queued reply changed on reopen");
    game.publish(restored, selected);
    auto &after = *game.state();
    after.worldNextUpdate = after.date - 1;
    const auto unpaid = after;
    auto paid = game.prepareWorldUpdate();
    require(after.sameWorld(unpaid), "Special settlement published before acceptance");
    const auto originalBalance = after.account.balance;
    const auto originalScore = *after.mail;
    const auto followUpDate = after.date + 7 * 86400;
    const auto matchesFollowUp = [followUpDate](const WorldEvent &event) {
        return event.plotScene() == PlotScene{7, 2} && event.date == followUpDate;
    };
    game.commitSecurity(paid);
    require(after.missions == before.missions && after.mail->pending.empty() &&
                after.account.balance == originalBalance + 500 && after.account.logs.size() == unpaid.account.logs.size() + 1 &&
                after.mail->uplinkScore == originalScore.uplinkScore &&
                after.mail->neuromancerScore == originalScore.neuromancerScore - 8 &&
                std::bit_cast<std::uint32_t>(after.progress->legacySpecialMask()) == ((1u << 31) | (1u << 11)) &&
                after.progress->livesRuined == 2 && after.progress->systemsDestroyed == 3 &&
                std::ranges::count_if(after.worldSchedule->events, matchesFollowUp) == 1,
            "Special completion lost its payment, ratings, mission removal or mask");
    require(after.findHost(dropAddress)->files == unpaid.findHost(dropAddress)->files,
            "A campaign delivery query changed the source bank");
    game.save(storage, selected);
    auto later = prepareSession(storage, selected, input.profile, {});
    require(later.state()->sameWorld(after), "Special completion changed on reopen");
    game.publish(later, selected);
    auto again = game.prepareMailSend({contact, "Report again", "Station survey", {}}, "en");
    game.commitMailSend(again);
    game.state()->worldSchedule->insertPlotScene(game.state()->date, {7, 1});
    game.state()->date = game.state()->worldNextUpdate + 1;
    const auto receiptCount = game.state()->account.logs.size();
    auto duplicate = game.prepareWorldUpdate();
    game.commitSecurity(duplicate);
    require(game.state()->account.balance == originalBalance + 500 && game.state()->account.logs.size() == receiptCount &&
                game.state()->mail->pending.empty() && game.state()->missions == before.missions &&
                std::ranges::count_if(game.state()->worldSchedule->events, matchesFollowUp) == 1,
            "A duplicate special report paid a second time or a repeat callback reassigned the completed objective");
    // The fixture has no world resources for unrelated notifications due a week later.
    auto &reopened = *game.state();
    auto &schedule = *reopened.worldSchedule;
    std::erase_if(schedule.events, [](const WorldEvent &event) {
        return !isPlotSceneEvent(event);
    });
    schedule.missionDueEnabled = false;
    reopened.loanInterestNext = followUpDate + 86400;
    schedule.insertPack(*reopened.loanInterestNext, Test::basePackEvent("loan-interest"));
    reopened.date = followUpDate + 1;
    auto followUp = game.prepareWorldUpdate();
    game.commitSecurity(followUp);
    require(game.state()->plotPhase == PlotScene{7, 2} &&
                std::ranges::none_of(game.state()->worldSchedule->events, matchesFollowUp),
            "The award follow-up did not dispatch after reopening");
}
void campaignInfectionEffects(const ContentSet &selected, SessionState seed) {
    seed.setCampaignProgramVersion("revelation", 0.25f);
    auto &computers = seed.companyWorld->computers;
    auto &target = *std::ranges::find(computers, Test::companyInternal, &SessionComputer::address);
    target.revelationVersion = 0.0f;
    target.logs.emplace();
    target.logs->append({seed.date, "192.0.2.1", "Fixture", 1});
    const auto oldLogs = *target.logs;
    const auto oldFiles = *seed.findHost(Test::companyInternal)->files;
    for (const auto mask : {0u, 1u, 2u, 4u}) {
        auto candidate = seed;
        WorldSchedule schedule;
        const auto effects = runPlotScene(selected, candidate, schedule, {32, mask + 1}, {});
        const auto &infected = *candidate.findComputer(Test::companyInternal);
        const auto &files = *candidate.findHost(Test::companyInternal)->files;
        require(infected.revelationVersion == 1.0f && infected.revelationDate == candidate.date &&
                    candidate.plotInfections == std::vector<std::string>{Test::companyInternal} &&
                    infected.running == (mask != 1) &&
                    (mask == 2 ? files.formatted() && std::ranges::none_of(files.entries(), [](const auto &file) {
                        return file.has_value();
                    }) : files == oldFiles) &&
                    (mask == 4 ? infected.logs->entries().empty() : *infected.logs == oldLogs) &&
                    effects.computersChanged && effects.computerLogsChanged == (mask == 4),
                "A Lua-selected infection effect modified an unselected computer property");
    }
    auto candidate = seed;
    WorldSchedule schedule;
    rejects([&] { (void)runPlotScene(selected, candidate, schedule, {32, 9}, {}); });
    require(candidate.sameWorld(seed), "An unknown infection effect changed the candidate");
}

void campaignInfection(const ContentSet &selected, const ContentSet &failing,
                       const SessionState &seed, const fs::path &home) {
    constexpr auto contact = "internal@Arunmor.net";
    constexpr auto address = "10.20.30.60";
    const auto version = std::nextafter(0.5f, 1.0f);
    auto input = seed;
    input.generation = 0;
    input.companyWorld->companies.front().mailbox = contact;
    input.setCampaignProgramVersion("revelation", 0.25f);
    input.setCampaignProgramVersion("faith", 2.5f);
    input.progress = SessionProgress{};
    input.news.emplace();
    auto target = Test::companyFacts().computers[1];
    target.address = address;
    target.name = "Survey Relay";
    target.security = {2, 15, 0, {}};
    target.revelationVersion = 0.0f;
    target.logs.emplace();
    auto host = *input.findHost(Test::companyInternal);
    host.address = target.address;
    require(host.files && host.files->insert({"Revelation", 2, 2, 0, 0, version}),
            "Cannot add the executable for the relay test");
    input.hosts.push_back(host);
    input.companyWorld->computers.push_back(target);
    target.address = host.address = "10.20.30.61";
    target.revelationVersion = 0.375f;
    input.hosts.push_back(std::move(host));
    input.companyWorld->computers.push_back(std::move(target));
    input.links.push_back(address);
    fs::create_directory(home);
    auto checkpoint = input.profile;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Cannot create the infection objective checkpoint");
    const SessionStorage storage(home);
    storage.save(input, selected);
    GameSession game;
    auto opening = prepareSession(storage, selected, input.profile, {});
    game.publish(opening, selected);
    auto &world = *game.state();
    world.bootComplete = true;
    world.worldNextUpdate = world.date - 1;
    world.worldSchedule->insertPlotScene(world.date - 1, {7, 1});
    const auto originalMissions = world.missions;
    auto assignment = game.prepareWorldUpdate();
    game.commitSecurity(assignment);
    require(world.missions.back().specialMission == 26, "Relay fixture needs a live campaign objective");
    const auto originalBalance = world.account.balance;
    const auto originalUplink = world.mail->uplinkScore;
    const auto claim = [](GameSession &session, std::string body = "Relay report") {
        auto queued = session.prepareMailSend({contact, "Report", std::move(body), {}}, "en");
        require(queued.outcome() == MailAdmission::Queued, "Cannot queue relay report");
        session.commitMailSend(queued);
        session.state()->worldNextUpdate = session.state()->date - 1;
    };
    claim(game);
    auto early = game.prepareWorldUpdate();
    game.commitSecurity(early);
    require(world.account.balance == originalBalance && world.missions.back().specialMission == 26 &&
                world.plotPhase == PlotScene{7, 1} &&
                formatSessionText(selected, "en", world.messages.back().subject) == "Relay fault unconfirmed",
            "The clean target or positive same-name duplicate settled the objective");

    auto connection = game.prepareConnection({"127.0.0.1", address}, true, selected);
    game.commitConnection(connection);
    auto login = game.prepareAuthentication("admin", "ordinary-private-key");
    require(login.has_value(), "Cannot authenticate to the relay console");
    game.commitAuthentication(*login);
    auto launched = game.prepareConsole({ConsoleAction::Run, ConsoleDirectory::User, false, "revelation"});
    require(launched.outcome() == ConsoleOutcome::Disconnected, "Relay console program did not run");
    game.commitConsole(launched);
    require(!world.connected && !world.findComputer(address)->running &&
                world.findComputer(address)->revelationVersion == version && world.findHost(address)->files->formatted(),
            "Console execution lost the offline infection or deletion evidence");

    claim(game);
    game.save(storage, selected);
    auto rejectedOpening = prepareSession(storage, failing, input.profile, {});
    GameSession rejected;
    rejected.publish(rejectedOpening, failing);
    const auto beforeFailure = *rejected.state();
    rejects([&] { (void)rejected.prepareWorldUpdate(); });
    require(rejected.state()->sameWorld(beforeFailure), "A failed reply published settlement or consumed the report");

    auto restored = prepareSession(storage, selected, input.profile, {});
    require(restored.state()->sameWorld(world), "Relay infection or pending report changed after reopen");
    game.publish(restored, selected);
    auto paid = game.prepareWorldUpdate();
    game.commitSecurity(paid);
    const auto &after = *game.state();
    require(after.account.balance == originalBalance + 250 && after.mail->uplinkScore == originalUplink + 3 &&
                after.mail->pending.empty() && after.missions.size() == originalMissions.size() + 1 &&
                after.missions.back().specialMission == 25 &&
                after.progress->legacySpecialMask() == (1 << 26) && after.plotPhase == PlotScene{7, 2} &&
                after.findComputer(address)->revelationVersion == version,
            "The infection report lost the reward, phase, completion or saved target evidence");
    claim(game);
    auto duplicate = game.prepareWorldUpdate();
    game.commitSecurity(duplicate);
    require(after.account.balance == originalBalance + 250 && after.mail->pending.empty(),
            "A duplicate report repeated settlement");

    struct DamageCase { bool running, pending; float faith; };
    const SessionDraft damage{contact, "Report", "Damage report", {}};
    for (const auto [running, pending, faith] : std::array{
             DamageCase{true, false, 2.5f}, DamageCase{true, true, 1.75f},
             DamageCase{false, false, 2.25f}, DamageCase{false, true, 1.25f}}) {
        auto candidate = after;
        auto &computers = candidate.companyWorld->computers;
        auto &computer = *std::ranges::find(computers, address, &SessionComputer::address);
        computer.running = running;
        auto &bank = *std::ranges::find(candidate.hosts, address, &SessionHost::address)->files;
        if (!pending) bank.acknowledgeDeletion();
        const auto checked = candidate;
        require(runPlotReply(selected, candidate, contact, damage).handled &&
                    candidate.campaignProgramVersion("faith") == faith && *candidate.findComputer(address) == *checked.findComputer(address) &&
                    candidate.findHost(address)->files == checked.findHost(address)->files,
                "Reply read the wrong combination of running and deletion facts");
        if (running && !pending) {
            require(candidate.account.balance == after.account.balance && candidate.missions == after.missions &&
                        formatSessionText(selected, "en", candidate.messages.back().subject) == "Relay damage unconfirmed",
                    "An empty bank without a pending flag settled the running target");
        } else {
            require(candidate.account.balance == after.account.balance + 120 && candidate.missions == originalMissions,
                    "A damaged target did not settle the objective");
        }
    }
    auto unknown = after;
    std::ranges::find(unknown.hosts, address, &SessionHost::address)->files.reset();
    const auto uncaptured = unknown;
    rejects([&] { (void)runPlotReply(selected, unknown, contact, damage); });
    require(unknown.sameWorld(uncaptured), "An unknown deletion flag changed the campaign");

    claim(game, damage.body);
    game.save(storage, selected);
    auto openedDamage = prepareSession(storage, selected, input.profile, {});
    require(openedDamage.state()->sameWorld(after), "Pending deletion or damage report changed on reopen");
    game.publish(openedDamage, selected);
    auto confirmed = game.prepareWorldUpdate();
    game.commitSecurity(confirmed);
    const auto &settled = *game.state();
    require(settled.account.balance == originalBalance + 370 && settled.missions == originalMissions &&
                settled.plotPhase == PlotScene{7, 3} && settled.campaignProgramVersion("faith") == 1.25f &&
                settled.progress->legacySpecialMask() == ((1 << 26) | (1 << 25)),
            "Saved console damage did not settle with the version and phase changes");
}
void campaignNotice(const ContentSet &selected, const SessionState &seed, const fs::path &home) {
    const FileData fitting{"Survey Analyzer", 2, 2, 0, 0, 1.25f, 24};
    const FileData oversized{"Survey Archive", 2, 65536, 0, 0, 2.0f, 25};
    auto input = seed;
    input.generation = 0;
    input.setCampaignProgramVersion("revelation", 0.25f);
    fs::create_directory(home);
    auto checkpoint = input.profile;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Cannot create the campaign mail checkpoint");
    const SessionStorage storage(home);
    storage.save(input, selected);
    GameSession game;
    auto opening = prepareSession(storage, selected, input.profile, {});
    game.publish(opening, selected);
    auto &state = *game.state();
    state.bootComplete = true;
    state.worldNextUpdate = state.date - 1;
    state.worldSchedule->insertPlotScene(state.date - 1, {7, 2});
    const auto failing = state;
    rejects([&] { (void)game.prepareWorldUpdate(); });
    require(state.sameWorld(failing), "A failed scene delivered a notice or installed a program");
    const auto due = std::ranges::find_if(state.worldSchedule->events, isPlotSceneEvent);
    require(due != state.worldSchedule->events.end(), "Failed scene lost its deadline");
    due->pack = plotScenePackEvent({due->plotScene()->act, 1});
    auto inbox = state.messages;
    const auto nextMessageId = state.mail->nextMessageId;
    while (state.messages.size() < 255) {
        auto filler = state.messages.front();
        filler.id = state.mail->nextMessageId++;
        state.messages.push_back(std::move(filler));
    }
    const auto almostFull = state;
    rejects([&] { (void)game.prepareWorldUpdate(); });
    require(state.sameWorld(almostFull), "An inbox rejection published the first attachment or consumed the scene");
    state.messages.swap(inbox);
    state.mail->nextMessageId = nextMessageId;
    const auto before = state;
    auto expected = before.gateway.files;
    const auto file = expected.insert(fitting);
    require(file && !expected.insert(oversized), "Campaign mail fixture needs space for only the small attachment");
    auto delivery = game.prepareWorldUpdate();
    auto stale = game.prepareWorldUpdate();
    require(state.sameWorld(before), "Campaign mail or its program published before commit");
    game.commitSecurity(delivery);
    rejects([&] { game.commitSecurity(stale); });
    require(state.messages.size() == before.messages.size() + 2 &&
                state.messages[before.messages.size()].attachment == fitting &&
                state.messages.back().attachment == oversized &&
                state.gateway.files == expected && state.gateway.memory == before.gateway.memory,
            "Campaign mail lost its attached program or altered gateway placement");
    game.save(storage, selected);
    auto reopened = prepareSession(storage, selected, input.profile, {});
    require(reopened.state()->sameWorld(state) && reopened.state()->gateway.files.find(*file),
            "Campaign mail lost the attachment or reissued the file on reopen");

    const auto exhausted = FileBank::restore(state.gateway.files.entries(), state.gateway.files.memory(),
        state.gateway.files.formatted(), std::numeric_limits<FileId>::max());
    require(exhausted.findPlacement(fitting).has_value(), "Fixture needs free memory in the exhausted bank");
    state.gateway.files = exhausted;
    state.worldNextUpdate = state.date - 1;
    state.worldSchedule->insertPlotScene(state.date - 1, {7, 1});
    game.save(storage, selected);
    auto atDeadline = prepareSession(storage, selected, input.profile, {});
    game.publish(atDeadline, selected);
    auto &resumed = *game.state();
    const auto firstNotice = resumed.messages.size();
    auto exhaustedDelivery = game.prepareWorldUpdate();
    game.commitSecurity(exhaustedDelivery);
    require(resumed.gateway.files == exhausted && resumed.messages.size() == firstNotice + 2 &&
                resumed.messages[firstNotice].attachment == fitting && resumed.messages.back().attachment == oversized &&
                std::ranges::find_if(resumed.worldSchedule->events, isPlotSceneEvent) ==
                    resumed.worldSchedule->events.end(),
            "An exhausted gateway prevented attachment delivery or retained the scene");
    game.save(storage, selected);
    auto delivered = prepareSession(storage, selected, input.profile, {});
    require(delivered.state()->sameWorld(resumed), "Mail delivered with an exhausted bank changed on reopen");
}
void campaignBoard(const ContentSet &selected, const SessionState &seed, const fs::path &home) {
    constexpr auto contact = "internal@Arunmor.net";
    const SessionCode code{Test::companyInternal, userIdAccessCode("review", "board-code")};
    auto input = seed;
    Test::addUplinkInternalServices(input);
    input.generation = 0;
    input.companyWorld->companies.front().mailbox = contact;
    input.setCampaignProgramVersion("revelation", 0.1f);
    input.progress = SessionProgress{};
    input.playerConvictions = "None";
    input.uplinkRating = 1;
    input.missionBoard = SessionMissionBoard{4, {}};
    auto ordinary = input.missions.front();
    ordinary.id = 2;
    input.missionBoard->offers.push_back({ordinary, input.date, ordinary.details, 0, 0});
    ordinary.id = 3;
    input.missionBoard->offers.push_back({ordinary, input.date - 1, ordinary.details, 0, 0});
    std::erase(input.links, Test::companyInternal);
    for (auto &host : input.hosts)
        if (host.address == Test::companyInternal) host.display = 0;
    fs::create_directory(home);
    auto checkpoint = input.profile;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Cannot create the campaign-board checkpoint");
    const SessionStorage storage(home);
    storage.save(input, selected);
    GameSession game;
    auto opening = prepareSession(storage, selected, input.profile, {});
    game.publish(opening, selected);
    game.state()->bootComplete = true;
    game.state()->worldNextUpdate = game.state()->date - 1;
    game.state()->worldSchedule->insertPlotScene(game.state()->date - 1, {7, 2});
    const auto before = *game.state();
    auto world = game.prepareWorldUpdate();
    require(game.state()->sameWorld(before), "Campaign board published before acceptance");
    game.commitSecurity(world);
    const auto &listed = game.state()->missionBoard->offers;
    require(listed.size() == 4 && listed[0].mission.id == 2 && listed[1].mission.id == 4 &&
                listed[2].mission.id == 5 && listed[3].mission.id == 3 &&
                listed[1].mission.specialMission == 4096 && listed[2].mission.specialMission == 4097 &&
                listed[1].date == before.date && listed[2].date == before.date &&
                listed[1].mission.links == std::vector<std::string>{Test::companyInternal} &&
                listed[1].mission.codes == std::vector{code} && game.state()->missions == before.missions &&
                game.state()->campaignProgramVersion("revelation") == 0.625f &&
                game.state()->links == before.links && game.state()->codes == before.codes,
            "Campaign listing lost its identity, order, or deferred grants");
    game.save(storage, selected);
    auto restored = prepareSession(storage, selected, input.profile, {});
    require(restored.state()->sameWorld(*game.state()), "Campaign board changed after reopen");
    game.publish(restored, selected);
    auto route = game.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, selected);
    game.commitConnection(route);
    auto authentication = game.prepareAuthentication(input.profile.registration.name, input.profile.registration.password);
    require(authentication.has_value(), "Campaign board fixture could not authenticate");
    game.commitAuthentication(*authentication);
    require(!game.missionOfferVisible(4), "Campaign offer bypassed minimum viewing rank");
    game.state()->uplinkRating = 2;
    require(game.missionOfferVisible(4) &&
                game.prepareMissionAdmission(4, selected).outcome() == MissionAdmissionOutcome::InsufficientRating &&
                game.prepareMissionAdmission(5, selected).outcome() == MissionAdmissionOutcome::ContactRequired,
            "Campaign offer conflated its visibility, automatic and Contact gates");
    game.state()->uplinkRating = 3;
    const auto startingBalance = game.state()->account.balance;
    auto accepted = game.prepareMissionAdmission(4, selected);
    auto duplicate = game.prepareMissionAdmission(4, selected);
    require(accepted.outcome() == MissionAdmissionOutcome::Accepted, "Campaign automatic admission declined");
    game.commitMissionAdmission(accepted);
    rejects([&] { game.commitMissionAdmission(duplicate); });
    require(game.state()->missions.back().id == 4 && game.state()->missions.back().specialMission == 4096 &&
                std::ranges::count(game.state()->links, code.address) == 1 && std::ranges::count(game.state()->codes, code) == 1,
            "Campaign automatic admission lost the objective or grants");
    auto start = game.prepareMissionContact(5, selected);
    require(start.outcome() == MissionContactOutcome::Eligible, "Campaign Contact is unavailable");
    game.commitMissionContact(start);
    auto agreement = game.prepareMissionContactQuestion(MissionContactQuestion::Agree);
    require(agreement.outcome() == MissionContactOutcome::Agreed, "Campaign Contact could not transfer the offer");
    game.commitMissionContact(agreement);
    require(game.state()->missions.back().id == 5 && game.state()->missions.back().specialMission == 4097 &&
                game.state()->missionBoard->offers.size() == 2 && game.state()->account.balance == startingBalance,
            "Campaign Contact changed the identity, unrelated offers, or payment timing");
    auto disconnect = game.prepareConnection({"127.0.0.1"}, false, selected);
    game.commitConnection(disconnect);
    auto reply = game.prepareMailSend({contact, "Report", "Station survey", {}}, "en");
    require(reply.outcome() == MailAdmission::Queued, "Cannot queue completion for the transferred offer");
    game.commitMailSend(reply);
    game.save(storage, selected);
    auto assigned = prepareSession(storage, selected, input.profile, {});
    require(assigned.state()->sameWorld(*game.state()), "Transferred campaign offers changed after reopen");
    game.publish(assigned, selected);
    game.state()->worldNextUpdate = game.state()->date - 1;
    auto completion = game.prepareWorldUpdate();
    game.commitSecurity(completion);
    require(game.state()->account.balance == startingBalance + 700 && game.state()->progress->completedObjectives == std::set<std::uint32_t>{4096} &&
                game.state()->mail->pending.empty() && game.state()->missions.size() == before.missions.size() + 1 &&
                game.state()->missions.back().id == 5,
            "Saved campaign reply did not settle the accepted board objective");
    game.save(storage, selected);
    auto scheduled = prepareSession(storage, selected, input.profile, {});
    require(scheduled.state()->sameWorld(*game.state()), "Campaign deadline changed on reopen");
    game.publish(scheduled, selected);
    auto &state = *game.state();
    auto &events = state.worldSchedule->events;
    const auto deadline = std::ranges::find_if(events, isPlotSceneEvent);
    require(deadline != events.end() && deadline->plotScene() == PlotScene{7, 3}, "Campaign expiry deadline is missing");
    state.date = deadline->date;
    state.worldNextUpdate = state.date - 1;
    auto early = game.prepareWorldUpdate();
    game.commitSecurity(early);
    require(state.missions.back().id == 5 &&
                std::ranges::find_if(state.worldSchedule->events, isPlotSceneEvent) !=
                    state.worldSchedule->events.end(),
            "Campaign assignment expired at an equal date");
    ++state.date;
    state.worldNextUpdate = state.date - 1;
    auto due = std::ranges::find_if(state.worldSchedule->events, isPlotSceneEvent);
    due->pack = plotScenePackEvent({due->plotScene()->act, 4});
    const auto failing = state;
    rejects([&] { (void)game.prepareWorldUpdate(); });
    require(state.sameWorld(failing), "A late scene failure removed the campaign assignment or deadline");
    due->pack = plotScenePackEvent({due->plotScene()->act, 3});
    const auto beforeExpiry = state;
    auto expiry = game.prepareWorldUpdate();
    auto stale = game.prepareWorldUpdate();
    require(state.sameWorld(beforeExpiry), "Campaign expiry published before commit");
    game.commitSecurity(expiry);
    rejects([&] { game.commitSecurity(stale); });
    require(state.missions == before.missions && state.progress == beforeExpiry.progress &&
                state.account == beforeExpiry.account && state.mail == beforeExpiry.mail &&
                state.messages == beforeExpiry.messages && state.missionBoard == beforeExpiry.missionBoard &&
                state.uplinkRating == beforeExpiry.uplinkRating && state.neuromancerRating == beforeExpiry.neuromancerRating &&
                state.links == beforeExpiry.links && state.codes == beforeExpiry.codes &&
                std::ranges::find_if(state.worldSchedule->events, isPlotSceneEvent) ==
                    state.worldSchedule->events.end(),
            "Campaign expiry changed unrelated missions, payment, ratings, grants or completion history");
    game.save(storage, selected);
    auto expired = prepareSession(storage, selected, input.profile, {});
    require(expired.state()->sameWorld(state), "The expired campaign assignment returned on reopen");
    game.publish(expired, selected);
    auto late = game.prepareMailSend({contact, "Report", "Late survey", {}}, "en");
    game.commitMailSend(late);
    game.state()->worldNextUpdate = game.state()->date - 1;
    auto ignored = game.prepareWorldUpdate();
    game.commitSecurity(ignored);
    require(game.state()->mail->pending.empty() && game.state()->missions == before.missions &&
                game.state()->account == beforeExpiry.account && game.state()->progress == beforeExpiry.progress,
            "A late report settled an expired campaign assignment");
}
void recipientPreorder(const ContentSet &content, SessionState state) {
    auto &actors = state.actorWorld->order;
    // The Player node separates the later two recipients into different branches.
    std::swap(actors[1], actors[2]);
    const std::array expected{std::string(state.actorFacts(actors[0])->name),
                              std::string(state.actorFacts(actors[3])->name),
                              std::string(state.actorFacts(actors[2])->name)};
    Test::useCompanyMission(state);
    auto &target = *std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address)->files;
    require(target.erase(target.entries().front()->id), "Cannot prepare the ordered deletion reports");
    auto mission = state.missions.front();
    mission.type = 2;
    state.missions.clear();
    const auto claim = formatSessionText(content, "en", mission.description);
    SessionMail mail(content);
    for (auto recipient = expected.rbegin(); recipient != expected.rend(); ++recipient) {
        mission.id = static_cast<std::uint32_t>(state.missionBoard->nextMissionId++);
        mission.contact = *recipient;
        mission.details.arguments["contact"] = *recipient;
        state.missions.push_back(mission);
        auto sent = mail.prepareSend(state, {*recipient, "Report", claim, {}}, "en");
        require(sent.outcome == MailAdmission::Queued, "Cannot queue the ordered deletion reports");
        state = std::move(sent.state);
    }
    const auto restored = decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content);
    const auto ordered = mail.prepare(state);
    std::vector<std::string> senders;
    for (const auto &message : ordered.state.messages)
        if (message.subject.key == "hacker-elite:mail.completed.subject") senders.push_back(message.sender);
    require(ordered.completed == expected.size() && ordered.state.mail->pending.empty() && ordered.state.missions.empty() &&
                std::ranges::equal(senders, expected),
            "Recipient updates did not settle in person-name tree order");
    require(mail.prepare(restored).state.sameWorld(ordered.state), "Saved reports changed recipient order on reopening");
}

void recipientTraceOrder(const ContentSet &content, const SessionState &seed, const fs::path &home, std::string_view mode) {
    auto input = seed;
    input.generation = 0;
    const SessionActorReference mailbox = MailboxActor{"Fixture Company"};
    const SessionActorReference person = PersonActor{7};
    input.actorWorld->order = {mailbox, PlayerActor{}, person, PersonActor{9}};
    if (mode == "fresh") {
        input.actorWorld.reset();
        auto &mail = *input.mail;
        const auto &recipient = input.companyWorld->companies.front().mailbox;
        mail.pending.push_back({mail.nextQueueId++, input.date, "PLAYER", recipient,
            {recipient, "Report", "late", {}}, {}});
    } else if (!mode.starts_with("optional-")) {
        for (const auto &[actor, body] : std::array{std::pair{mailbox, "early"}, std::pair{person, "late"}}) {
            if (mode == "early-only" && actor == person) continue;
            auto &inbox = **input.findIncomingMail(actor);
            inbox.messages.push_back({inbox.nextMessageId++, input.date, std::string(input.actorFacts(actor)->name),
                authoredMailText("Agent"), authoredMailText("Report"), authoredMailText(body), {}, {}, "PLAYER"});
        }
    }
    input.news.emplace();
    fs::create_directory(home);
    auto checkpoint = input.profile;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Cannot create the connected recipient checkpoint");
    const SessionStorage storage(home);
    storage.save(input, content);
    auto opening = prepareSession(storage, content, input.profile, {});
    GameSession game;
    game.publish(opening, content);
    auto &world = *game.state();
    world.bootComplete = true;
    auto connection = game.prepareConnection({"127.0.0.1", Test::companyPublic, Test::companyInternal}, true, content);
    game.commitConnection(connection);
    auto start = game.prepareSecurity(SecurityEvent::TraceRequest);
    game.commitSecurity(start);
    const auto script = Detail::readFile(home.parent_path() / "connected_recipient_order.lua", maxScriptSourceBytes);
    auto before = world;
    SessionRandom random(world.randomSeed);
    std::optional<SessionSecurityChange> candidate;
    using enum ScriptKind;
    ScriptProgram scenario(std::string(script.begin(), script.end()), "connected_recipient_order.lua", {
        {"close_gate", {}, Nil, [&](auto) -> ScriptValue {
            world.date = std::max(world.date, game.security()->progress.deadline) + 1;
            world.worldNextUpdate = world.date;
            before = world;
            return {};
        }},
        {"open_gate", {}, Nil, [&](auto) -> ScriptValue {
            ++world.date;
            before = world;
            random = SessionRandom(world.randomSeed);
            return {};
        }},
        {"prepare", {}, String, [&](auto) -> std::string {
            try {
                candidate.emplace(game.prepareLiveWorldUpdate());
                return {};
            } catch (const std::exception &error) {
                return error.what();
            }
        }},
        {"publish", {}, Nil, [&](auto) -> ScriptValue {
            game.commitSecurity(candidate.value());
            candidate.reset();
            return {};
        }},
        {"contains", {String, String}, Boolean, [](auto args) {
            return std::get<std::string>(args[0]).find(std::get<std::string>(args[1])) != std::string::npos;
        }},
        {"unchanged", {}, Boolean, [&](auto) { return world.sameWorld(before); }},
        {"cursor", {}, Integer, [&](auto) {
            return game.security() && game.security()->progress.tracing
                ? std::int64_t(game.security()->progress.cursor) : std::int64_t{-1};
        }},
        {"draw", {Integer, Integer}, Integer, [&](auto args) {
            return std::int64_t(random.draw(std::get<std::int64_t>(args[0]), std::get<std::int64_t>(args[1])));
        }},
        {"matches_random", {}, Boolean, [&](auto) { return world.randomSeed == random.state(); }},
        {"news_count", {}, Integer, [&](auto) { return std::int64_t(world.news->size()); }},
        {"news_type", {Integer}, Integer, [&](auto args) {
            return std::int64_t(world.news->at(std::get<std::int64_t>(args[0]) - 1).type);
        }},
        {"legacy_pending", {}, Integer, [&](auto) { return std::int64_t(world.mail->pending.size()); }},
        {"pending", {Boolean}, Integer, [&](auto args) {
            const auto &actor = std::get<bool>(args[0]) ? mailbox : person;
            return std::int64_t((*world.findIncomingMail(actor))->messages.size());
        }},
    });
    const std::array<ScriptValue, 1> args{std::string(mode)};
    scenario.invoke("run", args);
}

void recipientRouting(const IcuData &icu, const fs::path &base, const fs::path &root, const ContentSet &content,
                      const SessionState &seed, const SessionActorReference &mailbox,
                      const SessionActorReference &agent) {
    const auto saved = encodeSessionRecord(seed, content);
    auto current = decodeSessionRecord(saved, seed.profile, content);
    auto source = Detail::readFile(root / "recipient_mail_route.lua", maxScriptSourceBytes);
    using enum ScriptKind;
    ScriptProgram scenario(std::string(source.begin(), source.end()), "recipient_mail_route.lua", {
        {"reset", {}, Nil, [&](auto) -> ScriptValue {
            current = decodeSessionRecord(saved, seed.profile, content);
            return {};
        }},
        {"dispatch", {String}, Boolean, [&](auto args) -> ScriptValue {
            const auto &name = std::get<std::string>(args[0]);
            std::vector<fs::path> packs{base, root / name};
            if (name == "ordinary-recipient-head") packs.push_back(root / "route-failure");
            const auto selected = ContentSet::load(packs, &icu);
            const auto before = encodeSessionRecord(current, selected);
            std::optional<MailDispatch> result;
            try {
                result.emplace(SessionMail(selected).prepare(current));
            } catch (const std::exception &) {
                require(encodeSessionRecord(current, selected) == before, "Failed dispatch changed its source world");
                return false;
            }
            require(encodeSessionRecord(current, selected) == before, "Mail preparation changed its source world");
            current = std::move(result->state);
            return true;
        }},
        {"head_id", {Boolean}, Integer, [&](auto args) -> ScriptValue {
            const auto &actor = std::get<bool>(args[0]) ? mailbox : agent;
            const auto &messages = (*current.findIncomingMail(actor))->messages;
            return messages.empty() ? std::int64_t{0} : std::int64_t(messages.front().id);
        }},
        {"pending", {}, Integer, [&](auto) -> ScriptValue { return std::int64_t(current.mail->pending.size()); }},
        {"unchanged", {}, Boolean, [&](auto) -> ScriptValue { return encodeSessionRecord(current, content) == saved; }},
    });
    scenario.invoke("run");
}

void run(const fs::path &data, const fs::path &base, const fs::path &root, bool surveyOnly) {
    const IcuData icu(data); const auto content = ContentSet::load({base}, &icu);
    const auto selected = [&](std::string_view key) { return ContentSet::load({base, root / key}, &icu); };
    OnboardingProfile profile{{"Agent", "incoming-private-key"}, {3,true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addFinancialWorld(state); Test::addActorWorld(state); state.generation = 1;
    state.population->people[0].agent = SessionAgentFacts{"Saved alias"};
    state.population->people[0].ratings.uplink = 0;
    const auto original = encodeSessionRecord(state, content);
    require(prepareIncomingMail(content, state).sameWorld(state), "Default preparation invented old incoming history");
    const auto custom = selected("custom");
    auto known = prepareIncomingMail(custom, state);
    for (const auto &actor : known.actorWorld->order) if (!std::holds_alternative<PlayerActor>(actor))
        require(known.findIncomingMail(actor) && *known.findIncomingMail(actor) == SessionIncomingMail{},
                "Selected preparation omitted a missing inbox");
    const auto legacyDelivery = selected("legacy-delivery-reply");
    const auto exactDelivery = ContentSet::load({base, root / "legacy-delivery-reply", root / "legacy-delivery-exact"}, &icu);
    legacyDeliveryClaim(legacyDelivery, exactDelivery, known);
    const auto contactWithScope = [&](std::string_view scope) {
        return ContentSet::load({base, root / "campaign-contact", root / scope}, &icu);
    };
    campaignContact(selected("campaign-contact"), contactWithScope("scope-skip"), contactWithScope("scope-widen"),
                    known, root / "campaign-contact-save");
    std::cout << "Survey assignment, reload, refusal and 413-credit award passed\n";
    if (surveyOnly) return;
    contributedMissionPayment(selected("paid-relay"), known, false);
    contributedMissionPayment(ContentSet::load({base, root / "paid-relay", root / "zzz-failure"}, &icu), known, true);
    contributedReportProgress(selected("two-reports"), known, false);
    contributedReportProgress(ContentSet::load({base, root / "two-reports", root / "zzz-failure"}, &icu), known, true);
    recipientPreorder(content, known);
    recipientTraceOrder(selected("trace-mail-order"), known, root / "trace-mail-session", "ordered");
    recipientTraceOrder(selected("trace-mail-order"), known, root / "trace-fresh-order", "fresh");
    recipientTraceOrder(ContentSet::load({base, root / "trace-mail-order", root / "check-post-player-queue"}, &icu),
        known, root / "trace-mail-early-only", "early-only");
    recipientTraceOrder(ContentSet::load({base, root / "trace-mail-order", root / "admit-connected-mail"}, &icu),
        known, root / "trace-admission-selected", "ordered");
    recipientTraceOrder(ContentSet::load({base, root / "trace-mail-order", root / "decline-connected-mail"}, &icu),
        known, root / "trace-admission-refused", "admission-refused");
    recipientTraceOrder(selected("reject-empty-preparation"), known, root / "trace-optional-skipped", "optional-skipped");
    recipientTraceOrder(ContentSet::load({base, root / "admit-connected-empty", root / "reject-empty-preparation"}, &icu),
        known, root / "trace-optional-admitted", "optional-admitted");
    recipientTraceOrder(selected("trace-mail-error"), known, root / "trace-mail-failure", "rejected");
    recipientTraceOrder(ContentSet::load({base, root / "trace-mail-order", root / "hold-early-mail"}, &icu),
        known, root / "trace-mail-held", "held");
    for (const auto *name : {"selected-sweep-hold", "selected-sweep-failure", "selected-sweep-invalid"})
        recipientTraceOrder(ContentSet::load({base, root / "trace-mail-order", root / name}, &icu),
            known, root / (std::string(name) + "-profile"), name);
    recipientTraceOrder(ContentSet::load({base, root / "reject-empty-preparation", root / "selected-sweep-skipped"}, &icu),
        known, root / "trace-selection-skipped", "optional-skipped");
    recipientTraceOrder(ContentSet::load({base, root / "trace-mail-order", root / "failed-connected-sweep"}, &icu),
        known, root / "trace-sweep-failure", "rejected");
    recipientTraceOrder(ContentSet::load({base, root / "trace-mail-order", root / "fresh-with-captured-order"}, &icu),
        known, root / "trace-wrong-batch", "wrong-batch");
    recipientTraceOrder(ContentSet::load({base, root / "trace-mail-order", root / "repeat-connected-delivery"}, &icu),
        known, root / "trace-duplicate-batch", "duplicate-batch");
    recipientTraceOrder(ContentSet::load({base, root / "trace-mail-order", root / "omit-connected-recipients"}, &icu),
        known, root / "trace-preparation-omission", "omitted-order");
    recipientTraceOrder(ContentSet::load({base, root / "trace-mail-order", root / "reverse-recipients"}, &icu),
        known, root / "trace-mail-reverse", "reversed");
    for (const auto *name : {"repeat-recipient", "missing-recipient", "foreign-recipient"})
        recipientTraceOrder(ContentSet::load({base, root / "trace-mail-order", root / name}, &icu),
            known, root / (std::string(name) + "-profile"), "rejected");
    const auto broken = selected("module");
    require(prepareIncomingMail(broken, known).sameWorld(known), "Known empty queues activated a changed provider");
    auto projection = known;
    for (auto &person : projection.population->people) person.incomingMail.reset();
    projection.actorWorld->mailboxes[0].incomingMail.reset();
    require(projection.sameWorld(state), "Incoming preparation changed other domains or RNG");
    const SessionActorReference mailbox = MailboxActor{"Fixture Company"};
    const SessionActorReference agent = PersonActor{7};
    const auto recipient = known.companyWorld->companies[0].mailbox;
    const auto notice = [&] {
        auto message = state.messages.at(0);
        return MailResponse{"internal@Uplink.net", message.from, message.subject, message.body};
    };
    SessionMail mail(content);
    auto first = mail.prepareNotice(known, mailbox, notice());
    const auto &inbox = **first.findIncomingMail(mailbox);
    require(inbox.nextMessageId == 2 && inbox.messages.size() == 1 && inbox.messages[0].id == 1 &&
            inbox.messages[0].date == first.date && inbox.messages[0].to == recipient &&
            inbox.messages[0].sender == "internal@Uplink.net", "Notice delivery did not capture canonical identity/date/ID");
    const auto send = [&](const SessionState &value) {
        return mail.prepareSend(value, {recipient, "Subject", "No mission claim",
            FileData{"Owned submission", 1, 2, 0, 0, 1.0f, 0}}, "en").state;
    };
    auto mixed = send(first);
    require(mixed.mail->pending.back().afterIncoming == 1, "Submission did not capture its preceding notice");
    const auto submitted = mixed.mail->pending.back().draft;
    mixed = mail.prepareNotice(mixed, mailbox, notice());
    require(mixed.mail->pending.back().draft == submitted && submitted.attachment,
            "Notice delivery moved or changed submitted Data/claims");
    auto tick = mail.prepare(mixed).state;
    require(tick.mail->pending.size() == 1 && (*tick.findIncomingMail(mailbox))->messages.size() == 1 &&
            (*tick.findIncomingMail(mailbox))->messages[0].id == 2, "First update consumed a submission ahead of its notice");
    tick = mail.prepare(tick).state;
    require(tick.mail->pending.empty() && (*tick.findIncomingMail(mailbox))->messages.size() == 1,
            "Second update consumed more than the submission head");
    tick = mail.prepare(tick).state;
    require((*tick.findIncomingMail(mailbox))->messages.empty() && (*tick.findIncomingMail(mailbox))->nextMessageId == 3,
            "Later update lost the notice counter or retained the wrong head");
    auto beforeNotice = send(known);
    require(beforeNotice.mail->pending.back().afterIncoming == 0, "Known empty queue did not capture zero predecessor");
    beforeNotice.mail->pending.back().afterIncoming.reset();
    beforeNotice = mail.prepareNotice(beforeNotice, mailbox, notice());
    require(beforeNotice.mail->pending.back().afterIncoming == 0, "Delivery lost the proven earlier legacy submission");
    tick = mail.prepare(beforeNotice).state;
    require(tick.mail->pending.empty() && (*tick.findIncomingMail(mailbox))->messages.size() == 1,
            "Later notice bypassed a preceding submission");
    const auto holdRules = selected("hold");
    SessionMail held(holdRules);
    const auto waiting = held.prepare(mixed).state;
    require(waiting.sameWorld(mixed), "Selected notice retention let a later submission bypass the head");
    auto resumed = decodeSessionRecord(encodeSessionRecord(waiting, holdRules), profile, content);
    for (int update = 0; update < 3; ++update) resumed = mail.prepare(resumed).state;
    require(resumed.mail->pending.empty() && (*resumed.findIncomingMail(mailbox))->messages.empty(),
            "Changed-rule saved continuation lost combined head order");
    recipientRouting(icu, base, root, content, mail.prepareNotice(mixed, agent, notice()), mailbox, agent);
    const auto mixedRecord = encodeSessionRecord(mixed, content);
    const auto queuedFirstRules = selected("prefer-queued-head");
    SessionMail queuedFirst(queuedFirstRules);
    const auto restoredMixed = decodeSessionRecord(mixedRecord, profile, queuedFirstRules);
    const auto dispatched = queuedFirst.prepare(restoredMixed).state;
    require(dispatched.mail->pending.empty() && *dispatched.findIncomingMail(mailbox) == *mixed.findIncomingMail(mailbox),
            "Replacement head choice failed to deliver only the previously deferred submission");
    const auto laterNotice = queuedFirst.prepare(dispatched).state;
    const auto &remaining = (*laterNotice.findIncomingMail(mailbox))->messages;
    require(remaining.size() == 1 && remaining.front().id == 2,
            "A single available inbox head unexpectedly invoked head choice or consumed both notices");
    for (const auto *name : {"invalid-head-choice", "failed-head-choice"}) {
        const auto failedChoice = selected(name);
        SessionMail checked(failedChoice);
        rejects([&] { (void)checked.prepare(mixed); });
        require(encodeSessionRecord(mixed, content) == mixedRecord, "Failed head selection changed the saved mixed queues");
    }
    auto unknownOrder = mixed; unknownOrder.mail->pending[0].afterIncoming.reset();
    rejects([&] { validateIncomingMailGameplay(unknownOrder); });
    rejects([&] { mail.prepareNotice(unknownOrder, mailbox, notice()); });
    require(encodeSessionRecord(state, content) == original, "Private notice/preparation changed its input");
    rejects([&] { mail.prepareNotice(state, mailbox, notice()); });
    const auto playerNotice = mail.prepareNotice(known, PlayerActor{}, notice());
    require(playerNotice.messages.size() == known.messages.size() + 1 && playerNotice.population == known.population &&
            playerNotice.actorWorld == known.actorWorld && playerNotice.messages.back().to == "PLAYER",
            "Player notice delivery changed an NPC owner or lost its canonical recipient");
    const SessionCode oldCode{Test::companyPublic, userIdAccessCode("operator", "old-fixture")};
    const SessionCode newCode{Test::companyPublic, userIdAccessCode("operator", "new-fixture")};
    const SessionCode secondCode{Test::companyPublic, userIdAccessCode("reader", "reader-fixture")};
    const MailGrants grants{{Test::companyPublic, Test::companyInternal}, {newCode, secondCode}};
    auto grantSource = known;
    grantSource.npcWorld = SessionNpcWorld{0, {{7, 0, {Test::companyPublic}, {oldCode}, {}},
                                              {9, 0, {}, {}, {}}}};
    std::ranges::find(grantSource.hosts, Test::companyPublic, &SessionHost::address)->display = 0;
    std::ranges::find(grantSource.hosts, Test::companyInternal, &SessionHost::address)->display = 0;
    rejects([&] { mail.prepareNotice(known, agent, notice(), grants); });
    const auto arrival = mail.prepareNotice(grantSource, agent, notice(), grants);
    const auto &received = (*arrival.findIncomingMail(agent))->messages.front();
    require(received.links == grants.links && received.codes == grants.codes &&
            arrival.npcWorld->people[0].links == std::vector<std::string>{Test::companyInternal, Test::companyPublic} &&
            arrival.npcWorld->people[0].codes == grants.codes && arrival.links == grantSource.links &&
            arrival.codes == grantSource.codes && arrival.findHost(Test::companyPublic)->display == 1 &&
            arrival.findHost(Test::companyInternal)->display == 1,
            "Agent arrival lost ordered links, same-key code replacement or recipient ownership");
    const auto repeated = mail.prepareNotice(arrival, agent, notice(), grants);
    require(repeated.npcWorld == arrival.npcWorld && (*repeated.findIncomingMail(agent))->messages.size() == 2,
            "Another notice with identical grants duplicated owned links or codes");
    for (const auto &actor : {mailbox, SessionActorReference(PersonActor{9})}) {
        const auto ordinary = mail.prepareNotice(grantSource, actor, notice(), grants);
        const auto &message = (*ordinary.findIncomingMail(actor))->messages.front();
        require(message.links == grants.links && message.codes == grants.codes &&
                ordinary.npcWorld == grantSource.npcWorld && ordinary.hosts == grantSource.hosts &&
                ordinary.links == grantSource.links && ordinary.codes == grantSource.codes,
                "An ordinary inbox imported or discarded its message grants");
    }
    const auto delivered = mail.prepareNotice(grantSource, PlayerActor{}, notice(), grants);
    require(delivered.links[0] == Test::companyInternal && delivered.links[1] == Test::companyPublic &&
            std::ranges::equal(std::span(delivered.codes).last(grants.codes.size()), grants.codes) &&
            delivered.messages.back().links == grants.links && delivered.messages.back().codes == grants.codes &&
            delivered.npcWorld == grantSource.npcWorld, "Player arrival lost or shared its grants");
    auto invalid = grants;
    invalid.codes.back().address = "missing";
    const auto savedGrantSource = encodeSessionRecord(grantSource, content);
    rejects([&] { mail.prepareNotice(grantSource, agent, notice(), invalid); });
    require(encodeSessionRecord(grantSource, content) == savedGrantSource,
            "Failed grant delivery changed its source inbox or grant banks");
    rejects([&] { mail.prepareNotice(known, PersonActor{999}, notice()); });
    auto player = notice(); player.sender = "PLAYER";
    rejects([&] { mail.prepareNotice(known, mailbox, player); });
    auto full = known; auto &capacity = **full.findIncomingMail(mailbox);
    capacity.nextMessageId = UINT32_MAX;
    rejects([&] { mail.prepareNotice(full, mailbox, notice()); });
    auto several = mail.prepareNotice(first, agent, notice());
    SessionMail retained(custom);
    const auto deferred = retained.prepare(several).state;
    require((*deferred.findIncomingMail(mailbox))->messages.empty() &&
            (*deferred.findIncomingMail(agent))->messages.size() == 1, "Selected consume decision was replaced");
    const auto lateRules = selected("late");
    SessionMail late(lateRules);
    const auto saved = encodeSessionRecord(several, content);
    rejects([&] { late.prepare(several); });
    require(encodeSessionRecord(several, content) == saved, "Late failure published an earlier recipient's consumption");
    for (const auto name : {"module", "feature", "signature", "schema", "result"})
        rejects([&] { const auto rules = selected(name); IncomingMailRule(rules).consume("agent"); });
    for (const auto &[name, reason] : std::array{std::pair{"budget", ScriptFailure::Instructions},
            std::pair{"heap", ScriptFailure::Heap}, std::pair{"calls", ScriptFailure::HostCalls}}) {
        const auto rules = selected(name);
        try { IncomingMailRule(rules).consume("person"); throw std::runtime_error("Expected incoming rule limit"); }
        catch (const ScriptError &error) { require(error.reason == reason, "Incoming failure category was lost"); }
    }
    const auto cancelled = std::make_shared<std::atomic_bool>(true);
    try { IncomingMailRule(content, cancelled).consume("person"); throw std::runtime_error("Expected cancellation"); }
    catch (const ScriptError &error) { require(error.reason == ScriptFailure::Cancelled, "Incoming cancellation category changed"); }
    const auto restored = decodeSessionRecord(encodeSessionRecord(mixed, content), profile, broken);
    require(restored.sameWorld(mixed) && prepareIncomingMail(broken, restored).sameWorld(mixed),
            "Saved notice/submission order activated changed preparation or lost facts");
    fs::create_directories(root / "opening");
    OnboardingProfiles profiles(root / "opening"); auto checkpoint = profile;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(), "Cannot create opening checkpoint");
    SessionStorage storage(root / "opening");
    auto captured = mixed;
    captured.npcWorld = grantSource.npcWorld;
    captured.hosts = grantSource.hosts;
    captured = mail.prepareNotice(captured, agent, notice(), grants);
    Test::useCompanyMission(captured);
    auto &mission = captured.missions.front();
    mission.type = 2;
    const auto description = formatSessionText(content, "en", mission.description);
    auto &capturedHead = (*captured.findIncomingMail(mailbox))->messages.front();
    capturedHead.sender = "PLAYER";
    capturedHead.from = authoredMailText(capturedHead.sender);
    capturedHead.subject = notice().subject;
    capturedHead.body = authoredMailText("Deletion completed.\n" + description);
    capturedHead.links = {Test::companyPublic};
    capturedHead.codes = {{Test::companyPublic, "captured-mail-code"}};
    auto &target = *std::ranges::find(captured.hosts, Test::companyInternal, &SessionHost::address)->files;
    require(target.erase(target.entries().front()->id), "Cannot prepare deleted file");

    auto subjectOnly = captured;
    auto &subjectHead = (*subjectOnly.findIncomingMail(mailbox))->messages.front();
    subjectHead.subject = authoredMailText(description);
    subjectHead.body = authoredMailText("No claim");
    const auto unmatched = mail.prepare(subjectOnly);
    require(unmatched.completed == 0 && unmatched.state.missions == captured.missions &&
            unmatched.state.messages == captured.messages, "Incoming subject matched an ordinary claim");

    auto authoredRecipe = captured;
    (*authoredRecipe.findIncomingMail(mailbox))->messages.front().body = notice().body;
    const auto preserved = decodeSessionRecord(encodeSessionRecord(authoredRecipe, content), profile, content);
    require(preserved.sameWorld(authoredRecipe), "Codec could not preserve unsupported Player mail");
    rejects([&] { validateIncomingMailGameplay(preserved); });
    auto campaign = capturedHead;
    campaign.to = "internal@Arunmor.net";
    require(capturedPlayerSubmission(campaign).body == capturedPlayerSubmission(capturedHead).body,
            "Campaign reply lost its captured literal Body");

    captured.generation = 0;
    storage.save(captured, content);
    auto opening = prepareSession(storage, content, profile, {});
    require(opening.state()->actorWorld == captured.actorWorld && opening.state()->mail->pending == captured.mail->pending &&
            opening.state()->npcWorld == captured.npcWorld && *opening.state()->findIncomingMail(agent) ==
                *captured.findIncomingMail(agent),
            "Normal opening consumed a saved inbox head, rebound pending order or replayed grants");

    const auto ignorePlayer = selected("ignore-player");
    auto customOpening = prepareSession(storage, ignorePlayer, profile, {});
    SessionMail customMail(ignorePlayer);
    const auto ignored = customMail.prepare(*customOpening.state());
    require(ignored.completed == 0 && ignored.state.missions == captured.missions &&
            ignored.state.account == captured.account && (*ignored.state.findIncomingMail(mailbox))->messages.size() == 1 &&
            ignored.state.mail->pending == captured.mail->pending, "Custom Player-mail settlement was bypassed");
    GameSession redirected;
    redirected.publish(customOpening, ignorePlayer);
    redirected.state()->bootComplete = true;
    const auto messages = redirected.state()->messages;
    auto *firstPerson = redirected.state()->findPerson(7);
    auto *secondPerson = redirected.state()->findPerson(9);
    auto redirect = redirected.prepareMailSend({firstPerson->name, "Redirect", "Same text", {}}, "en");
    require(redirect.outcome() == MailAdmission::Delivered, "Selected route could not redirect a named recipient");
    std::swap(firstPerson->name, secondPerson->name);
    rejects([&] { redirected.commitMailSend(redirect); });
    std::swap(firstPerson->name, secondPerson->name);
    require(redirected.state()->messages == messages, "Stale route input published redirected mail");
    GameSession live;
    live.publish(opening, content); live.state()->bootComplete = true;
    live.state()->worldNextUpdate = live.state()->date - 1;
    auto *personOwner = live.state()->findPerson(7);
    auto *mailboxOwner = &live.state()->actorWorld->mailboxes[0];
    const auto beforeLive = encodeSessionRecord(*live.state(), content);
    auto discarded = live.prepareWorldUpdate();
    auto accepted = live.prepareWorldUpdate();
    require(encodeSessionRecord(*live.state(), content) == beforeLive &&
            accepted.completedMissions() == 1 && accepted.state().missions.empty() &&
            accepted.state().account.balance == live.state()->account.balance + 101 &&
            accepted.state().links == captured.links && accepted.state().codes == captured.codes &&
            accepted.state().npcWorld == captured.npcWorld && (*accepted.state().findIncomingMail(agent))->messages.empty() &&
            (*accepted.state().findIncomingMail(mailbox))->messages.size() == 1 &&
            accepted.state().mail->pending == captured.mail->pending,
            "Prepared world update lost the incoming claim or published it early");
    live.commitSecurity(accepted);
    require(live.state()->findPerson(7) == personOwner && &live.state()->actorWorld->mailboxes[0] == mailboxOwner &&
            (*live.state()->findIncomingMail(mailbox))->messages.size() == 1 && live.state()->mail->pending.size() == 1,
            "World publication lost incoming consumption or moved canonical owners");
    rejects([&] { live.commitSecurity(discarded); });
    live.state()->date = live.state()->worldNextUpdate;
    auto boundary = live.prepareWorldUpdate(); live.commitSecurity(boundary);
    require((*live.state()->findIncomingMail(mailbox))->messages.size() == 1 && live.state()->mail->pending.size() == 1,
            "Exact world boundary consumed a queue head");
    ++live.state()->date;
    auto submission = live.prepareWorldUpdate(); live.commitSecurity(submission);
    require(live.state()->mail->pending.empty() && (*live.state()->findIncomingMail(mailbox))->messages.size() == 1,
            "Live update did not preserve submission-before-later-notice order");
    live.save(storage, content);
    auto reopened = prepareSession(storage, content, profile, {});
    GameSession continued; continued.publish(reopened, content);
    continued.state()->date = continued.state()->worldNextUpdate + 1;
    rejects([&] { continued.prepareSecurity(SecurityEvent::Update); });
    auto last = continued.updateWorld();
    require(last.has_value(), "Live notice continuation took the quiescent update path");
    continued.commitSecurity(*last);
    require((*continued.state()->findIncomingMail(mailbox))->messages.empty() &&
            (*continued.state()->findIncomingMail(mailbox))->nextMessageId == 3,
            "Saved live notice continuation lost its head or counter");
    require(continued.state()->missions.empty() && continued.state()->account.balance == captured.account.balance + 101 &&
            continued.state()->npcWorld == captured.npcWorld, "Reload repeated a mission reward or replayed Agent grants");
    auto assignment = captured.missions.front();
    auto *individual = continued.state()->findPerson(7);
    assignment.contact = individual->name;
    assignment.details.arguments["contact"] = assignment.contact;
    continued.state()->missions.push_back(assignment);
    const auto claim = formatSessionText(content, "en", assignment.description);
    SessionDraft reply{assignment.contact, "File deletion report", "Completed.\n" + claim,
                       FileData{"Owned receipt", 1, 2, 0, 0, 1.0f, 0}};
    auto stale = continued.prepareMailSend(reply, "en");
    require(stale.outcome() == MailAdmission::Queued, "Exact named recipient was unavailable");
    auto *other = continued.state()->findPerson(9);
    std::swap(individual->name, other->name);
    rejects([&] { continued.commitMailSend(stale); });
    std::swap(individual->name, other->name);
    require(continued.state()->mail->pending.empty(), "Changed recipient published pending mail");
    auto wrongName = reply;
    wrongName.to += " ";
    const auto bounced = mail.prepareSend(*continued.state(), wrongName, "en");
    require(bounced.outcome == MailAdmission::Bounced && bounced.state.mail->pending.empty(),
            "Named recipient lookup trimmed a spelling mismatch");
    auto submit = continued.prepareMailSend(reply, "en");
    continued.commitMailSend(submit);
    const auto sent = continued.state()->mail->pending.front();
    require(sent.mailbox == assignment.contact && sent.afterIncoming == 0 && sent.draft.attachment == reply.attachment &&
            continued.state()->missions.size() == 1, "Personal mail lost its payload or completed on Send");
    continued.save(storage, content);

    auto personalOpening = prepareSession(storage, content, profile, {});
    GameSession personal; personal.publish(personalOpening, content);
    require(personal.state()->mail->pending == std::vector{sent}, "Reload changed the admitted personal submission");
    personal.state()->date = personal.state()->worldNextUpdate + 1;
    const auto balance = personal.state()->account.balance;
    auto deliveredReply = personal.prepareWorldUpdate();
    require(deliveredReply.completedMissions() == 1, "Saved submission did not settle at the named Agent");
    personal.commitSecurity(deliveredReply);
    require(personal.state()->missions.empty() && personal.state()->mail->pending.empty() &&
            personal.state()->account.balance == balance + 101, "Personal mail publication lost the mission settlement");
    campaignMailFallback(content, known, selected);
    arunmorRevelationSubmissions(content, known);
    arunmorPurchaseWithOrdinaryClaim(content, known);
    unassignedArcReplyAfterReload(content, known);
    actFourClaimOrder(content, known, root / "act-four-claim-order");
    namedCampaignDelivery(content, known);
    leaderReplyAfterReload(content, known);
    campaignReplies(content, selected("plot-reply"), selected("plot-reply-error"), known, root / "campaign");
    campaignReplies(content, selected("tracer-reply"), selected("tracer-reply-error"), known, root / "campaign-tracer", ReplyEvidence::Tracer);
    campaignReplies(content, selected("attachment-reply"), selected("attachment-reply-error"), known,
                    root / "campaign-attachment", ReplyEvidence::Attachment);
    campaignSpecials(selected("special-campaign"), selected("special-campaign-error"), known, root / "campaign-special");
    campaignInfectionEffects(selected("infection-effects"), known);
    campaignInfection(selected("infection-objective"), selected("infection-objective-error"), known,
                      root / "campaign-infection-save");
    campaignNotice(selected("campaign-notice"), known, root / "campaign-notice-save");
    campaignBoard(selected("special-board"), known, root / "campaign-board");
    std::cout << "Notice delivery, saved Player claims, named mission mail, rollback and restart passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4 && (argc != 5 || fs::path(argv[4]) != "survey")) return 2;
        run(argv[1], argv[2], argv[3], argc == 5);
        return 0;
    }
    catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
