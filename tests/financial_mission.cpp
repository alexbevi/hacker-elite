// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/financial_mission.h"
#include "scripts/program.h"
#include "financial_world_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <atomic>
#include <fstream>
#include <iostream>
#include <map>
#include <source_location>

namespace {
using namespace HackerElite;
using Outcome = FinancialMissionOutcome;
namespace fs = std::filesystem;
std::string stage;
ContentSet loadContent(const IcuData &icu, const fs::path &base, const fs::path &root,
                       std::string_view replacement = {}) {
    std::vector<fs::path> paths{base, root / "opening"};
    if (!replacement.empty())
        paths.push_back(root / replacement);
    return ContentSet::load(paths, &icu);
}
void require(bool value, std::string_view why) {
    if (!value)
        throw std::runtime_error(std::string(why));
}
template <class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try {
        operation();
    } catch (const std::exception &error) {
        require(std::string_view(error.what()).find("financial-private-marker") == std::string_view::npos,
                "Financial failure disclosed private text");
        return;
    }
    throw std::runtime_error("Expected rejection at line " + std::to_string(at.line()));
}
auto files(const fs::path &home) {
    std::map<fs::path, std::string> result;
    for (const auto &entry : fs::directory_iterator(home))
        if (entry.is_regular_file()) {
            std::ifstream input(entry.path(), std::ios::binary);
            result.emplace(entry.path().filename(), std::string(std::istreambuf_iterator<char>(input), {}));
        }
    return result;
}
void predicates(const IcuData &icu, const ContentSet &content, const fs::path &base, const fs::path &root) {
    stage = "predicates";
    SessionMission mission;
    mission.id = 41;
    mission.type = 3;
    mission.target = Test::companyInternal;
    mission.contact = "contact@Fixture";
    mission.financialQuery = SessionFinancialQuery{50, FinancialQueryMode::Balance};
    const MissionClaim claim{41, "Financial claim"};
    SessionDraft mail{mission.contact, "Ignored", "Financial claim\n-200", {}, {claim}};
    const std::optional<FinancialMissionValues> account{{-200, 3000}};
    struct Vector {
        std::int32_t balance, loan;
        FinancialQueryMode mode;
        std::string body;
        Outcome expected;
    };
    const std::vector<Vector> vectors{
        {-200, 3000, FinancialQueryMode::Balance, "-200", Outcome::Completed},
        {-200, 3000, FinancialQueryMode::Balance, "200", Outcome::Inaccurate},
        {-200, 3000, FinancialQueryMode::Balance, "-2000", Outcome::Completed},
        {-200, 3000, FinancialQueryMode::Balance, "-0200", Outcome::Inaccurate},
        {100, 7, FinancialQueryMode::Balance, "1000", Outcome::Completed},
        {100, 7, FinancialQueryMode::Balance, "-100", Outcome::Completed},
        {100, 7, FinancialQueryMode::Balance, "+100", Outcome::Completed},
        {100, 7, FinancialQueryMode::Balance, "1 00", Outcome::Inaccurate},
        {0, 7, FinancialQueryMode::Balance, "2010", Outcome::Completed},
        {0, 7, FinancialQueryMode::Balance, "zero", Outcome::Inaccurate},
        {INT32_MIN, 7, FinancialQueryMode::Balance, "-2147483648", Outcome::Completed},
        {INT32_MIN, 7, FinancialQueryMode::Balance, "2147483648", Outcome::Inaccurate},
        {INT32_MAX, 7, FinancialQueryMode::Balance, "21474836470", Outcome::Completed},
        {-200, 3000, FinancialQueryMode::Loan, "-200", Outcome::Inaccurate},
        {-200, 3000, FinancialQueryMode::Loan, "30000", Outcome::Completed},
        {100, -7, FinancialQueryMode::Loan, "-7", Outcome::Completed},
        {100, -7, FinancialQueryMode::Loan, "7", Outcome::Inaccurate},
        {100, 0, FinancialQueryMode::Loan, "2010", Outcome::Completed},
    };
    for (const auto &v : vectors) {
        auto m = mission;
        m.financialQuery->mode = v.mode;
        auto input = mail;
        input.body = claim.description + '\n' + v.body;
        require(evaluateFinancialMission(content, m, input, claim,
                                         FinancialMissionValues{v.balance, v.loan}) == v.expected,
                "Independent signed decimal substring vector differs");
    }
    require(evaluateFinancialMission(content, mission, mail, claim, {}) == Outcome::Unsupported,
            "Missing account became incomplete or success");
    auto unmatched = mail;
    unmatched.to = "CONTACT@Fixture";
    require(evaluateFinancialMission(content, mission, unmatched, claim, {}) == Outcome::Unmatched,
            "Recipient acquired case folding or queried an unrelated account");
    unmatched = mail;
    unmatched.body = "financial claim\n-200";
    require(evaluateFinancialMission(content, mission, unmatched, claim, account) == Outcome::Unmatched,
            "Captured description lost its exact match");
    auto attached = mail;
    attached.body = claim.description;
    attached.attachment = FileData{"-200", 1, 1, 0, 0, 1, 0};
    require(evaluateFinancialMission(content, mission, attached, claim, account) == Outcome::Inaccurate,
            "Attachment supplied a numeric body answer");
    require(evaluateFinancialMission(content, mission, mail, claim, FinancialMissionValues{-321, 3000}) ==
                Outcome::Inaccurate,
            "A fresh query reused an earlier immutable answer");
    const auto selected = [&](std::string_view name) { return loadContent(icu, base, root, name); };
    for (const auto name : {"fresh", "observations"}) {
        const auto replacement = selected(name);
        for (unsigned i = 0; i < 2; ++i)
            require(evaluateFinancialMission(replacement, mission, mail, claim, account) ==
                        Outcome::Completed,
                    "Fresh selected VM or scoped observations differ");
    }
    auto customMail = mail;
    customMail.body = "Financial claim\nLua approved";
    require(
        evaluateFinancialMission(selected("custom"), mission, customMail, claim, {}) == Outcome::Completed &&
            evaluateFinancialMission(selected("reject"), mission, mail, claim, account) == Outcome::Rejected,
        "Replacement predicate fell back to default facts");
    for (const auto name :
         {"feature", "schema", "signature", "extra-export", "no-gameplay", "module", "module-host",
          "invalid", "type", "arity", "mutation", "utf8", "large",
          "old-feature", "ascii-utf8", "ascii-nul", "ascii-large"})
        rejects([&] { evaluateFinancialMission(selected(name), mission, mail, claim, account); });
    rejects([&] { evaluateFinancialMission(selected("missing"), mission, mail, claim, {}); });
    for (const auto &[name, reason] : std::vector<std::pair<std::string, ScriptFailure>>{
             {"failure", ScriptFailure::Runtime}, {"budget", ScriptFailure::Instructions},
             {"host-budget", ScriptFailure::HostCalls}}) {
        bool caught = false;
        try {
            evaluateFinancialMission(selected(name), mission, mail, claim, account);
        } catch (const ScriptError &error) {
            caught = error.reason == reason &&
                     std::string_view(error.what()).find("financial-private-marker") == std::string_view::npos;
        }
        require(caught, "Financial query lost its safe provider failure category");
    }
    bool cancelled = false;
    try {
        evaluateFinancialMission(content, mission, mail, claim, account, std::make_shared<std::atomic_bool>(true));
    } catch (const ScriptError &error) {
        cancelled = error.reason == ScriptFailure::Cancelled;
    }
    require(cancelled, "Financial query lost cancellation category");
    auto bad = mission;
    bad.financialQuery->mode = static_cast<FinancialQueryMode>(3);
    rejects([&] { evaluateFinancialMission(content, bad, mail, claim, account); });
    bad = mission;
    bad.financialQuery.reset();
    rejects([&] { evaluateFinancialMission(content, bad, mail, claim, account); });
    bad = mission;
    bad.type = 4;
    rejects([&] { evaluateFinancialMission(content, bad, mail, claim, account); });
    auto wrongClaim = claim;
    ++wrongClaim.mission;
    rejects([&] { evaluateFinancialMission(content, mission, mail, wrongClaim, account); });
    auto trace = mission;
    trace.financialQuery = SessionFinancialQuery{50, FinancialQueryMode::TraceTransfer, "Élodie SMITH"};
    for (const auto &[answer, expected] : std::vector<std::pair<std::string, Outcome>>{
             {"ÉLODIE smith", Outcome::Completed}, {"prefix Élodie SMITH suffix", Outcome::Completed},
             {"élodie smith", Outcome::NotResponsible}, {"Élodie SMIT", Outcome::NotResponsible},
             {"Someone Else -200", Outcome::NotResponsible}}) {
        auto input = mail;
        input.body = claim.description + '\n' + answer;
        require(evaluateFinancialMission(content, trace, input, claim, account) == expected,
                "Trace receiver substring or ASCII-only folding differs");
        require(evaluateFinancialMission(selected("trace-observations"), trace, input, claim, account) == expected,
                "Selected trace observations or native comparison host differ");
    }
    auto correctTrace = mail;
    correctTrace.body += "\nÉLODIE smith";
    require(evaluateFinancialMission(content, trace, correctTrace, claim, {}) == Outcome::Unsupported &&
                evaluateFinancialMission(content, trace, unmatched, claim, {}) == Outcome::Unmatched &&
                evaluateFinancialMission(selected("custom"), trace, customMail, claim, {}) == Outcome::Completed,
            "Trace skipped source lookup, claim matching or selected custom missing-fact policy");
    for (const auto &name : std::vector<std::string>{"", std::string(64, 'A'), std::string(62, 'A') + "é",
                                                    std::string(1, char(255)), std::string("A\0B", 3)}) {
        auto badTrace = trace;
        badTrace.financialQuery->receiver = name;
        rejects([&] { evaluateFinancialMission(content, badTrace, correctTrace, claim, account); });
    }
    trace.financialQuery->receiver = std::string(61, 'A') + "é";
    correctTrace.body = claim.description + '\n' + std::string(61, 'a') + "é";
    require(evaluateFinancialMission(content, trace, correctTrace, claim, account) == Outcome::Completed,
            "Complete 63-byte UTF-8 receiver was truncated or rejected");
    for (const auto mode : {FinancialQueryMode::Balance, FinancialQueryMode::Loan}) {
        auto invalid = mission;
        invalid.financialQuery->mode = mode;
        invalid.financialQuery->receiver = "Unexpected";
        rejects([&] { evaluateFinancialMission(content, invalid, mail, claim, account); });
    }
    std::cout << vectors.size()
              << " financial substring vectors, selected predicates and failure boundaries passed\n";
}
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession game;
    Fixture(const ContentSet &selected, const fs::path &directory, bool restart = false,
            std::function<void(SessionState &)> configure = {})
        : content(selected), home(directory), profile{{"Agent", "financial-private-marker"},
                                                      {3, true},
                                                      OnboardingProfile::Stage::GatewaySelected,
                                                      captureOnboardingIdentity(content)} {
        fs::create_directory(home);
        const OnboardingProfiles profiles(home);
        if (restart)
            require(profiles.load("Agent", profile).succeeded(), "Cannot restore financial claim profile");
        else {
            require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
                    "Cannot create financial claim profile");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        const auto stored = restart ? SessionStorage(home).load(profile, content) : std::nullopt;
        auto opening = prepareSession(SessionStorage(home), content, profile, [&](auto token) {
            auto state =
                createSession(content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                              SessionRandom(12345), token);
            state.account.number = 50;
            state.codes.clear();
            Test::addFinancialWorld(state);
            Test::useCompanyMission(state);
            auto &mission = state.missions.front();
            mission.type = 3;
            mission.data.clear();
            mission.displayFile.clear();
            mission.details.arguments["target_file"] = std::string{};
            mission.financialQuery = SessionFinancialQuery{50, FinancialQueryMode::Balance};
            mission.difficulty = 5;
            if (configure)
                configure(state);
            return state;
        });
        game.publish(opening, content);
        game.state()->bootComplete = true;
        if (restart)
            require(stored && record() == stored->record && !game.state()->connected &&
                        !game.remotePrincipal() && game.tasks()->snapshot().empty(),
                    "Fresh-process restore altered financial objectives, world or transient state");
    }
    std::vector<std::uint8_t> record() { return encodeSessionRecord(*game.state(), content); }
    void send(std::string answer) {
        const auto &mission = game.state()->missions.front();
        const auto description = formatSessionText(content, "en", mission.description);
        SessionDraft draft{mission.contact,
                           "Ignored",
                           description + '\n' + std::move(answer),
                           {},
                           {{mission.id, description}}};
        auto sent = game.prepareMailSend(std::move(draft), "en");
        require(sent.outcome() == MailAdmission::Queued, "Financial claim was not deferred");
        game.commitMailSend(sent);
    }
    void due() { game.state()->date = game.state()->worldNextUpdate + 1; }
    void money(std::int32_t balance, std::int32_t loan) {
        auto &bank = game.state()->financial->banks.front().accounts;
        auto entries = bank.entries();
        auto &owned =
            std::get<OwnedFinancialAccount>(std::ranges::find(entries, 50, &FinancialAccount::number)->value);
        owned.balance = balance;
        owned.loan = loan;
        bank = FinancialBank::restore(std::move(entries), bank.previousNumber());
    }
};
void complete(Fixture &f, std::int32_t amount) {
    const auto before = f.record();
    const auto finance = f.game.state()->account;
    const auto financial = f.game.state()->financial;
    const auto score = f.game.state()->mail->uplinkScore, neuro = f.game.state()->mail->neuromancerScore;
    auto result = f.game.prepareWorldUpdate();
    require(f.record() == before && result.completedMissions() == 1 && result.state().missions.empty() &&
                result.state().mail->pending.empty() &&
                result.state().account.balance == finance.balance + amount &&
                result.state().mail->uplinkScore == score + 5 &&
                result.state().mail->neuromancerScore == neuro &&
                result.state().account.logs.size() == finance.logs.size() + (amount ? 1 : 0) &&
                result.state().financial == financial &&
                result.state().findHost(Test::companyInternal)->display == 0,
            "Financial completion changed an account, used wrong rewards or published early");
    f.game.commitSecurity(result);
    rejects([&] { f.game.commitSecurity(result); });
    require(std::ranges::any_of(f.game.state()->messages,
                                [&](const auto &m) {
                                    return formatSessionText(f.content, "en", m.subject) ==
                                           "Mission completed";
                                }),
            "Financial completion response missing");
}
void integration(const IcuData &icu, const ContentSet &content, const fs::path &base, const fs::path &root,
                 bool restart) {
    for (const auto &name : std::vector<std::string>{"default", "custom"}) {
        stage = name;
        const auto selected =
            name == "default" ? content : ContentSet::load({base, root / "opening", root / "custom", root / "reward"}, &icu);
        Fixture f(selected, root / (name + "-profiles"), restart);
        if (restart) {
            complete(f, name == "default" ? 101 : 118);
            continue;
        }
        f.send(name == "default" ? "-200" : "wrong");
        f.money(-321, 7001);
        f.due();
        const auto before = f.record();
        const auto finance = f.game.state()->account;
        auto inaccurate = f.game.prepareWorldUpdate();
        require(f.record() == before && inaccurate.completedMissions() == 0 &&
                    inaccurate.state().missions.size() == 1 && inaccurate.state().mail->pending.empty() &&
                    inaccurate.state().account == finance &&
                    formatSessionText(selected, "en", inaccurate.state().messages.back().body)
                            .find("not accurate") != std::string::npos,
                "Deferred query froze its numeric answer, paid an inaccurate claim or lost retry text");
        f.game.commitSecurity(inaccurate);
        f.send(name == "default" ? "-321" : "Lua approved");
        f.due();
        f.game.save(SessionStorage(f.home), selected);
    }
    if (restart) {
        stage = "reselected";
        const auto changed = loadContent(icu, base, root, "deny");
        Fixture f(changed, root / "default-profiles", true);
        const auto before = f.record();
        const auto disk = files(f.home);
        auto result = f.game.prepareWorldUpdate();
        require(f.record() == before && result.completedMissions() == 0 &&
                    result.state().missions.size() == 1 && result.state().mail->pending.empty(),
                "Saved claim ignored the selected replacement predicate");
        f.game.commitSecurity(result);
        require(files(f.home) == disk, "Changed-provider continuation wrote storage");
        std::cout << "Fresh-process default/custom financial claims and changed-rule continuation preserved "
                     "saved records\n";
        return;
    }
    for (const auto status : {0, 1, 2, 4})
        for (const auto mode : {FinancialQueryMode::Balance, FinancialQueryMode::Loan,
                                FinancialQueryMode::TraceTransfer}) {
            stage = "payments";
            Fixture f(content,
                      root / ("payment-" + std::to_string(status) + "-" +
                              std::to_string(static_cast<unsigned>(mode)) + "-profiles"),
                      false, [&](auto &s) {
                          s.missions.front().paymentStatus = status;
                          s.missions.front().financialQuery->mode = mode;
                          if (mode == FinancialQueryMode::TraceTransfer)
                              s.missions.front().financialQuery->receiver = "Captured Name";
                      });
            f.send(mode == FinancialQueryMode::Balance ? "-200"
                   : mode == FinancialQueryMode::Loan ? "3000" : "captured NAME");
            f.due();
            complete(f, status == 0 ? 101 : status == 1 ? 50 : 0);
        }
    stage = "stale";
    Fixture stale(content, root / "stale-profiles");
    stale.send("-200");
    stale.due();
    auto pending = stale.game.prepareWorldUpdate();
    stale.money(-321, 3000);
    const auto changed = stale.record();
    rejects([&] { stale.game.commitSecurity(pending); });
    require(stale.record() == changed, "Stale financial outcome published old rewards");
    auto retry = stale.game.prepareWorldUpdate();
    require(retry.completedMissions() == 0 && retry.state().missions.size() == 1,
            "Retry reused the stale account answer");
    stale.game.commitSecurity(retry);
    stage = "late";
    const auto late = loadContent(icu, base, root, "late");
    Fixture broken(late, root / "late-profiles", false, [](auto &s) {
        auto m = s.missions.front();
        s.missionBoard->nextMissionId = 4;
        for (unsigned id : {2, 3}) {
            m.id = id;
            m.financialQuery = SessionFinancialQuery{id == 3 ? 3 : 50, FinancialQueryMode::TraceTransfer, "Captured"};
            s.missions.push_back(m);
        }
    });
    broken.send("-200");
    broken.due();
    const auto original = broken.record();
    const auto disk = files(broken.home);
    rejects([&] { broken.game.prepareWorldUpdate(); });
    require(broken.record() == original && files(broken.home) == disk,
            "Late predicate failure retained an earlier reward, queue mutation or save");
    stage = "missing";
    Fixture missing(content, root / "missing-profiles", false,
                    [](auto &s) { s.missions.front().financialQuery->account = 99; });
    missing.send("99");
    missing.due();
    const auto absent = missing.record();
    rejects([&] { missing.game.prepareWorldUpdate(); });
    require(missing.record() == absent, "Missing account fabricated a retry response or consumed work");
    stage = "abandon";
    Fixture abandoned(content, root / "abandon-profiles");
    const auto accepted = abandoned.record();
    const auto account = abandoned.game.state()->account;
    const auto neuro = abandoned.game.state()->mail->neuromancerScore;
    auto removal = abandoned.game.prepareMissionAbandonment(abandoned.game.state()->missions.front().id);
    require(abandoned.record() == accepted && removal.outcome() == MailAdmission::MissionAbandoned &&
                removal.state().missions.empty() && removal.state().account == account &&
                removal.state().mail->neuromancerScore == neuro,
            "Financial abandonment changed money/moral score or published early");
    abandoned.game.commitMailSend(removal);
    std::cout << "Deferred financial values, retry, payments, zero moral delta, stale/late rollback and "
                 "saved candidates passed\n";
}
void traceIntegration(const IcuData &icu, const ContentSet &content, const fs::path &base,
                      const fs::path &root, bool restart) {
    for (const auto &name : std::vector<std::string>{"trace-default", "trace-custom"}) {
        stage = name;
        const bool custom = name == "trace-custom";
        const auto selected = custom ? ContentSet::load({base, root / "opening", root / "custom", root / "reward"}, &icu) : content;
        Fixture f(selected, root / (name + "-profiles"), restart, [](auto &state) {
            state.missions.front().financialQuery =
                SessionFinancialQuery{50, FinancialQueryMode::TraceTransfer, "Captured Élodie"};
        });
        require(f.game.state()->missions.front().financialQuery->receiver == "Captured Élodie",
                "Restored trace objective lost its immutable captured name");
        if (restart) {
            complete(f, custom ? 118 : 101);
            continue;
        }
        f.send("Other Person");
        f.due();
        const auto before = f.record();
        const auto money = f.game.state()->account;
        const auto financial = f.game.state()->financial;
        auto retry = f.game.prepareWorldUpdate();
        require(f.record() == before && retry.completedMissions() == 0 &&
                    retry.state().missions.size() == 1 && retry.state().mail->pending.empty() &&
                    retry.state().account == money && retry.state().financial == financial &&
                    formatSessionText(selected, "en", retry.state().messages.back().body).find(
                        custom ? "not accurate" : "that person is not responsible") != std::string::npos,
                "Trace failure paid, consumed the assignment, changed accounts or lost its response");
        f.game.commitSecurity(retry);
        f.send(custom ? "Lua approved" : "prefix captured ÉLODIE suffix");
        f.due();
        f.game.save(SessionStorage(f.home), selected);
    }
    if (restart) {
        stage = "trace-reselected";
        const auto changed = loadContent(icu, base, root, "deny");
        Fixture f(changed, root / "trace-default-profiles", true);
        const auto before = f.record();
        const auto disk = files(f.home);
        auto outcome = f.game.prepareWorldUpdate();
        require(f.record() == before && outcome.completedMissions() == 0 && outcome.state().missions.size() == 1 &&
                    outcome.state().mail->pending.empty() && outcome.state().financial == f.game.state()->financial,
                "Saved trace claim bypassed its selected current predicate");
        f.game.commitSecurity(outcome);
        require(files(f.home) == disk, "Trace continuation rewrote storage");
        return;
    }
    stage = "trace-missing";
    Fixture missing(content, root / "trace-missing-profiles", false, [](auto &state) {
        state.missions.front().financialQuery = SessionFinancialQuery{99, FinancialQueryMode::TraceTransfer, "Captured"};
    });
    missing.send("captured");
    missing.due();
    const auto absent = missing.record();
    rejects([&] { missing.game.prepareWorldUpdate(); });
    require(missing.record() == absent, "Trace with missing source became a completed claim");
    stage = "trace-stale";
    Fixture stale(content, root / "trace-stale-profiles", false, [](auto &state) {
        state.missions.front().financialQuery = SessionFinancialQuery{50, FinancialQueryMode::TraceTransfer, "Captured"};
    });
    stale.send("CAPTURED");
    stale.due();
    auto prepared = stale.game.prepareWorldUpdate();
    stale.game.state()->missions.front().financialQuery->receiver = "Replacement";
    const auto changed = stale.record();
    rejects([&] { stale.game.commitSecurity(prepared); });
    require(stale.record() == changed, "Stale captured trace objective published a reward");
    const auto retry = stale.game.prepareWorldUpdate();
    require(retry.completedMissions() == 0 && retry.state().missions.size() == 1,
            "Retry reused an obsolete captured receiver");
}
void authoring(const IcuData &icu, const ContentSet &content, const fs::path &base, const fs::path &root) {
    stage = "authoring";
    Fixture f(content, root / "authoring-profiles");
    auto state = *f.game.state();
    state.missionBoard.reset();
    state.worldSchedule.reset();
    const auto original = encodeSessionRecord(state, content);
    const auto selected = loadContent(icu, base, root, "board");
    auto prepared = prepareMissionBoard(selected, state);
    require(encodeSessionRecord(state, content) == original && prepared.missionBoard->offers.size() == 2 &&
                prepared.missionBoard->offers[0].mission.financialQuery ==
                    SessionFinancialQuery{50, FinancialQueryMode::Balance} &&
                prepared.missionBoard->offers[1].mission.financialQuery ==
                    SessionFinancialQuery{50, FinancialQueryMode::Loan},
            "Lua financial authoring changed the source or lost typed objectives");
    const auto traceContent = loadContent(icu, base, root, "board-trace");
    const auto traceBoard = prepareMissionBoard(traceContent, state);
    require(traceBoard.missionBoard->offers.size() == 1 &&
                traceBoard.missionBoard->offers.front().mission.financialQuery ==
                    SessionFinancialQuery{50, FinancialQueryMode::TraceTransfer, "Élodie SMITH"},
            "Lua trace authoring lost the captured receiver");
    require(MissionBoardRule(traceContent).admit(10, traceBoard.missionBoard->offers.front()).outcome ==
                MissionAdmissionOutcome::Accepted, "Lua-authored trace offer was not admissible");
    MissionBoardRule admission(selected);
    for (const auto &offer : prepared.missionBoard->offers)
        require(admission.admit(10, offer).outcome == MissionAdmissionOutcome::Accepted,
                "Default admission rejected a supported Lua-authored financial objective");
    for (const auto name :
         {"board-missing", "board-mode", "board-duplicate", "board-number", "board-phase",
          "board-trace-empty", "board-trace-long", "board-trace-utf8", "board-trace-nul",
          "board-trace-duplicate", "board-trace-number", "board-trace-phase", "board-trace-wrong-type"}) {
        rejects([&] { prepareMissionBoard(loadContent(icu, base, root, name), state); });
        require(encodeSessionRecord(state, content) == original,
                "Invalid Lua financial objective changed source state");
    }
    std::cout << "Lua-authored Balance/Loan offers and objective publication rollback passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 4 && argc != 5)
            return 2;
        IcuData icu(argv[1]);
        const fs::path base = argv[2], root = argv[3];
        const auto content = loadContent(icu, base, root);
        if (argc == 4) {
            predicates(icu, content, base, root);
            authoring(icu, content, base, root);
        }
        integration(icu, content, base, root, argc == 5);
        traceIntegration(icu, content, base, root, argc == 5);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Financial " << stage << ": " << e.what() << '\n';
        return 1;
    }
}
