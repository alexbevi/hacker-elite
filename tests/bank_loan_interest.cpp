// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_loan_interest.h"
#include "game/game_date.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <array>
#include <fstream>
#include <iostream>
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
    return {loan,
            1256947200,
            "1.2.3.4",
            12345,
            {"org.hackerelite.base:session.initialize", "org.hackerelite.base:session.host.bank", {}}};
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
    for (const auto &[date, expected] :
         std::array{std::pair{GameDateFields{2010, 3, 23, 23, 59, 59}, GameDateFields{2010, 3, 24, 0, 0, 0}},
                    std::pair{GameDateFields{2010, 3, 24, 0, 0, 0}, GameDateFields{2010, 3, 24, 0, 0, 0}},
                    std::pair{GameDateFields{2010, 3, 24, 0, 0, 1}, GameDateFields{2010, 4, 24, 0, 0, 0}},
                    std::pair{GameDateFields{2010, 2, 30, 12, 0, 0}, GameDateFields{2010, 3, 24, 0, 0, 0}},
                    std::pair{GameDateFields{2010, 12, 30, 23, 59, 59}, GameDateFields{2011, 1, 24, 0, 0, 0}}}) {
        legacy.date = GameDate::fromFields(date)->seconds();
        const auto prepared = prepareLoanInterestSchedule(content, legacy);
        require(prepared.loanInterestNext == GameDate::fromFields(expected)->seconds() && !legacy.loanInterestNext &&
                    prepared.randomSeed == legacy.randomSeed && prepared.account == legacy.account &&
                    prepared.mail == legacy.mail && prepared.worldNextUpdate == legacy.worldNextUpdate &&
                    prepared.messages.size() == legacy.messages.size(),
                "Schedule phase or initialization-only ownership differs");
    }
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
    nlohmann::json ledger;
    std::ifstream(evidence) >> ledger;
    BankLoanTerms terms(content);
    for (const auto &v : ledger.at("arithmetic_vectors")) {
        BankLoanInterest rule(content, terms);
        const auto value = input(v.at("loan").get<std::int32_t>());
        if (!v.at("representable_nonnegative_loan").get<bool>()) {
            rejects([&] { rule.evaluate(value); });
            require(!rule.checkActive(), "Overflow left the rule active");
            continue;
        }
        const auto result = rule.evaluate(value);
        require(result.nextDeadline == value.deadline + 2592000 && result.charge &&
                    result.charge->interest == v.at("interest") && result.charge->loan == v.at("native_loan_after"),
                "Native threshold, binary80/truncation or successor differs");
    }
    BankLoanInterest rule(content, terms);
    const auto first = rule.evaluate(input());
    require(first.charge && first.charge->interest == 50 && first.charge->loan == 3050, "First compounding failed");
    auto secondInput = input(first.charge->loan);
    secondInput.deadline = first.nextDeadline;
    const auto second = rule.evaluate(secondInput);
    require(second.charge && second.charge->interest == 101 && second.charge->loan == 3151 &&
                second.nextDeadline == first.nextDeadline + 2592000,
            "Successor ignored compounded principal");
    const auto &notice = *first.charge;
    const auto bank = formatSessionText(content, "en", input().bank);
    require(formatSessionText(content, "en", notice.subject) == "Interest charged" &&
                formatSessionText(content, "en", notice.body) ==
                    "You have been charged interest on the following account:\nIP : 1.2.3.4\nBANK : " + bank +
                        "\nACCNO : 12345\n\nYou have been charged 50c extra on your loan.Your new loan is 3050c.",
            "Native notice wording, whitespace or integer formatting differs");
    const auto fallback = formatSessionText(content, "fr", notice.body);
    require(!fallback.empty() && fallback.find(formatSessionText(content, "fr", input().bank)) != fallback.npos &&
                formatSessionText(content, "fr", notice.body) == formatSessionText(content, "en", notice.body),
            "Owned bank reference or locale fallback failed");
    const auto translated = ContentSet::load({base, root / "translation"}, &data);
    BankLoanTerms translatedTerms(translated);
    BankLoanInterest translatedRule(translated, translatedTerms);
    const auto translatedCharge = translatedRule.evaluate(input());
    require(translated.sha256() == content.sha256() && translatedCharge == first &&
                formatSessionText(translated, "en", translatedCharge.charge->body).starts_with("Localized: "),
            "Catalog-only replacement changed gameplay or lost the owned recipe");
    const auto zero = rule.evaluate(input(0));
    require(!zero.charge && zero.nextDeadline == first.nextDeadline, "Zero loan charged or lost its successor");
    const auto tiny = rule.evaluate(input(1));
    require(tiny.charge && !tiny.charge->interest && tiny.charge->loan == 1, "Zero-truncated interest lost its notice");
    auto bad = input(-1);
    require(!rule.evaluate(bad).charge,"Negative captured loan accrued default interest");
    bad = input();
    bad.deadline = 0;
    rejects([&] { rule.evaluate(bad); });
    bad = input();
    bad.address = std::string(24, 'a');
    rejects([&] { rule.evaluate(bad); });
    bad = input();
    bad.account = INT32_MIN;
    require(std::get<std::int64_t>(rule.evaluate(bad).charge->body.arguments.at("account")) == INT32_MIN,
            "Signed account number changed in interest notice");
    bad = input();
    bad.bank.key = "unowned:bank";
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
                cappedCharge.charge && cappedCharge.charge->interest == 5 && cappedCharge.charge->loan == 3005 &&
                formatSessionText(custom, "en", cappedCharge.charge->subject) == "Capped interest charge",
            "Public replacement did not change the candidate and owned text");
    const auto lower = ContentSet::load({base, examples / "org.example.loan-terms"}, &data);
    BankLoanTerms lowerTerms(lower);
    BankLoanInterest selectedTerms(lower, lowerTerms);
    require(selectedTerms.evaluate(input()).charge->interest == 42 && lowerTerms.annualRate(3000) == 17,
            "Charge bypassed the selected annual-rate authority");
    for (const auto name : {"terms-error", "terms-overflow"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        BankLoanTerms failedTerms(selected);
        BankLoanInterest failed(selected, failedTerms);
        rejects([&] { failed.evaluate(input()); });
        require(!failed.checkActive(), "Rate dependency failure fell back or left interest active");
    }
    for (const auto name : {"schema", "feature", "signature", "requires-behavior", "module-host"})
        rejects([&] {
            const auto selected = ContentSet::load({base, root / name}, &data);
            BankLoanInterest invalid(selected, terms);
        });
    for (const auto name : {"missing", "duplicate", "repeat-charge", "backward", "overflow-date", "negative",
                            "overflow-charge", "unowned", "wrong-arguments", "error", "budget", "return-type"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        BankLoanInterest failed(selected, terms);
        rejects([&] { failed.evaluate(input()); });
        require(!failed.checkActive(), "Provider failure did not latch");
        rejects([&] { failed.evaluate(input()); });
    }
    const auto empty = ContentSet::load({base, root / "empty"}, &data);
    BankLoanInterest waived(empty, terms);
    require(!waived.evaluate(input()).charge, "Explicit custom waiver fell back to the default");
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
