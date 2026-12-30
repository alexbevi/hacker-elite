// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "generated_offer_expiry_fixture.h"
#include "generated_offer_fixture.h"
#include "generated_offer_npc_fixture.h"
#include "software_market_world_fixture.h"
#include "game/mission_generation.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
std::string stage;
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("financial-generation-private-marker") ==
                    std::string_view::npos,
                "Financial generator disclosed private diagnostics");
        return;
    }
    throw std::runtime_error("Expected financial generation rejection");
}
SessionState world(const ContentSet &content) {
    OnboardingProfile profile{{"Agent", "financial-generation-private-key"},
                              {3, true},
                              OnboardingProfile::Stage::GatewayConnected,
                              captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                               SessionRandom(12345));
    state.account.number = 50;
    state.codes.clear();
    Test::addFinancialWorld(state);
    state.companyWorld->computers[1].name = "Lua Financial Store é";
    state.generation = 1;
    state.validate(content);
    return state;
}
SessionState configure(SessionState state, const Json &test) {
    state.randomSeed = test.at("seed").get<std::uint32_t>();
    state.uplinkRating = test.at("rank").get<std::uint32_t>();
    auto &npc = state.companyWorld->computers[1];
    if (test.value("offline", false))
        npc.running = false;
    if (test.value("protected", false) || test.value("player_only", false))
        std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address)->targetable = false;
    if (test.value("closed", false))
        npc.externallyOpen = false;
    if (test.value("government", false)) {
        state.companyWorld->companies.push_back({"Government", "", {}, 0, 0, 0, 0, false});
        npc.company = "Government";
    }
    if (test.value("player_only", false) || test.value("two_banks", false))
        std::ranges::find(state.hosts, state.account.bank, &SessionHost::address)->targetable = true;
    if (test.value("lower_owner", false))
        state.population->people[0].name = "agent";
    if (test.value("alias_player", false)) state.population->people[0].name = "Agent";
    if (test.value("solvent", false)) {
        auto &bank = state.financial->banks[0].accounts;
        auto entries = bank.entries();
        for (auto &entry : entries) std::get<OwnedFinancialAccount>(entry.value).balance = 1000;
        bank = FinancialBank::restore(std::move(entries), bank.previousNumber());
    }
    if (test.value("extra_bank", false) || test.value("empty_extra_bank", false)) {
        auto &extra = state.companyWorld->computers[0];
        extra.security.type = 8;
        extra.name = "Second financial bank";
        extra.records = {};
        FinancialBank bank(99);
        if (test.value("extra_bank", false)) {
            for (const auto number : {"11", "88"})
                extra.records.append({{"Name", number}, {"Password", "private-extra"},
                                      {"Security", "3"}, {"Account Number", number}});
            bank.insert({11, OwnedFinancialAccount{9, 1000, 7, {}}});
            bank.insert({88, OwnedFinancialAccount{7, 1000, -9, {}}});
            state.financial->people[0].accounts.push_back({extra.address, 88});
            state.financial->people[1].accounts.push_back({extra.address, 11});
        }
        state.financial->banks.push_back({extra.address, std::move(bank)});
    }
    if (test.value("no_accounts", false)) {
        state.financial->banks[0].accounts = FinancialBank(999);
        npc.records = {};
        state.financial->people.clear();
    }
    if (test.value("phase", "") == "unknown")
        state.financial.reset();
    if (test.value("phase", "") == "empty")
        state.financial.emplace();
    return state;
}
Json summary(const SessionState &state, const ContentSet &content) {
    Json offers = Json::array();
    for (const auto &offer : state.missionBoard->offers) {
        const auto &m = offer.mission;
        require(m.type == 3 && m.financialQuery && !m.recordChange && m.contactTerms &&
                    m.contactTerms->moneyReason && m.contactTerms->targetInformation &&
                    !m.contactTerms->securityInformation && m.data.empty() && m.displayFile.empty() &&
                    m.links == std::vector<std::string>{m.target} &&
                    !m.details.arguments.contains("target_file"),
                "Financial offer lost its typed objective, Contact terms or link");
        const auto &query = *m.financialQuery;
        const auto account = state.financialAccount({m.target, query.account});
        require(account.has_value(), "Financial offer account missing");
        offers.push_back(
            {{"id", m.id},
             {"account", query.account},
             {"owner", account->owner},
             {"mode", financialQueryModeName(query.mode)},
             {"receiver", query.receiver ? Json(*query.receiver) : Json(nullptr)},
             {"difficulty", m.difficulty},
             {"payment", m.payment},
             {"minimum", offer.minimumRating},
             {"accept", offer.acceptRating},
             {"date", offer.date},
             {"maximum", m.contactTerms->maximumPayment},
             {"description", formatSessionText(content, "en", m.description)},
             {"public", formatSessionText(content, "en", offer.publicDetails)},
             {"details", formatSessionText(content, "en", m.details)},
             {"employer", formatSessionText(content, "en", m.employer)},
             {"target", m.target},
             {"contact", m.contact},
             {"money", formatSessionText(content, "en", *m.contactTerms->moneyReason)},
             {"target_info", formatSessionText(content, "en", *m.contactTerms->targetInformation)}});
    }
    const auto bytes = encodeSessionRecord(state, content);
    const auto wire = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    return {{"seed", std::get<std::uint32_t>(state.randomSeed.value())}, {"next", state.missionBoard->nextMissionId}, {"offers", offers},
            {"financial", wire["state"]["financial"]}};
}
void scheduledDecline(const ContentSet &content, const fs::path &root, const Json &test) {
    Resources resources;
    resources.load(root / "scheduled-resources", ResourceVariant::MacOS);
    const auto reader = resources.reader();
    const CompanyWorldSource source{
        [reader, &content] { return loadSessionMask(content, reader, true); },
        [reader](std::string_view key) { return reader.read(key); }};
    const auto home = root / ("financial-scheduled-" + test.at("name").get<std::string>());
    fs::create_directory(home);
    OnboardingProfile profile{{"Agent", "financial-generation-private-key"}, {3, true},
        OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)};
    OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
            "Cannot create financial schedule profile");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    const SessionStorage storage(home);
    auto fixture = configure(world(content), test);
    fixture.profile = profile;
    fixture.generation = 0;
    auto deadline = fixture.date;
    const auto later = deadline + 1000000;
    fixture.worldSchedule = WorldSchedule{};
    fixture.worldSchedule->missionDueEnabled = false;
    fixture.worldSchedule->insertPack(deadline, Test::basePackEvent("mission-generation"));
    for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::OfferExpiry,
                            WorldEventKind::SecurityReset, WorldEventKind::RecentHackCheck})
        fixture.worldSchedule->insertPack(later, Test::basePackEvent(worldEventKindName(kind)));
    fixture.loanInterestNext = later;
    storage.save(fixture, content);
    GameSession session;
    auto opening = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    session.publish(opening, content);
    auto &events = session.state()->worldSchedule->events;
    // Opening can restore other recurring phases on this older fixture.
    for (auto &event : events)
        if (!isStatelessPackEvent(event, "hacker-elite", "mission-generation")) event.date = later;
    std::ranges::sort(events, {}, [](const WorldEvent &event) {
        return std::pair{event.date, event.sequence};
    });
    for (unsigned i = 0; i < 2; ++i) {
        auto &state = *session.state();
        state.bootComplete = true;
        state.date = deadline;
        state.worldNextUpdate = deadline - 1;
        const auto queue = *state.worldSchedule;
        const auto seed = state.randomSeed;
        auto equality = session.prepareWorldUpdate();
        session.commitSecurity(equality);
        require(state.worldSchedule == queue && state.randomSeed == seed,
                "Financial generation ran at deadline equality");
        state.date = deadline + 1;
        state.worldNextUpdate = deadline;
        const auto before = state;
        auto pending = session.prepareWorldUpdate();
        auto expected = MissionGeneration(content).generate(before, false, &source);
        expected.worldNextUpdate = pending.state().worldNextUpdate;
        (void)expected.worldSchedule->detachDue(state.date);
        deadline += 43200;
        expected.worldSchedule->insertPack(deadline, Test::basePackEvent("mission-generation"));
        require(state.sameWorld(before) && pending.state().sameWorld(expected),
                "Scheduled financial generation differs from direct generation or cadence");
        if (i == 0)
            require(pending.state().financial == before.financial &&
                        pending.state().missionBoard == before.missionBoard &&
                        pending.state().randomSeed == test.at("declined_seed").get<std::uint32_t>(),
                    "Declined financial generation changed the ledger or board, or used extra draws");
        else if (test.contains("resumed_seed")) {
            const auto &resumed = pending.state();
            const auto &offers = resumed.missionBoard->offers;
            require(resumed.randomSeed == test.at("resumed_seed").get<std::uint32_t>() &&
                        resumed.financial == before.financial && offers.size() == 1 &&
                        offers.front().mission.id == before.missionBoard->nextMissionId &&
                        offers.front().mission.target == Test::companyInternal &&
                        offers.front().mission.financialQuery ==
                            SessionFinancialQuery{test.at("resumed_account").get<std::int32_t>(), FinancialQueryMode::Loan},
                    "The saved decline did not continue into the expected loan offer");
        }
        session.commitSecurity(pending);
        if (i == 0) {
            storage.save(state, content);
            auto restored = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
            require(restored.state()->sameWorld(state) && restored.state()->generation == state.generation,
                    "Financial decline did not survive reopening");
            session.publish(restored, content);
        }
    }
}
void verifyFinancialOfferLifecycle(const ContentSet &content, SessionState checkpoint, const fs::path &root,
                           std::string_view mode) {
    require(checkpoint.missionBoard->offers.size() == 1 &&
                checkpoint.missionBoard->offers.front().mission.financialQuery &&
                financialQueryModeName(checkpoint.missionBoard->offers.front().mission.financialQuery->mode) == mode,
            "Lifecycle fixture must generate the expected financial offer");
    Test::GeneratedOffer::verifySavedAdmission(content, checkpoint, root / ("financial-admission-" + std::string(mode)));

    const auto home = root / ("financial-expiry-" + std::string(mode));
    fs::create_directory(home);
    auto registration = checkpoint.profile;
    registration.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(registration).succeeded() && profiles.complete(registration).succeeded(),
            "Cannot create financial expiry profile");

    Test::addUplinkInternalServices(checkpoint);
    checkpoint.uplinkRating = checkpoint.missionBoard->offers.front().acceptRating;
    checkpoint.generation = 0;
    checkpoint.bootComplete = true;
    checkpoint.speed = 1;
    checkpoint.worldNextUpdate = checkpoint.date - 1;
    checkpoint.loanInterestNext = checkpoint.date + 100000;
    checkpoint.worldSchedule.emplace();
    checkpoint.worldSchedule->missionDueEnabled = false;
    for (const auto kind : {WorldEventKind::MissionGeneration, WorldEventKind::LoanInterest,
                           WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset})
        checkpoint.worldSchedule->insertPack(*checkpoint.loanInterestNext, Test::basePackEvent(worldEventKindName(kind)));

    const SessionStorage storage(home);
    storage.save(checkpoint, content);
    GameSession game;
    auto opening = prepareSession(storage, content, checkpoint.profile, {});
    game.publish(opening, content);
    const auto &reopened = *game.state();
    require(reopened.missionBoard == checkpoint.missionBoard && reopened.randomSeed == checkpoint.randomSeed,
            "Financial offer or generation RNG changed on reopen");
    require(reopened.financial && reopened.financial->banks == checkpoint.financial->banks &&
                reopened.financial->people == checkpoint.financial->people && reopened.account == checkpoint.account,
            "Financial account state or generation settlement changed on reopen");
    game.save(storage, content);
    const auto npcHome = root / ("financial-npc-" + std::string(mode));
    fs::copy(home, npcHome, fs::copy_options::recursive);
    Test::verifyGeneratedOfferNpc(content, {}, SessionStorage(npcHome), reopened, 9);
    Test::verifyGeneratedOfferExpiry(content, {}, storage, reopened);
}

void run(const fs::path &dataPath, const fs::path &base, const fs::path &root) {
    IcuData data(dataPath);
    const auto content = ContentSet::load({base, root / "financial-parent"}, &data);
    const auto original = world(content);
    const auto bundled = ContentSet::load({base}, &data);
    Json cases;
    std::ifstream(root / "cases.json") >> cases;
    for (std::size_t index = 0; index < cases.size(); ++index) {
        stage = "vector " + std::to_string(index);
        const auto &test = cases[index];
        const bool verifyLifecycle = test.contains("lifecycle_mode");
        const auto &rules = verifyLifecycle ? bundled : content;
        auto state = configure(verifyLifecycle ? world(rules) : original, test);
        state.validate(rules);
        const auto before = encodeSessionRecord(state, rules);
        const auto generated = test.at("live").get<bool>() ? MissionGeneration(rules).generate(state)
                                                           : prepareInitialMissionOffers(rules, state);
        require(encodeSessionRecord(state, rules) == before, "Financial generator changed its caller");
        auto normalized = generated;
        normalized.randomSeed = state.randomSeed;
        normalized.missionBoard = state.missionBoard;
        normalized.financial = state.financial;
        require(normalized.sameWorld(state),
                "Financial generation changed world facts outside offers, raw bank values and RNG");
        const auto encoded = encodeSessionRecord(generated, rules);
        require(encodeSessionRecord(decodeSessionRecord(encoded, state.profile, rules), rules) == encoded,
                "Generated financial offers changed during save/load");
        const auto originalBody = Json::parse(before.begin() + 8, before.end() - 4);
        std::cout << Json{{"date", state.date}, {"initial_financial", originalBody["state"]["financial"]},
                         {"result", summary(generated, rules)}} << '\n';
        if (verifyLifecycle)
            verifyFinancialOfferLifecycle(rules, generated, root, test.at("lifecycle_mode").get<std::string>());
    }
    Json declines;
    std::ifstream(root / "scheduled-declines.json") >> declines;
    for (const auto &test : declines) {
        stage = "scheduled financial decline: " + test.at("name").get<std::string>();
        scheduledDecline(bundled, root, test);
    }
    stage = "custom";
    const auto custom = ContentSet::load({base, root / "custom"}, &data);
    auto input = original;
    const auto changed = prepareInitialMissionOffers(custom, input);
    require(changed.missionBoard->offers.size() == 1, "Custom financial generator did not produce its offer");
    const auto &mission = changed.missionBoard->offers.front().mission;
    require(changed.financial == input.financial && changed.account == input.account &&
                changed.randomSeed != input.randomSeed &&
                mission.financialQuery == SessionFinancialQuery{6, FinancialQueryMode::Loan} &&
                mission.payment == 777 && mission.contactTerms->maximumPayment == 999 &&
                formatSessionText(custom, "en", mission.details) ==
                    "Account 6, contact internal@Fixture Company.net." &&
                MissionGeneration(custom).nextDeadline(input.date) == input.date + 300,
            "Custom financial terms/objective/cadence fell back");
    const auto encoded = encodeSessionRecord(changed, custom);
    require(encodeSessionRecord(decodeSessionRecord(encoded, input.profile, custom), custom) == encoded,
            "Custom financial offer did not persist");
    for (const auto name :
         {"module", "late", "mode", "number", "absent", "other-bank", "index", "read-only", "cadence-host"}) {
        stage = name;
        const auto selected = ContentSet::load({base, root / name}, &data);
        const auto before = encodeSessionRecord(input, selected);
        MissionGeneration owner(selected);
        if (std::string_view(name) == "cadence-host")
            rejects([&] { owner.nextDeadline(input.date); });
        else
            rejects([&] { owner.generate(input, true); });
        require(!owner.checkActive() && encodeSessionRecord(input, selected) == before,
                "Invalid financial host retained a VM or leaked RNG/offer/account state");
    }
    const auto checkTrace = [&](std::string_view rule, std::optional<std::string_view> transfer,
                                std::int32_t sourceBalance, std::int32_t destinationBalance, bool logs) {
        stage = std::string(rule);
        std::vector<fs::path> packs{base, root / rule};
        if (transfer) packs.push_back(root / ("trace-bank-"+std::string(*transfer)));
        const auto rules = ContentSet::load(packs, &data);
        const auto before = encodeSessionRecord(input, rules);
        auto result = prepareInitialMissionOffers(rules, input);
        require(encodeSessionRecord(input, rules) == before && result.missionBoard->offers.size() == 1 &&
                    result.missionBoard->offers.front().mission.financialQuery ==
                        SessionFinancialQuery{50, FinancialQueryMode::TraceTransfer, "Other owner"} &&
                    result.financialAccount({Test::companyInternal, 50})->balance == sourceBalance &&
                    result.financialAccount({Test::companyInternal, 3})->balance == destinationBalance,
                "Custom trace composition lost the objective, pre-credit or selected settlement outcome");
        auto expected = input;
        expected.randomSeed = result.randomSeed;
        expected.missionBoard = result.missionBoard;
        auto &bank = expected.financial->banks[0].accounts;
        auto entries = bank.entries();
        for (auto &entry : entries) {
            auto &owned = std::get<OwnedFinancialAccount>(entry.value);
            if (entry.number == 50) owned.balance = sourceBalance;
            if (entry.number == 3) owned.balance = destinationBalance;
            if (logs && (entry.number == 50 || entry.number == 3)) {
                const bool from = entry.number == 50;
                const auto amount = rule == "trace-zero" ? "0" : "300";
                owned.logs.append({input.date, Test::companyInternal, "Saved owner é", from ? 6 : 7, 0,
                                   {std::string(Test::companyInternal)+(from ? " 3" : " 50"), amount,
                                    from ? "Other owner" : "Saved owner é"}});
            }
        }
        bank = FinancialBank::restore(std::move(entries), bank.previousNumber());
        require(encodeSessionRecord(result, rules) == encodeSessionRecord(expected, rules),
                "Custom trace changed unrelated money, loans, logs, originals, people or world state");
    };
    checkTrace("trace-custom", {}, 500, INT32_MIN + 299, true);
    checkTrace("trace-custom", "deny", 800, INT32_MAX, false);
    checkTrace("trace-zero", "allow", INT32_MAX - 199, INT32_MAX, true);
    for (const auto name : {"trace-long", "trace-utf8", "trace-late", "trace-current", "trace-number",
                            "trace-actor", "trace-module"}) {
        stage = name;
        const auto rules = ContentSet::load({base, root / name}, &data);
        const auto before = encodeSessionRecord(input, rules);
        rejects([&] { prepareInitialMissionOffers(rules, input); });
        require(encodeSessionRecord(input, rules) == before, "Trace error leaked credit, logs, RNG or an offer");
    }
    for (const auto name : {"unsupported", "invalid", "failure", "budget"}) {
        stage = std::string("trace-bank-")+name;
        const auto rules = ContentSet::load({base, root / "trace-custom", root / stage}, &data);
        const auto before = encodeSessionRecord(input, rules);
        bool caught = false;
        try { prepareInitialMissionOffers(rules, input); }
        catch (const ScriptError &error) {
            caught = error.reason == (std::string_view(name) == "budget" ? ScriptFailure::Instructions : ScriptFailure::Runtime) &&
                     std::string_view(error.what()).find("financial-generation-private-marker") == std::string_view::npos;
        } catch (const std::exception &error) {
            caught = (std::string_view(name) == "unsupported" || std::string_view(name) == "invalid") &&
                     std::string_view(error.what()).find("financial-generation-private-marker") == std::string_view::npos;
        }
        require(caught && encodeSessionRecord(input, rules) == before,
                "Nested settlement error fell back, lost its safe category or leaked financial state");
    }
    for (const auto number : {50, 3}) {
        stage = "trace append capacity";
        auto full = input;
        auto &bank = full.financial->banks[0].accounts;
        const auto log = *bank.ownedLogs(50)->entries()[0].original;
        *bank.ownedLogs(number) = AccessLogBank::restore(
            std::vector<AccessLogPair>(AccessLogBank::maxSlots, {log, log}));
        const auto rules = ContentSet::load({base, root / "trace-custom"}, &data);
        const auto before = encodeSessionRecord(full, rules);
        rejects([&] { prepareInitialMissionOffers(rules, full); });
        require(encodeSessionRecord(full, rules) == before, "Failed first/second log append retained pre-credit");
    }
    stage = "typed limit";
    const auto bounded = ContentSet::load({base, root / "budget"}, &data);
    MissionGeneration owner(bounded);
    bool limited = false;
    try { owner.generate(input); }
    catch (const ScriptError &error) { limited = error.reason == ScriptFailure::Instructions; }
    require(limited && !owner.checkActive() && input.sameWorld(original),
            "Generator sanitization lost its typed instruction failure or changed the caller");
    rejects([&] { ContentSet::load({base, root / "old-feature"}, &data); });
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 4)
            return 2;
        run(argv[1], argv[2], argv[3]);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Financial generation " << stage << ": " << e.what() << '\n';
        return 1;
    }
}
