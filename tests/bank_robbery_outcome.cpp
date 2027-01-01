// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "player_financial_fixture.h"
#include "game/bank_robbery_outcome.h"
#include "game/game_date_text.h"
#include "game/obituary.h"
#include "game/player_financial.h"
#include "game/rating_change.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void run(const IcuData &icu, const fs::path &basePath, const fs::path &root, const std::vector<fs::path> &packs) {
    const auto defaults = ContentSet::load({basePath}, &icu);
    const auto content = ContentSet::load(packs, &icu);
    OnboardingProfile profile{{"OutcomeAgent", "outcome-private-key"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(defaults)};
    auto base = createSession(defaults, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addFinancialWorld(base); base = preparePlayerFinancial(defaults, base, true);
    base.generation = 1; base.progress = SessionProgress{7,11,0x10005};
    base.highSecurityHacks = 13; base.gateway.definitionValue = -2999;
    base.uplinkRating = 9; base.neuromancerRating = 4;
    base.mail->uplinkScore = 160; base.mail->neuromancerScore = -16;
    base.worldSchedule = WorldSchedule{};
    base.worldSchedule->insertPack(base.date + 1000, Test::basePackEvent("loan-interest"));
    base.loanInterestNext = base.date + 1000;
    Json cases; std::ifstream(root / "cases.json") >> cases; Json output = Json::array();
    for (const auto &test : cases) {
        auto state = base;
        // Remove the fixture's unrelated receipts before adding each independent vector.
        *state.financial->banks[0].accounts.ownedLogs(50) = {};
        state.account.logs = {};
        if (test.value("extra_player", false)) Test::addPlayerFinancialAccounts(state);
        const BankTransferAccountKey current{state.account.bank, std::to_string(state.account.number)};
        BankRobberyEventData event{{{Test::companyInternal, "50"}, current, test.value("amount", 500)}, state.date - 3600};
        if (test.value("source_current", false)) std::swap(event.transfer.source, event.transfer.destination);
        if (test.value("extra_player", false)) event.transfer.destination = {Test::companyInternal, "-17"};
        // Receipts are written against canonical keys first. Padded requests must not alias them.
        const auto addReceipt = [&](bool source) {
            const auto key = source ? event.transfer.source : event.transfer.destination;
            auto other = source ? event.transfer.destination : event.transfer.source;
            if (!source && test.value("missing_source", false)) other.bank = "missing-bank";
            AccessLog match{state.date-120, "unrelated", "unrelated", source ? 6 : 7, -17,
                {"prefix " + other.bank + " extra " + other.account + " suffix", std::to_string(event.transfer.amount), "ignored"}};
            auto wrong = match; wrong.type = 1;
            const auto mode = test.value(source ? "source_receipt" : "destination_receipt", std::string("none"));
            if (mode == "none") return;
            if (mode == "catalog") {
                require(key == current, "Catalog fixture requires the current account");
                state.account.logs.append({state.date-120, "unknown", "Captured owner", 1, 0,
                    {"hacker-elite:session.initialize", "hacker-elite:session.mail.welcome.subject", {}}});
                return;
            }
            const std::optional<AccessLog> visible = mode == "original" ? std::nullopt : std::optional(match);
            const std::optional<AccessLog> original = mode == "visible" ? std::optional(wrong) : std::optional(match);
            if (key == current) {
                state.account.logs = SessionAccountLogBank::restore({{visible ? std::optional<SessionAccountLogValue>(*visible) : std::nullopt,
                    original ? std::optional<SessionAccountLogValue>(*original) : std::nullopt}, {}});
            } else {
                auto bank = std::ranges::find(state.financial->banks, key.bank, &SessionFinancialBank::host);
                if (auto *logs=bank->accounts.ownedLogs(std::stoi(key.account))) *logs = AccessLogBank::restore({{visible, original}, {}});
                else *bank->accounts.playerLogs(std::stoi(key.account)) = SessionAccountLogBank::fromRaw(AccessLogBank::restore({{visible, original}, {}}));
            }
        };
        addReceipt(true); addReceipt(false);
        if (test.value("padded_source", false)) event.transfer.source.account.insert(0, "0");
        if (test.value("padded_destination", false)) event.transfer.destination.account.insert(0, "0");
        if (test.value("missing_source", false)) event.transfer.source.bank = "missing-bank";
        if (test.value("unknown_links", false)) state.financial->playerAccounts.reset();
        if (test.value("unknown_world", false)) state.financial.reset();
        if (test.value("unknown_progress", false)) state.progress.reset();
        if (test.value("unknown_mail", false)) state.mail.reset();
        if (test.value("old_obituary", false)) {
            const SessionText reason{"hacker-elite:session.initialize", "hacker-elite:session.mail.welcome.subject", {}};
            state.obituary = captureObituary(defaults, state, reason);
            state.obituary->date -= 61; state.obituary->money = 17;
            state.obituary->demo = test.value("demo", false); state.obituary->warez = test.value("warez", false);
        }
        state.validate(content);
        const auto before = encodeSessionRecord(state, content); const auto beforeEvent = event;
        const auto token = std::make_shared<std::atomic_bool>(test.value("cancelled", false));
        Json result;
        try {
            const auto value = prepareBankRobberyOutcome(content, state, event, bankRobberyOutcomeTarget, token);
            auto expected = state;
            if (value.outcome == BankRobberyOutcome::Clear) {
                expected = prepareRatingChange(content, expected, PlayerActor{}, RatingScore::Uplink, test.value("uplink_delta", 150));
                expected = prepareRatingChange(content, expected, PlayerActor{}, RatingScore::Neuromancer, test.value("neuro_delta", 0));
                result = {{"outcome", "clear"}, {"scores", {value.state.mail->uplinkScore, value.state.mail->neuromancerScore}}};
            } else if (value.outcome == BankRobberyOutcome::Caught) {
                const auto *source = state.findComputer(event.transfer.source.bank);
                require(source != nullptr, "Caught outcome lost its source computer");
                const auto formats = formatGameDate(content.catalogs(), "en", GameDate(state.date));
                const auto &date = test.value("numeric_date", false) ? formats.shortText.message.text
                                                                    : formats.longText.message.text;
                const SessionText reason{std::string(bankRobberyOutcomeTarget), test.value("reason", std::string("hacker-elite:bank.robbery.disavowed.reason")),
                    {{"date", date}, {"computer", source->name}}};
                expected.obituary = captureObituary(content, state, reason); expected.speed = 0;
                const auto text = formatSessionText(content, "en", value.state.obituary->reason);
                if (!test.contains("reason")) require(text == "Disavowed by Uplink Corporation at " + date +
                    "\nFor attempting to steal money from " + source->name + "\n", "Caught reason lost native formatting");
                result = {{"outcome", "caught"}, {"demo", value.state.obituary->demo}, {"warez", value.state.obituary->warez}};
            } else result = {{"outcome", "unsupported"}};
            require(value.state.sameWorld(expected), "Outcome changed unrelated state or lost ordered child effects");
            const auto wire = encodeSessionRecord(value.state, content);
            require(decodeSessionRecord(wire, state.profile, content).sameWorld(value.state), "Outcome did not survive pure codec restoration");
        } catch (const ScriptError &error) {
            require(std::string_view(error.what()).find("outcome-private") == std::string_view::npos, "Private failure escaped");
            result = {{"outcome", "error"}, {"failure", int(error.reason)}};
        } catch (const std::exception &error) {
            require(std::string_view(error.what()).find("outcome-private") == std::string_view::npos, "Private failure escaped");
            result = {{"outcome", "error"}};
        }
        require(encodeSessionRecord(state, content) == before && event == beforeEvent, "Outcome mutated captured input on success or failure");
        output.push_back(result);
    }
    std::ofstream(root / "observed.json") << output;
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        require(argc == 4 || argc == 5, "Expected DATA BASE ROOT [REPLACEMENT]");
        const IcuData data{fs::path(argv[1])}; std::vector<fs::path> packs{fs::path(argv[2])};
        if (argc == 5) packs.emplace_back(argv[4]);
        run(data, fs::path(argv[2]), fs::path(argv[3]), packs); return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
