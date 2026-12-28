// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "financial_world_fixture.h"
#include "fixtures/financial_bank_birth.h"
#include "software_market_world_fixture.h"
#include "game/company_world.h"
#include "game/game_session.h"
#include "game/mission_generation.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) {
    if (!value) throw std::runtime_error(why);
}
SessionState world(const ContentSet &content) {
    OnboardingProfile profile{{"Agent", "generation-private-password"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
        SessionRandom(12345));
    state.account.number = 50;
    state.codes.clear();
    Test::addFinancialWorld(state);
    auto mainframe = state.companyWorld->computers[1];
    mainframe.address = "10.20.30.43";
    mainframe.name = "Captured Mainframe";
    mainframe.security.type = 4;
    mainframe.records = Test::accountRecords({{"admin", "mainframe-private", 1}});
    mainframe.highSecurity = std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, 10},
                                                                 {SecurityChallengeKind::Voice, 10}};
    auto host = *state.findHost(Test::companyInternal);
    host.address = mainframe.address;
    state.companyWorld->computers.push_back(std::move(mainframe));
    state.hosts.push_back(std::move(host));
    state.generation = 1;
    state.validate(content);
    return state;
}
Json summary(const SessionState &state, const ContentSet &content) {
    Json offers = Json::array();
    for (const auto &offer : state.missionBoard->offers) {
        const auto &m = offer.mission;
        if (m.type == 8) continue;
        require(m.type == 7 && m.accountChange && !m.financialQuery && !m.recordChange && m.contactTerms &&
            m.contactTerms->moneyReason && m.contactTerms->targetInformation && m.contactTerms->securityInformation &&
            m.data.empty() && m.displayFile.empty() && m.codes.empty() &&
            m.links == std::vector<std::string>{m.target}, "Generated account-change objective or terms lost");
        const auto &a = *m.accountChange;
        const auto text = [&](const SessionText &value) { return formatSessionText(content, "en", value); };
        offers.push_back({{"id", m.id}, {"source", a.source.bank}, {"from", a.source.number},
            {"destination", a.destination.bank}, {"to", a.destination.number}, {"amount", a.amount},
            {"source_balance", a.sourceBalance}, {"destination_balance", a.destinationBalance},
            {"difficulty", m.difficulty}, {"payment", m.payment}, {"minimum", offer.minimumRating},
            {"accept", offer.acceptRating}, {"date", offer.date}, {"maximum", m.contactTerms->maximumPayment},
            {"description", text(m.description)}, {"public", text(offer.publicDetails)}, {"details", text(m.details)},
            {"employer", text(m.employer)}, {"contact", m.contact}, {"money", text(*m.contactTerms->moneyReason)},
            {"target_info", text(*m.contactTerms->targetInformation)}, {"security", text(*m.contactTerms->securityInformation)}});
    }
    return {{"seed", std::get<std::uint32_t>(state.randomSeed.value())}, {"next", state.missionBoard->nextMissionId}, {"offers", offers}};
}

void admitGeneratedOffer(const ContentSet &content, SessionState checkpoint, const fs::path &root) {
    constexpr auto market = "128.185.0.8";
    require(checkpoint.missionBoard->offers.size() == 1, "Admission fixture needs one generated account-change offer");
    const auto offer = checkpoint.missionBoard->offers.front();
    const auto &mission = offer.mission;
    require(mission.accountChange && mission.accountChange->source != mission.accountChange->destination &&
                offer.minimumRating < offer.acceptRating,
            "Admission fixture needs distinct accounts and viewing and acceptance ranks");
    Test::addUplinkInternalServices(checkpoint);
    checkpoint.generation = 0;
    checkpoint.bootComplete = true;
    checkpoint.playerConvictions = "None";
    std::erase(checkpoint.links, mission.target);
    std::ranges::find(checkpoint.hosts, mission.target, &SessionHost::address)->display = 0;
    const auto &profile = checkpoint.profile;
    auto registration = profile;
    registration.stage = OnboardingProfile::Stage::GatewaySelected;
    for (const bool contact : {false, true}) {
        const auto home = root / (contact ? "generated-account-contact" : "generated-account-accept");
        fs::create_directory(home);
        const OnboardingProfiles profiles(home);
        require(profiles.create(registration).succeeded() && profiles.complete(registration).succeeded(),
                "Cannot create the account-change admission profile");
        const SessionStorage storage(home);
        auto input = checkpoint;
        input.uplinkRating = contact ? offer.minimumRating : offer.acceptRating;
        storage.save(input, content);
        auto opening = prepareSession(storage, content, profile, {});
        GameSession game;
        game.publish(opening, content);
        auto &live = *game.state();
        auto connection = game.prepareConnection({"127.0.0.1", market}, true, content);
        game.commitConnection(connection);
        auto login = game.prepareAuthentication(profile.registration.name, profile.registration.password);
        require(bool(login), "Could not authenticate to the restored account-change board");
        game.commitAuthentication(*login);
        require(live.missionBoard == input.missionBoard && live.uplinkRating == input.uplinkRating &&
                    game.missionOfferVisible(mission.id),
                "The saved generated offer or its viewing rank changed");
        const auto before = live;
        auto admission = game.prepareMissionAdmission(mission.id, content);
        require(admission.outcome() == (contact ? MissionAdmissionOutcome::InsufficientRating :
                                                MissionAdmissionOutcome::Accepted) && live.sameWorld(before),
                "Automatic admission used the wrong threshold or changed the world before commit");
        game.commitMissionAdmission(admission);
        if (contact) {
            require(live.sameWorld(before), "Rank refusal changed the original offer or world");
            auto conversation = game.prepareMissionContact(mission.id, content);
            require(conversation.outcome() == MissionContactOutcome::Eligible, "Default Contact rejected the viewing rank");
            game.commitMissionContact(conversation);
            auto agreement = game.prepareMissionContactQuestion(MissionContactQuestion::Agree);
            require(agreement.outcome() == MissionContactOutcome::Agreed && live.sameWorld(before),
                    "Default Contact did not prepare a clean agreement");
            game.commitMissionContact(agreement);
        }
        auto expectedLinks = before.links;
        expectedLinks.insert(expectedLinks.begin(), mission.target);
        require(live.missions.size() == before.missions.size() + 1 && live.missions.back() == mission &&
                    live.missionBoard->offers.empty() && live.missionBoard->nextMissionId == before.missionBoard->nextMissionId &&
                    live.links == expectedLinks && live.findHost(mission.target)->display > 0 &&
                    live.financial == before.financial && live.account == before.account && live.codes == before.codes,
                "Account-change admission lost its original terms or published unrelated effects");
        auto leave = game.prepareConnection({"127.0.0.1"}, false, content);
        game.commitConnection(leave);
        game.save(storage, content);
        auto restored = prepareSession(storage, content, profile, {});
        require(restored.state()->sameWorld(live) && restored.state()->generation == live.generation,
                "The generated account-change assignment changed on reopen");
    }
}

void scheduledEmptyBank(const ContentSet &content, SessionState initial, const SessionState &expected,
                        std::string_view bank, const fs::path &root, unsigned missionType) {
    Resources resources;
    resources.load(root, ResourceVariant::MacOS);
    const auto reader = resources.reader();
    const auto home = root / ("scheduled-empty-bank-" + std::to_string(missionType));
    fs::create_directory(home);
    auto profile = initial.profile;
    profile.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
            "Cannot create empty-bank checkpoint");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;

    initial.generation = 0;
    initial.bootComplete = true;
    initial.speed = 1;
    const auto due = initial.date - 1;
    const auto later = initial.date + 100000;
    initial.worldNextUpdate = due;
    initial.loanInterestNext = later;
    initial.worldSchedule.emplace();
    initial.worldSchedule->missionDueEnabled = false;
    initial.worldSchedule->insertPack(due, Test::basePackEvent("mission-generation"));
    for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset})
        initial.worldSchedule->insertPack(later, Test::basePackEvent(worldEventKindName(kind)));
    const SessionStorage storage(home);
    storage.save(initial, content);
    auto opening = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    GameSession game;
    game.publish(opening, content);
    auto &schedule = *game.state()->worldSchedule;
    // Keep recurring events restored on opening outside the two generation ticks.
    for (auto &event : schedule.events)
        if (!isStatelessPackEvent(event, "hacker-elite", "mission-generation")) event.date = later;
    std::ranges::sort(schedule.events, {}, [](const auto &event) {
        return std::pair{event.date, event.sequence};
    });
    const auto before = *game.state();
    auto queue = *before.worldSchedule;
    queue.events.erase(queue.events.begin());
    queue.insertPack(due + 43200, Test::basePackEvent("mission-generation"));
    auto update = game.prepareLiveWorldUpdate();
    require(game.state()->sameWorld(before), "Preparing a no-offer bank birth changed the live world");
    game.commitSecurity(update);
    const auto &after = *game.state();
    const auto *born = after.findFinancialBank(bank);
    require(after.missionBoard == before.missionBoard && after.worldSchedule == queue &&
                after.randomSeed == expected.randomSeed && born && born->entries().empty(),
            "The due no-offer attempt lost its empty bank, consumed draws or next deadline");
    auto expectedFinancial = *before.financial;
    expectedFinancial.banks.push_back({std::string(bank), *expected.findFinancialBank(bank)});
    require(after.findHost(bank) && after.findComputer(bank) && after.financial == expectedFinancial,
            "The no-offer bank birth omitted canonical world state");
    game.save(storage, content);
    auto reopened = prepareSession(storage, content, profile, {}, {}, nullptr, reader);
    require(reopened.state()->sameWorld(after) && reopened.state()->generation == after.generation,
            "Reopening changed the empty-bank birth or its scheduled successor");

    GameSession resumed;
    resumed.publish(reopened, content);
    const auto next = queue.events.front().date;
    for (auto *session : {&game, &resumed}) {
        auto &live = *session->state();
        live.date = next;
        live.worldNextUpdate = next - 1;
        const auto seed = live.randomSeed;
        auto equality = session->prepareLiveWorldUpdate();
        session->commitSecurity(equality);
        require(live.worldSchedule == queue && live.randomSeed == seed,
                "Generation after a bank birth ran at deadline equality");
        live.date = next + 1;
        live.worldNextUpdate = next;
    }
    (void)queue.detachDue(next + 1);
    queue.insertPack(next + 43200, Test::basePackEvent("mission-generation"));
    const auto beforeNext = *game.state();
    auto uninterrupted = game.prepareLiveWorldUpdate();
    auto replay = resumed.prepareLiveWorldUpdate();
    require(game.state()->sameWorld(beforeNext) && resumed.state()->sameWorld(beforeNext) &&
                replay.state().sameWorld(uninterrupted.state()) && replay.state().worldSchedule == queue &&
                replay.state().randomSeed != beforeNext.randomSeed,
            "Scheduled generation after an empty-bank birth diverged or lost its cadence");
    game.commitSecurity(uninterrupted);
    resumed.commitSecurity(replay);
    const auto &continued = *resumed.state();
    const auto *savedBank = continued.findFinancialBank(bank);
    require(continued.sameWorld(*game.state()) && continued.findHost(bank) && continued.findComputer(bank) &&
                savedBank && *savedBank == *beforeNext.findFinancialBank(bank),
            "The next scheduled attempt lost the published bank after reopening");
}

void emptyBankPool(const ContentSet &content, const SessionState &original, const fs::path &root) {
    const CompanyWorldSource source{
        [] { return Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; },
        [](std::string_view key) {
            require(key == "data/wordlist.txt", "Unexpected fallback bank resource");
            constexpr std::string_view words = "alpha beta gamma\n";
            return std::vector<std::uint8_t>(words.begin(), words.end());
        }};
    for (const auto &capture : Test::financialBankBirths) {
        const bool accountChange = capture.missionType == 7;
        auto state = original;
        state.randomSeed = capture.seed;
        state.uplinkRating = capture.rank;
        std::ranges::find(state.companyWorld->computers, Test::companyInternal, &SessionComputer::address)->running = false;
        const auto before = encodeSessionRecord(state, content);

        const auto missionPrefix = [&](SessionRandom &rng) {
            const auto kind = (std::uint64_t(rng.draw(0, INT32_MAX)) * 100) >> 31;
            require(accountChange ? kind >= 30 && kind < 60 : kind >= 80 && kind < 85,
                    "Fallback bank fixture drew the wrong mission kind");
            rng.draw(1, 1); // Only one employer.
        };
        const auto terms = [&](SessionRandom &rng) {
            for (int i = 0; i < 24; ++i) rng.draw(0, INT32_MAX); // Difficulty and payment normals.
            rng.draw(0, accountChange ? 2 : 1);
        };
        SessionRandom prefix(state.randomSeed);
        missionPrefix(prefix);
        auto unknown = state;
        unknown.financial.reset();
        auto unknownExpected = unknown;
        unknownExpected.randomSeed = prefix.state();
        require(MissionGeneration(content).generate(unknown, false, &source).sameWorld(unknownExpected),
                "Fallback invented a bank in an unknown financial world");

        prefix.draw(1, 1); // Owner of the newly generated bank.
        auto childInput = state;
        childInput.randomSeed = prefix.state();
        auto expected = preparePublicBank(content, childInput, state.companyWorld->companies.front().name, source);
        const auto *bank = expected.state.findFinancialBank(expected.address);
        const auto *host = expected.state.findHost(expected.address);
        const auto *computer = expected.state.findComputer(expected.address);
        require(bank && host && computer, "Fallback bank is missing canonical facts");
        require(expected.address == capture.address && host->location == capture.location,
                "The created bank's location differs from the retail replay");
        require(bank->entries().empty() && bank->previousNumber() == capture.previousNumber,
                "The created bank's account index differs from the retail replay");
        require(expected.state.randomSeed == capture.registeredCursor,
                "The bank registration cursor differs from the retail replay");
        require(computer->highSecurity && computer->cypherDifficulty == 300 && computer->loginDifficulty == 100 &&
                    computer->passwordChallenge == SessionPasswordChallenge{std::string(capture.password), 300},
                "The created bank's login requirements differ from the retail replay");
        SessionRandom rng(expected.state.randomSeed);
        if (accountChange) rng.draw(1, 1); // The second selector sees the newly created bank.
        terms(rng); // Empty account lists consume no index draw.
        expected.state.randomSeed = rng.state();

        const auto actual = MissionGeneration(content).generate(state, false, &source);
        require(actual.randomSeed == capture.cutoffCursor && actual.sameWorld(expected.state) &&
                    encodeSessionRecord(state, content) == before,
                "Financial attempt lost or repeated its bank birth, drew an empty account or posted an offer");
        scheduledEmptyBank(content, state, actual, expected.address, root, capture.missionType);
        const auto saved = encodeSessionRecord(actual, content);
        auto reopened = decodeSessionRecord(saved, state.profile, content);
        require(reopened.sameWorld(actual),
                "Fallback bank or its RNG did not survive save/reload");

        reopened.randomSeed = state.randomSeed;
        SessionRandom repeat(reopened.randomSeed);
        missionPrefix(repeat);
        repeat.draw(1, 1);
        if (accountChange) repeat.draw(1, 1);
        terms(repeat);
        expected.state.randomSeed = repeat.state();
        require(MissionGeneration(content).generate(reopened, false, &source).sameWorld(expected.state),
                "Next financial attempt recreated an already published empty bank");

        MissionGeneration withoutResources(content);
        bool rejected = false;
        try { (void)withoutResources.generate(state); }
        catch (const std::exception &) { rejected = true; }
        require(rejected && !withoutResources.checkActive() && encodeSessionRecord(state, content) == before,
                "Failed bank creation leaked a partial world or kept the provider active");
    }
}

void playerOwnedTransferEndpoints(const ContentSet &content, const SessionState &original) {
    auto state = original;
    auto &bank = state.financial->banks[0].accounts;
    auto entries = bank.entries();
    require(entries[0].number == 50, "Transfer endpoint fixture lost bank preorder");
    entries[0].value = PlayerFinancialAccount{-200, 3000, {}};
    entries[0].holder = "Reserve account";
    bank = FinancialBank::restore(std::move(entries), bank.previousNumber());
    auto &previousOwner = state.financial->people[0];
    previousOwner.accounts.pop_back();
    previousOwner.currentAccount = 0;
    state.financial->playerAccounts = std::vector<FinancialAccountReference>{
        {state.account.bank, state.account.number}, {Test::companyInternal, 50}};
    state.uplinkRating = 1;
    state.validate(content);

    const auto scaled = [](SessionRandom &rng, unsigned bound) {
        return (std::uint64_t(rng.draw(0, INT32_MAX)) * bound) >> 31;
    };
    for (const auto seed : {773u, 41u}) {
        state.randomSeed = seed;
        SessionRandom rng(seed);
        const auto percent = (std::uint64_t(rng.draw(0, INT32_MAX)) * 100) >> 31;
        require(percent >= 80 && percent < 85, "Transfer ownership fixture drew the wrong mission kind");
        rng.draw(1, 1); // Employer.
        rng.draw(1, 1); // Source bank.
        for (int i = 0; i < 24; ++i) rng.draw(0, INT32_MAX);
        scaled(rng, 2); // Acceptance.
        const auto source = 1 + scaled(rng, 3);
        require(scaled(rng, 3) == 2, "Transfer ownership fixture drew a numeric query");
        rng.draw(1, 1); // Receiver bank.
        const auto destination = 1 + scaled(rng, 3);
        require((seed == 773 && source == 1 && destination != 1) ||
                (seed == 41 && source != 1 && destination == 1),
                "Transfer ownership fixture did not select the intended Player endpoint");

        auto expected = state;
        expected.randomSeed = rng.state();
        require(MissionGeneration(content).generate(state).sameWorld(expected),
                "TraceTransfer did not decline the additional Player endpoint before drawing an amount");
    }
}

void run(const fs::path &dataPath, const fs::path &base, const fs::path &root) {
    IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    const auto original = world(content);
    emptyBankPool(content, original, root);
    playerOwnedTransferEndpoints(content, original);
    Json cases;
    std::ifstream(root / "cases.json") >> cases;
    for (const auto &test : cases) {
        auto state = original;
        state.randomSeed = test.at("seed").get<std::uint32_t>();
        state.uplinkRating = 10;
        auto entries = state.financial->banks[0].accounts.entries();
        for (std::size_t i = 0; i < entries.size(); ++i)
            std::get<OwnedFinancialAccount>(entries[i].value).balance = test.at("balances")[i].get<std::int32_t>();
        if (test.value("extra_bank", false) || test.value("empty_extra_bank", false)) {
            auto &computer = state.companyWorld->computers[0];
            computer.security.type = 8;
            computer.name = "Second bank";
            computer.records = {};
            FinancialBank bank(99);
            if (test.value("extra_bank", false)) {
                for (const auto number : {"11", "88"})
                    computer.records.append({{"Name", number}, {"Password", "private-extra"},
                        {"Security", "3"}, {"Account Number", number}});
                bank.insert({11, OwnedFinancialAccount{9, 123456, 7, {}}});
                bank.insert({88, OwnedFinancialAccount{7, 98765, -9, {}}});
                state.financial->people[0].accounts.push_back({computer.address, 88});
                state.financial->people[1].accounts.push_back({computer.address, 11});
            }
            state.financial->banks.push_back({computer.address, std::move(bank)});
        }
        if (test.value("no_accounts", false)) {
            entries.clear();
            state.financial->people.clear();
            state.companyWorld->computers[1].records = {};
        }
        state.financial->banks[0].accounts = FinancialBank::restore(std::move(entries), 999);
        if (test.value("alias", false)) state.population->people[0].name = "Agent";
        if (test.value("lower", false)) state.population->people[0].name = "agent";
        if (test.value("player_bank", false))
            std::ranges::find(state.hosts, state.account.bank, &SessionHost::address)->targetable = true;
        if (test.value("offline", false)) state.companyWorld->computers[1].running = false;
        if (test.value("protected", false))
            std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address)->targetable = false;
        if (test.value("closed", false)) state.companyWorld->computers[1].externallyOpen = false;
        if (test.value("phase", "") == "unknown") state.financial.reset();
        if (test.value("phase", "") == "empty") state.financial.emplace();
        state.validate(content);
        const auto before = encodeSessionRecord(state, content);
        const auto result = MissionGeneration(content).generate(state, !test.at("live").get<bool>());
        require(encodeSessionRecord(state, content) == before, "Generation changed its caller");
        auto normalized = result;
        normalized.randomSeed = state.randomSeed;
        normalized.missionBoard = state.missionBoard;
        require(normalized.sameWorld(state), "Account-change generation mutated non-offer world facts");
        const auto saved = encodeSessionRecord(result, content);
        require(encodeSessionRecord(decodeSessionRecord(saved, state.profile, content), content) == saved,
            "Generated account-change offers changed on restore");
        if (test.value("admission", false)) admitGeneratedOffer(content, result, root);
        std::cout << Json{{"date", state.date}, {"result", summary(result, content)}} << '\n';
    }
    const auto custom = ContentSet::load({base, root / "custom"}, &data);
    const auto changed = MissionGeneration(custom).generate(original, true);
    require(changed.missionBoard->offers.size() == 1 && changed.financial == original.financial &&
        changed.account == original.account && changed.randomSeed != original.randomSeed,
        "Custom factory changed money or failed to publish");
    const auto &m = changed.missionBoard->offers.front().mission;
    require(m.accountChange == AccountChangeObjective{{Test::companyInternal, 50}, {Test::companyInternal, 6},
        -17, -200, INT32_MIN} && m.payment == 777 && m.contactTerms->maximumPayment == 888 &&
        formatSessionText(custom, "en", *m.contactTerms->targetInformation) == "Selected source" &&
        MissionGeneration(custom).nextDeadline(original.date) == original.date + 123,
        "Custom account-change objective, terms or cadence fell back");
    const auto saved = encodeSessionRecord(changed, custom);
    require(encodeSessionRecord(decodeSessionRecord(saved, original.profile, custom), custom) == saved,
        "Custom objective did not persist");
    for (const auto name : {"module", "late", "source", "destination", "range", "bank", "date", "terms", "legacy", "cadence"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        const auto before = encodeSessionRecord(original, selected);
        MissionGeneration owner(selected);
        bool rejected = false;
        try {
            if (std::string_view(name) == "cadence") (void)owner.nextDeadline(original.date);
            else (void)owner.generate(original, true);
        } catch (const std::exception &e) {
            require(std::string_view(e.what()).find("generation-private-marker") == std::string_view::npos,
                "Generation failure disclosed script text");
            rejected = true;
        }
        require(rejected && !owner.checkActive() && encodeSessionRecord(original, selected) == before,
            "Invalid factory leaked effects or retained an active owner");
    }
}
}
int main(int argc, char **argv) {
    try {
        if (argc != 4) throw std::runtime_error("Expected data, base and fixtures");
        run(argv[1], argv[2], argv[3]);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
