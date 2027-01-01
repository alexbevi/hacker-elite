// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_loan_interest.h"
#include "game/game_date.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "player_financial_fixture.h"
#include "game/session_record.h"
#include <array>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <nlohmann/json.hpp>

using namespace HackerElite;
namespace {
void require(bool value, const char *reason) {
    if (!value)
        throw std::runtime_error(reason);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected loan-interest rejection");
}
LoanInterestInput input(std::int32_t loan = 3000) {
    return {1256947200,
            {{loan, "1.2.3.4", 12345,
              {"hacker-elite:session.initialize", "hacker-elite:session.host.bank", {}}, "Captured Bank"}}};
}
std::pair<SessionState, std::uint32_t> prepareEvent(BankLoanInterest &rule, const SessionState &state) {
    auto candidate = state;
    auto settlement = rule.stageEvent(candidate, *state.loanInterestNext, LoanInterestPhase::Live);
    const auto nextDeadline = settlement.nextDeadline();
    rule.settleEvent(candidate, std::move(settlement));
    return {std::move(candidate), nextDeadline};
}
struct InterestProvider {
    explicit InterestProvider(const ContentSet &selected) : content(selected), terms(content), rule(content, terms) {}
    const ContentSet &content;
    BankLoanTerms terms;
    BankLoanInterest rule;
};

void replayArithmetic(const std::filesystem::path &root, const IcuData &data, const std::filesystem::path &base,
                      const std::filesystem::path &evidence, const std::filesystem::path &examples,
                      const ContentSet &content) {
    nlohmann::json ledger;
    std::ifstream(evidence) >> ledger;
    const auto &vectors = ledger.at("arithmetic_vectors");
    const auto translated = ContentSet::load({base, root / "translation"}, &data);
    const auto replacement = ContentSet::load({base, examples / "org.example.loan-terms"}, &data);
    InterestProvider bundled(content), localized(translated), lowerRate(replacement);
    auto *active = &bundled;
    const std::map<std::string_view, InterestProvider *> providers{
        {"default", &bundled}, {"translated", &localized}, {"replacement-rate", &lowerRate},
    };
    auto captured = input();
    LoanInterestEvaluation evaluated{};
    LoanInterestEvaluation reference{};
    const auto charge = [&]() -> const LoanInterestCharge & { return evaluated.charges.at(0); };

    const auto source = Detail::readFile(root / "loan_interest_arithmetic.lua", maxScriptSourceBytes);
    using enum ScriptKind;
    ScriptProgram replay(std::string(source.begin(), source.end()), "loan_interest_arithmetic.lua", {
        {"vector_count", {}, Integer, [&](auto) { return std::int64_t(vectors.size()); }},
        {"vector_fact", {Integer, String}, Integer, [&](auto args) {
            const auto index = std::get<std::int64_t>(args[0]);
            if (index < 1 || std::uint64_t(index) > vectors.size())
                throw std::runtime_error("Unknown native arithmetic vector");
            return vectors.at(index - 1).at(std::get<std::string>(args[1])).template get<std::int64_t>();
        }},
        {"evaluate", {String, Integer, Integer, Boolean}, Nil, [&](auto args) -> ScriptValue {
            const auto principal = std::get<std::int64_t>(args[1]);
            const auto deadline = std::get<std::int64_t>(args[2]);
            if (principal < INT32_MIN || principal > INT32_MAX || deadline <= 0 || deadline > UINT32_MAX)
                throw std::runtime_error("Invalid arithmetic scenario input");
            active = providers.at(std::get<std::string>(args[0]));
            captured = input(static_cast<std::int32_t>(principal));
            captured.deadline = static_cast<std::uint32_t>(deadline);
            if (!std::get<bool>(args[3])) captured.accounts.clear();
            evaluated = active->rule.evaluate(captured);
            return {};
        }},
        {"rate", {}, Integer, [&](auto) { return std::int64_t(active->terms.annualRate(captured.accounts.at(0).loan)); }},
        {"next_deadline", {}, Integer, [&](auto) { return std::int64_t(evaluated.nextDeadline); }},
        {"charge_count", {}, Integer, [&](auto) { return std::int64_t(evaluated.charges.size()); }},
        {"interest", {}, Integer, [&](auto) { return std::int64_t(charge().interest); }},
        {"balance", {}, Integer, [&](auto) { return std::int64_t(charge().loan); }},
        {"subject", {String}, String, [&](auto args) {
            return formatSessionText(active->content, std::get<std::string>(args[0]), charge().subject);
        }},
        {"body", {String}, String, [&](auto args) {
            return formatSessionText(active->content, std::get<std::string>(args[0]), charge().body);
        }},
        {"bank", {String}, String, [&](auto args) {
            return formatSessionText(active->content, std::get<std::string>(args[0]), captured.accounts.at(0).bank);
        }},
        {"remember", {}, Nil, [&](auto) -> ScriptValue { reference = evaluated; return {}; }},
        {"same_recipe", {}, Boolean, [&](auto) { return evaluated == reference; }},
        {"same_gameplay", {}, Boolean, [&](auto) { return active->content.sha256() == content.sha256(); }},
    });
    replay.invoke("run");
}

bool sameExceptInterest(SessionState charged, const SessionState &before) {
    charged.account.loan = before.account.loan;
    charged.messages = before.messages;
    charged.mail = before.mail;
    for (auto &bank : charged.financial->banks) {
        auto entries = bank.accounts.entries();
        const auto *original = before.findFinancialBank(bank.host);
        if (!original) return false;
        for (auto &entry : entries) {
            if (auto *player = std::get_if<PlayerFinancialAccount>(&entry.value)) {
                const auto *old = original->find(entry.number);
                if (!old || !std::holds_alternative<PlayerFinancialAccount>(old->value)) return false;
                player->loan = std::get<PlayerFinancialAccount>(old->value).loan;
            }
        }
        bank.accounts = FinancialBank::restore(std::move(entries), bank.accounts.previousNumber());
    }
    return charged.sameWorld(before);
}

void replaySettlement(const std::filesystem::path &root, const ContentSet &content, const ContentSet &custom,
                      const OnboardingProfile &profile, const SessionState &world) {
    using enum ScriptKind;
    SessionState current = world;
    std::unique_ptr<InterestProvider> provider;
    std::optional<std::pair<SessionState, std::uint32_t>> proposed;
    std::vector<std::uint8_t> before;
    const std::map<std::string_view, const ContentSet *> choices{{"default", &content}, {"capped", &custom}};
    const auto &accounts = *world.financial->playerAccounts;
    const auto index = [](auto args) {
        const auto number = std::get<std::int64_t>(args[0]);
        if (number < 1) throw std::runtime_error("Expected a one-based fixture index");
        return static_cast<std::size_t>(number - 1);
    };
    const auto account = [&](auto args) -> const FinancialAccountReference & { return accounts.at(index(args)); };
    const auto notice = [&](auto args) -> const SessionMessage & {
        return proposed.value().first.messages.at(current.messages.size() + index(args));
    };
    const auto source = Detail::readFile(root / "loan_interest_settlement.lua", maxScriptSourceBytes);
    ScriptProgram replay(std::string(source.begin(), source.end()), "loan_interest_settlement.lua", {
        {"reset", {String}, Nil, [&](auto args) -> ScriptValue {
            provider = std::make_unique<InterestProvider>(*choices.at(std::get<std::string>(args[0])));
            current = world;
            proposed.reset();
            return {};
        }},
        {"set_fixture_loan", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto loan = std::get<std::int64_t>(args[1]);
            if (loan < INT32_MIN || loan > INT32_MAX) throw std::runtime_error("Invalid fixture loan");
            const auto &reference = account(args);
            auto &bank = *std::ranges::find(current.financial->banks, reference.bank, &SessionFinancialBank::host);
            auto entries = bank.accounts.entries();
            auto found = std::ranges::find(entries, reference.number, &FinancialAccount::number);
            std::get<PlayerFinancialAccount>(found->value).loan = static_cast<std::int32_t>(loan);
            bank.accounts = FinancialBank::restore(std::move(entries), bank.accounts.previousNumber());
            return {};
        }},
        {"prepare", {}, String, [&](auto) -> std::string {
            before = encodeSessionRecord(current, provider->content);
            proposed.reset();
            try {
                proposed = prepareEvent(provider->rule, current);
                return {};
            } catch (const std::exception &error) {
                return error.what();
            }
        }},
        {"source_unchanged", {}, Boolean, [&](auto) {
            return before == encodeSessionRecord(current, provider->content);
        }},
        {"only_interest_changed", {}, Boolean, [&](auto) {
            return sameExceptInterest(proposed.value().first, current);
        }},
        {"active", {}, Boolean, [&](auto) { return provider->rule.checkActive(); }},
        {"replay", {}, Boolean, [&](auto) {
            auto restored = decodeSessionRecord(before, profile, provider->content);
            InterestProvider fresh(provider->content);
            auto [state, deadline] = prepareEvent(fresh.rule, restored);
            return state.sameWorld(proposed.value().first) && deadline == proposed->second;
        }},
        {"commit", {}, Nil, [&](auto) -> ScriptValue {
            current = std::move(proposed.value().first);
            current.loanInterestNext = proposed->second;
            proposed.reset();
            return {};
        }},
        {"reopen", {String}, Nil, [&](auto args) -> ScriptValue {
            const auto record = encodeSessionRecord(current, provider->content);
            const auto &selected = *choices.at(std::get<std::string>(args[0]));
            current = decodeSessionRecord(record, profile, selected);
            provider = std::make_unique<InterestProvider>(selected);
            return {};
        }},
        {"date", {}, Integer, [&](auto) { return std::int64_t(current.date); }},
        {"current_deadline", {}, Integer, [&](auto) { return std::int64_t(current.loanInterestNext.value()); }},
        {"staged_deadline", {}, Integer, [&](auto) { return std::int64_t(proposed.value().first.loanInterestNext.value()); }},
        {"successor", {}, Integer, [&](auto) { return std::int64_t(proposed.value().second); }},
        {"account_count", {}, Integer, [&](auto) { return std::int64_t(accounts.size()); }},
        {"account_number", {Integer}, Integer, [&](auto args) { return std::int64_t(account(args).number); }},
        {"account_bank", {Integer}, String, [&](auto args) { return account(args).bank; }},
        {"account_sender", {Integer}, String, [&](auto args) { return current.findComputer(account(args).bank)->name; }},
        {"current_loan", {Integer}, Integer, [&](auto args) {
            return std::int64_t(current.financialAccount(account(args)).value().loan);
        }},
        {"staged_loan", {Integer}, Integer, [&](auto args) {
            return std::int64_t(proposed.value().first.financialAccount(account(args)).value().loan);
        }},
        {"notice_count", {}, Integer, [&](auto) {
            return std::int64_t(proposed.value().first.messages.size()) - std::int64_t(current.messages.size());
        }},
        {"notice_number", {Integer, String}, Integer, [&](auto args) {
            return std::get<std::int64_t>(notice(args).body.arguments.at(std::get<std::string>(args[1])));
        }},
        {"notice_address", {Integer}, String, [&](auto args) {
            return std::get<std::string>(notice(args).body.arguments.at("address"));
        }},
        {"notice_sender", {Integer}, String, [&](auto args) { return notice(args).sender; }},
        {"notice_date", {Integer}, Integer, [&](auto args) { return std::int64_t(notice(args).date); }},
        {"fill_inbox", {Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto size = std::get<std::int64_t>(args[0]);
            if (size < 0 || size > 256) throw std::runtime_error("Invalid fixture inbox size");
            auto message = current.messages.front();
            while (current.messages.size() < static_cast<std::size_t>(size)) {
                message.id = current.mail->nextMessageId++;
                current.messages.push_back(message);
            }
            return {};
        }},
    }, {.hostCalls = 512});
    replay.invoke("run");
}

void run(const std::filesystem::path &root, const IcuData &data, const std::filesystem::path &base,
         const std::filesystem::path &evidence, const std::filesystem::path &examples) {
    const auto content = ContentSet::load({base}, &data);
    const OnboardingProfile profile{{"Agent", "schedule-fixture"},
                                    {0, false},
                                    OnboardingProfile::Stage::GatewayConnected,
                                    captureOnboardingIdentity(content)};
    auto legacy = createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                SessionRandom(12345));
    require(legacy.loanInterestNext.has_value(), "New world omitted its selected schedule");
    legacy.loanInterestNext.reset();
    legacy.date = GameDate::fromFields({2010, 12, 30, 23, 59, 59})->seconds();
    const auto prepared = prepareLoanInterestSchedule(content, legacy);
    require(prepared.loanInterestNext && !legacy.loanInterestNext &&
                prepared.randomSeed == legacy.randomSeed && prepared.account == legacy.account &&
                prepared.mail == legacy.mail && prepared.worldNextUpdate == legacy.worldNextUpdate &&
                prepared.messages.size() == legacy.messages.size(),
            "Schedule initialization changed unrelated state or the original candidate");
    auto known = legacy;
    known.loanInterestNext = 1;
    const auto noSeed = ContentSet::load({base, root / "seed-module-error"}, &data);
    require(prepareLoanInterestSchedule(noSeed, known).loanInterestNext == 1,
            "Known overdue deadline executed a module or was reset");
    rejects([&] { prepareLoanInterestSchedule(noSeed, legacy); });
    for (const auto name :
         {"seed-error", "seed-zero", "seed-past", "seed-overflow", "seed-type", "seed-host", "seed-budget"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        rejects([&] { prepareLoanInterestSchedule(selected, legacy); });
        require(!legacy.loanInterestNext, "Failed initialization changed caller state");
    }
    const auto shifted = ContentSet::load({base, root / "seed-custom"}, &data);
    require(prepareLoanInterestSchedule(shifted, legacy).loanInterestNext == legacy.date + 60,
            "Selected custom seed fell back to the default");
    auto end = legacy;
    end.date = UINT32_MAX;
    rejects([&] { prepareLoanInterestSchedule(content, end); });
    auto seedCancellation = std::make_shared<std::atomic_bool>(true);
    rejects([&] { prepareLoanInterestSchedule(content, legacy, seedCancellation); });
    known.loanInterestNext = 0;
    rejects([&] { prepareLoanInterestSchedule(content, known); });
    replayArithmetic(root, data, base, evidence, examples, content);
    BankLoanTerms terms(content);
    BankLoanInterest rule(content, terms);
    const auto first = rule.evaluate(input());
    for (const auto &[name, sender] : std::array{
             std::pair{"notice-v1", ""}, std::pair{"sender-saved", "Captured Bank"},
             std::pair{"sender-initializer", "Uplink International Bank"}}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        BankLoanInterest replacement(selected, terms);
        const auto charge = replacement.evaluate(input()).charges.front();
        require(charge.sender == sender && charge.interest == 5 && charge.loan == 3005,
                "Selected sender source or older notice provider contract changed");
    }
    const auto savedOnly = ContentSet::load({base, root / "sender-saved"}, &data);
    BankLoanInterest missingName(savedOnly, terms);
    auto withoutName = input();
    withoutName.accounts.front().computerName.reset();
    rejects([&] { missingName.evaluate(withoutName); });
    require(!missingName.checkActive(), "Missing selected sender did not retire the provider");
    auto bad = input();
    bad.deadline = 0;
    rejects([&] { rule.evaluate(bad); });
    bad = input();
    bad.accounts.front().address = std::string(24, 'a');
    rejects([&] { rule.evaluate(bad); });
    bad = input();
    bad.accounts.front().account = INT32_MIN;
    require(std::get<std::int64_t>(rule.evaluate(bad).charges.front().body.arguments.at("account")) == INT32_MIN,
            "Signed account number changed in interest notice");
    bad = input();
    bad.accounts.front().bank.key = "unowned:bank";
    rejects([&] { rule.evaluate(bad); });
    require(rule.checkActive() && rule.evaluate(input()) == first, "Caller rejection poisoned healthy evaluation");
    BankLoanInterest endOfCalendar(content, terms);
    auto last = input();
    last.deadline = UINT32_MAX;
    rejects([&] { endOfCalendar.evaluate(last); });
    require(!endOfCalendar.checkActive(), "Unrepresentable successor returned a partial charge");

    const auto custom = ContentSet::load({base, examples / "org.example.loan-interest"}, &data);
    BankLoanTerms customTerms(custom);
    BankLoanInterest capped(custom, customTerms);
    const auto cappedCharge = capped.evaluate(input());
    require(custom.providers().at(std::string(loanInterestTarget)) == "org.example.loan-interest:interest" &&
                !cappedCharge.charges.empty() && cappedCharge.charges.front().interest == 5 && cappedCharge.charges.front().loan == 3005 &&
                formatSessionText(custom, "en", cappedCharge.charges.front().subject) == "Capped interest charge",
            "Public replacement did not change the candidate and owned text");
    auto many = input(7200);
    for (int i = 1; i < 256; ++i) {
        auto account = many.accounts.front();
        account.account += i;
        many.accounts.push_back(std::move(account));
    }
    const auto maximum = rule.evaluate(many), maximumCapped = capped.evaluate(many);
    require(maximum.charges.size() == 256 && maximumCapped.charges.size() == 256,
            "Maximum Player list exceeded default/custom budgets");
    for (std::size_t i = 0; i < 256; ++i)
        require(maximum.charges[i].account == i && maximum.charges[i].interest == 419 &&
                    maximum.charges[i].loan == 7619 && maximumCapped.charges[i].interest == 5,
                "Player list charge order or per-account arithmetic changed");
    const auto reversed = ContentSet::load({base, root / "reverse"}, &data);
    BankLoanInterest reverse(reversed, terms);
    const auto reverseResult = reverse.evaluate(many);
    require(reverseResult.charges.size() == 256 && reverseResult.charges.front().account == 255 &&
                reverseResult.charges.back().account == 0 && reverseResult.charges.front().interest == 256,
            "Host replaced selected account order or hid reference facts");
    auto duplicate = many;
    duplicate.accounts[1] = duplicate.accounts[0];
    rejects([&] { rule.evaluate(duplicate); });
    many.accounts.push_back(many.accounts.back());
    rejects([&] { rule.evaluate(many); });
    require(rule.checkActive(), "Bad captured list retired a healthy provider");
    auto world = createSession(content, profile, Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    world.generation = 1;
    Test::addFinancialWorld(world);
    Test::addPlayerFinancialAccounts(world);
    world.worldSchedule.reset();
    world.validate(content);
    replaySettlement(root, content, custom, profile, world);
    {
        BankLoanInterest staged(content, terms);
        auto candidate = world;
        const auto original = encodeSessionRecord(candidate, content);
        auto settlement = staged.stageEvent(candidate, *world.loanInterestNext, LoanInterestPhase::Live);
        require(settlement.nextDeadline() == *world.loanInterestNext + 2592000 &&
                    encodeSessionRecord(candidate, content) == original,
                "Staging interest changed the candidate or its expected successor");
        ++candidate.account.loan;
        const auto changed = encodeSessionRecord(candidate, content);
        rejects([&] { staged.settleEvent(candidate, std::move(settlement)); });
        require(encodeSessionRecord(candidate, content) == changed,
                "Stale interest settlement changed the candidate");
    }
    for (const auto name : {"terms-error", "terms-overflow"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        BankLoanTerms failedTerms(selected);
        BankLoanInterest failed(selected, failedTerms);
        rejects([&] { failed.evaluate(input()); });
        require(!failed.checkActive(), "Rate dependency failure fell back or left interest active");
    }
    for (const auto name : {"schema", "feature", "signature", "requires-behavior", "module-host", "old-feature"})
        rejects([&] {
            const auto selected = ContentSet::load({base, root / name}, &data);
            BankLoanInterest invalid(selected, terms);
            invalid.evaluate(input());
        });
    for (const auto name : {"missing", "duplicate", "repeat-charge", "backward", "overflow-date", "negative",
                            "overflow-charge", "overflow-principal", "negative-index", "missing-index", "query-index",
                            "unowned", "wrong-arguments",
                            "error", "budget", "return-type", "missing-notice", "notice-without-charge",
                            "missing-notice-fields", "duplicate-notice", "duplicate-notice-argument", "sender-invalid"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        BankLoanInterest failed(selected, terms);
        rejects([&] { failed.evaluate(input()); });
        require(!failed.checkActive(), "Provider failure did not latch");
        rejects([&] { failed.evaluate(input()); });
    }
    const auto empty = ContentSet::load({base, root / "empty"}, &data);
    BankLoanInterest waived(empty, terms);
    require(waived.evaluate(input()).charges.empty(), "Explicit custom waiver fell back to the default");
    const auto stale = ContentSet::load({base, root / "stale-math"}, &data);
    BankLoanInterest scratch(stale, terms);
    (void)scratch.evaluate(input());
    rejects([&] { scratch.evaluate(input()); });
    require(!scratch.checkActive(), "Scratch numeric reference survived its invocation");
    auto token = std::make_shared<std::atomic_bool>(false);
    BankLoanInterest cancelled(content, terms, token);
    token->store(true);
    require(!cancelled.checkActive(), "Cancelled rule stayed active");
    rejects([&] { cancelled.evaluate(input()); });
    rejects([&] { BankLoanInterest stopped(content, terms, token); });
    std::cout << "Loan interest native arithmetic/notices, selected rates, replacements and failure lifetime passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 6)
            return 2;
        const IcuData data{std::filesystem::path(argv[2])};
        run(std::filesystem::path(argv[1]), data, std::filesystem::path(argv[3]), std::filesystem::path(argv[4]),
            std::filesystem::path(argv[5]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Loan interest: " << error.what() << '\n';
        return 1;
    }
}
