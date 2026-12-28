// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <algorithm>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr std::string_view target = "128.185.0.4";
void require(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }
template<class F> void rejects(F f) {
    try { f(); } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("record-delivery-private-marker") == std::string_view::npos,
                "Provider failure leaked private text"); return;
    }
    throw std::runtime_error("Expected record-mission rejection");
}
auto files(const fs::path &root) {
    std::map<fs::path, std::vector<std::uint8_t>> result;
    for (const auto &p : fs::recursive_directory_iterator(root))
        if (p.is_regular_file()) result[p.path().lexically_relative(root)] = Detail::readFile(p.path(), maxSessionRecordBytes);
    return result;
}
void write(const fs::path &path, const std::vector<std::uint8_t> &bytes) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char *>(bytes.data()), bytes.size()); out.close();
    require(!out.fail(), "Cannot write record-mission expectation");
}
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
    Fixture(const ContentSet &c, const fs::path &path, bool restore = false) : content(c), home(path) {
        if (restore) require(OnboardingProfiles(home).load("Agent", profile).succeeded(), "Cannot read record-mission profile");
        else {
            fs::create_directory(home);
            profile = {{"Agent", "record-delivery-private-marker"}, {3,true}, OnboardingProfile::Stage::GatewaySelected,
                       captureOnboardingIdentity(content)};
            OnboardingProfiles profiles(home);
            require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create record-mission profile");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        auto opening = prepareSession(SessionStorage(home), content, profile, [&](ScriptCancellation cancellation) {
            auto state = createSession(content, profile, Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345), cancellation);
            state.companyWorld = SessionCompanyWorld{{{"Uplink","","",1,5,0,0,false}},
                {{std::string(target),"Fixture records","Uplink",{0,35,3,{}},90,true,true,{}}}};
            auto &bank = state.companyWorld->computers.front().records;
            bank.append({{"Name","Zoë Person"},{"University","None"},{"IQ","172"},{"Other","Preserve"}});
            state.uplinkRating = 5; state.creditRating = 5; state.mail->uplinkScore = 35;
            state.neuromancerRating = 5; state.mail->neuromancerScore = 0;
            return state;
        });
        session.publish(opening, content); session.state()->bootComplete = true;
    }
    RecordBank &bank() { return session.state()->companyWorld->computers.front().records; }
    SessionDraft draft() const {
        const auto &mission = session.state()->missions.front();
        return {mission.contact,"Ignored subject","Reply\n" + formatSessionText(content,"en",mission.description),{},{}};
    }
    void send(const SessionDraft &draft) {
        const auto before = session.state()->missions;
        auto result = session.prepareMailSend(draft,"en");
        require(result.outcome() == MailAdmission::Queued && result.state().missions == before,
                "Record claim required an attachment or completed during Send");
        session.commitMailSend(result);
    }
    void due() { auto &state = *session.state(); state.date = std::max(state.date,state.worldNextUpdate) + 1; }
    void authenticate() {
        auto route = session.prepareConnection({"127.0.0.1","128.185.0.8"},true,content); session.commitConnection(route);
        auto grant = session.prepareAuthentication("Agent","record-delivery-private-marker");
        require(grant.has_value(), "Cannot authenticate for record-offer admission"); session.commitAuthentication(*grant);
    }
};
void completed(const SessionState &before, const SessionState &after, int amount, int neuro) {
    require(after.missions.empty() && after.mail->pending.empty(), "Record completion retained its assignment or submission");
    require(after.account.balance == before.account.balance + amount &&
                after.account.logs.size() == before.account.logs.size() + 1,
            "Record completion changed the expected payment or receipt");
    if (after.mail->uplinkScore != before.mail->uplinkScore + 2 || after.mail->neuromancerScore != neuro)
        throw std::runtime_error("Record scores changed from " + std::to_string(before.mail->uplinkScore) + "/" +
                                 std::to_string(before.mail->neuromancerScore) + " to " +
                                 std::to_string(after.mail->uplinkScore) + "/" + std::to_string(after.mail->neuromancerScore));
    require(after.findComputer(target)->records == before.findComputer(target)->records &&
                after.gateway.files == before.gateway.files && after.randomSeed == before.randomSeed &&
            after.findHost(target)->display == before.findHost(target)->display,
            "Record completion changed its bank, unrelated files or RNG, or protected link");
}
void journey(const ContentSet &content, const fs::path &root, bool custom, bool restart) {
    const std::string name = custom ? "custom" : "default";
    Fixture f(content, root/(name+"-session"), restart);
    auto &s = f.session; auto &state = *s.state();
    if (restart) {
        const auto disk = files(f.home);
        auto result = s.prepareWorldUpdate();
        completed(state,result.state(),101,custom ? 17 : -5);
        require(encodeSessionRecord(result.state(),content) == Detail::readFile(root/(name+"-expected"), maxSessionRecordBytes),
                "Fresh-process record claim differs from uninterrupted evaluation");
        s.commitSecurity(result);
        require(files(f.home) == disk && !s.remotePrincipal(), "Restored claim wrote storage or resumed authority");
        return;
    }
    require(state.missions.front().recordChange == SessionRecordChange{"Zoë Person","University","Physics","Class 1"} &&
            state.missions.front().contactTerms->maximumPayment == 111 &&
            !state.missions.front().details.arguments.contains("target_file"), "Lua assignment lost typed objectives or authored Contact facts");
    const auto draft = f.draft();
    if (!custom) {
        f.send(draft); f.due();
        const auto original = encodeSessionRecord(state,content);
        auto incomplete = s.prepareWorldUpdate();
        require(incomplete.completedMissions() == 0 && incomplete.state().missions == state.missions &&
                incomplete.state().account == state.account && incomplete.state().mail->pending.empty() &&
                incomplete.state().messages.back().body.key == "hacker-elite:mail.incomplete.not-changed" &&
                encodeSessionRecord(state,content) == original, "Incomplete record claim lost retry state or published early");
        require(formatSessionText(content,"en",incomplete.state().messages.back().body) ==
                "You haven't changed the data yet\n\nTHIS IS AN AUTOMATED RESPONSE.  PLEASE DO NOT REPLY.", "Record failure reply differs from native bytes");
        s.commitSecurity(incomplete);
    }
    f.send(draft);
    if (!custom) f.bank().setField(1,"University","Physics, Class 1");
    f.due(); s.save(SessionStorage(f.home),content);
    const auto disk = files(f.home);
    const auto original = encodeSessionRecord(state,content);
    { auto dropped = s.prepareWorldUpdate(); require(dropped.completedMissions() == 1, "Record candidate did not complete"); }
    require(files(f.home) == disk && encodeSessionRecord(state,content) == original, "Dropped record completion published state");
    auto result = s.prepareWorldUpdate(); auto duplicate = s.prepareWorldUpdate();
    completed(state,result.state(),101,custom ? 17 : -5);
    write(root/(name+"-expected"),encodeSessionRecord(result.state(),content));
    s.commitSecurity(result); rejects([&] { s.commitSecurity(duplicate); });
    const auto paid = state.account;
    f.send(draft); f.due(); auto again = s.prepareWorldUpdate();
    require(again.completedMissions() == 0 && again.state().account == paid &&
            again.state().mail->neuromancerScore == (custom ? 17 : -5), "Removed record mission paid twice");
    s.commitSecurity(again); require(files(f.home) == disk, "Record claim implicitly saved storage");
}
void failures(const ContentSet &content, const ContentSet &broken, const ContentSet &rewardError, const fs::path &root) {
    for (const auto mode : {"computer","record","provider","reward","stale","field"}) {
        const auto &selection = std::string_view(mode) == "provider" ? broken : std::string_view(mode) == "reward" ? rewardError : content;
        Fixture f(selection,root/(std::string("failure-")+mode));
        f.bank().setField(1,"University","Physics, Class 1");
        if (std::string_view(mode) == "computer") f.session.state()->companyWorld->computers.clear();
        if (std::string_view(mode) == "record") f.bank().erase(1);
        if (std::string_view(mode) == "field") f.bank().eraseField(1,"University");
        f.send(f.draft()); f.due();
        const auto before = encodeSessionRecord(*f.session.state(),selection);
        const auto disk = files(f.home);
        if (std::string_view(mode) == "stale") {
            auto candidate = f.session.prepareWorldUpdate(); f.bank().setField(1,"University","Newer edit");
            const auto newer = encodeSessionRecord(*f.session.state(),selection);
            rejects([&] { f.session.commitSecurity(candidate); });
            require(encodeSessionRecord(*f.session.state(),selection) == newer, "Stale completion overwrote a newer record");
            auto retry = f.session.prepareWorldUpdate(); require(retry.completedMissions() == 0, "Stale retry reused old bank observations");
        } else if (std::string_view(mode) == "field") {
            auto candidate = f.session.prepareWorldUpdate();
            require(candidate.completedMissions() == 0 && candidate.state().missions.size() == 1,
                    "Missing objective field became success");
            require(encodeSessionRecord(*f.session.state(),selection) == before, "Field failure published before commit");
        } else {
            rejects([&] { f.session.prepareWorldUpdate(); });
            require(encodeSessionRecord(*f.session.state(),selection) == before, "Unsupported/failed record claim consumed queue or rewarded");
        }
        require(files(f.home) == disk, "Failed record completion wrote profiles");
    }
}
void offers(const ContentSet &content, const fs::path &root) {
    const auto reopenAndComplete = [&](Fixture &fixture, const SessionMission &assignment,
                                       int balance, int remainingPayment) {
        auto &game = fixture.session;
        auto local = game.prepareConnection({"127.0.0.1"}, false, content);
        game.commitConnection(local);
        game.save(SessionStorage(fixture.home), content);

        Fixture reopened(content, fixture.home, true);
        const auto &state = *reopened.session.state();
        require(state.missions == std::vector{assignment} && state.account.balance == balance &&
                    state.missionBoard->offers.empty() && !reopened.session.missionContactId(),
                "Restored record assignment lost its terms, payment or board state");
        reopened.bank().setField(1, "University", "Physics, Class 1");
        reopened.send(reopened.draft());
        reopened.due();
        auto done = reopened.session.prepareWorldUpdate();
        completed(state, done.state(), remainingPayment, -5);
        reopened.session.commitSecurity(done);
    };
    Fixture f(content,root/"offers"); auto &s = f.session; auto &state = *s.state();
    state.missions.clear(); f.authenticate();
    require(state.missionBoard && !state.missionBoard->offers.empty(), "Record fixture did not prepare its authored offer");
    const auto offered = state.missionBoard->offers.front().mission;
    const auto id = offered.id;
    auto start = s.prepareMissionContact(id,content);
    require(start.outcome() == MissionContactOutcome::Eligible, "Authored type-4 Contact was unavailable"); s.commitMissionContact(start);
    for (const auto question : {MissionContactQuestion::MoneyReason,MissionContactQuestion::Target}) {
        auto answer = s.prepareMissionContactQuestion(question);
        require(answer.replies().size() == 1 && formatSessionText(content,"en",answer.replies().front()) ==
                (question == MissionContactQuestion::MoneyReason ? "Authored money reason" : "Authored target information"),
                "Contact ignored Lua-authored record terms"); s.commitMissionContact(answer);
    }
    state.uplinkRating = 10; state.mail->uplinkScore = 220;
    for (const auto question : {MissionContactQuestion::MoreMoney,MissionContactQuestion::HalfUpfront}) {
        auto answer = s.prepareMissionContactQuestion(question); s.commitMissionContact(answer);
    }
    const auto balance = state.account.balance;
    auto agree = s.prepareMissionContactQuestion(MissionContactQuestion::Agree);
    require(agree.outcome() == MissionContactOutcome::Agreed && agree.state().missions.size() == 1 &&
            agree.state().missions.front().recordChange && agree.state().account.balance == balance + 55,
            "Negotiated record offer lost objective or native odd half payment"); s.commitMissionContact(agree);
    const auto negotiated = s.state()->missions.front();
    require(negotiated.id == id && negotiated.recordChange == offered.recordChange &&
                negotiated.contactTerms == offered.contactTerms && negotiated.payment == 111 && negotiated.paymentStatus == 1,
            "Contact changed authored record facts or lost the negotiated half advance");
    reopenAndComplete(f, negotiated, balance + 55, 55);
    Fixture automatic(content,root/"automatic"); automatic.session.state()->missions.clear(); automatic.authenticate();
    const auto automaticBalance = automatic.session.state()->account.balance;
    auto admission = automatic.session.prepareMissionAdmission(id,content);
    require(admission.outcome() == MissionAdmissionOutcome::Accepted && admission.state().missions == std::vector{offered} &&
                admission.state().account.balance == automaticBalance,
            "Automatic admission changed authored terms or paid an advance");
    automatic.session.commitMissionAdmission(admission);
    reopenAndComplete(automatic, offered, automaticBalance, offered.payment);
    Fixture abandon(content,root/"abandon");
    abandon.session.state()->missions.front().paymentStatus = 2;
    const auto account = abandon.session.state()->account;
    const auto bank = abandon.bank();
    auto failed = abandon.session.prepareMissionAbandonment(1);
    require(failed.state().missions.empty() && failed.state().account == account && failed.state().mail->uplinkScore == 31 &&
            failed.state().mail->neuromancerScore == 0 && failed.state().findComputer(target)->records == bank,
            "Record abandonment changed records, refunded payment or applied completion score"); abandon.session.commitMailSend(failed);
}
void offerExpiry(const ContentSet &content, const fs::path &root) {
    Fixture expiry(content, root / "record-expiry");
    auto &initial = *expiry.session.state();
    initial.missions.clear();
    auto &board = *initial.missionBoard;

    constexpr std::uint32_t day = 86400;
    constexpr std::uint32_t week = 7 * day;
    const auto deadline = initial.date;
    board.offers.front().date = deadline + 1 - 30 * day;
    const auto candidate = board.offers.front();
    auto survivor = candidate;
    survivor.mission.id = static_cast<std::uint32_t>(board.nextMissionId++);
    survivor.date = deadline - 40 * day;
    // Keep a separate first entry so the record offer is subject to expiry.
    board.offers.insert(board.offers.begin(), survivor);
    initial.loanInterestNext = deadline + 100 * week;
    for (auto &event : initial.worldSchedule->events)
        event.date = isStatelessPackEvent(event, "hacker-elite", "offer-expiry") ? deadline : *initial.loanInterestNext;
    std::ranges::sort(initial.worldSchedule->events, {}, [](const WorldEvent &event) {
        return std::pair{event.date, event.sequence};
    });
    const SessionStorage storage(expiry.home);
    expiry.session.save(storage, content);

    const auto advance = [](GameSession &game, std::uint32_t now) {
        auto &world = *game.state();
        world.date = now;
        world.worldNextUpdate = now - 1;
        auto update = game.prepareWorldUpdate();
        game.commitSecurity(update);
    };
    Fixture boundary(content, expiry.home, true);
    advance(boundary.session, deadline + 1);
    const auto &atCutoff = *boundary.session.state();
    require(atCutoff.missionBoard->offers == std::vector{survivor, candidate} &&
                Test::firstScheduledDeadline(*atCutoff.worldSchedule, WorldEventKind::OfferExpiry) == deadline + week,
            "The cutoff sweep changed the record offer or lost the next expiry");
    boundary.session.save(storage, content);

    Fixture later(content, expiry.home, true);
    const auto accountBefore = later.session.state()->account;
    advance(later.session, deadline + week + 1);
    const auto &after = *later.session.state();
    require(after.missionBoard->offers == std::vector{survivor} &&
                after.missions.empty() && after.account == accountBefore,
            "Scheduled expiry changed the wrong offer, assignment or account");
    later.session.save(storage, content);

    Fixture expired(content, expiry.home, true);
    expired.authenticate();
    const auto available = expired.session.prepareMissionAdmission(survivor.mission.id, content);
    require(available.outcome() == MissionAdmissionOutcome::Accepted, "The surviving offer was not admissible");
    bool missing = false;
    try {
        (void)expired.session.prepareMissionAdmission(candidate.mission.id, content);
    } catch (const std::invalid_argument &) {
        missing = true;
    }
    const auto &reopened = *expired.session.state();
    require(missing && reopened.missionBoard->offers == std::vector{survivor} &&
                reopened.missions.empty() && reopened.account == accountBefore,
            "Expired record offer remained admissible or changed unrelated state");
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    const IcuData icu(data);
    const auto load = [&](std::vector<fs::path> extra) { extra.insert(extra.begin(),base); return ContentSet::load(extra,&icu); };
    const auto content = load({root/"initial"});
    const auto custom = load({root/"initial",root/"predicates/custom",root/"rewards"});
    journey(content,root,false,restart); journey(custom,root,true,restart);
    if (restart) return;
    const auto broken = load({root/"initial",root/"predicates/failure"}), rewardError = load({root/"initial",root/"reward-error"});
    failures(content,broken,rewardError,root);
    const auto board = load({root/"initial",root/"board"}); offers(board,root);
    offerExpiry(board, root);
    for (const auto kind : {"initial","board"})
        for (const auto variant : {"missing-objective","duplicate-objective","duplicate-contact","duplicate-text",
                "phase-objective","unknown-id","long-record","contact-overflow","wrong-family","late-error","old-feature"})
            rejects([&] {
                const auto selected = load({root/(std::string(kind)+"-"+variant)});
                OnboardingProfile p{{"Agent","record-delivery-private-marker"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(selected)};
                createSession(selected,p,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
            });
    rejects([&] { load({root/"retired-mail"}); });
    std::cout << "Authored record missions/offers, retry/payment, Contact, expiry, abandonment and deferred rollback passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try { if (argc != 4 && argc != 5) return 2; run(argv[1],argv[2],argv[3],argc == 5); return 0; }
    catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
