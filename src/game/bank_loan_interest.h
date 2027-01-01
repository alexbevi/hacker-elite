// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/bank_loan_terms.h"
#include "game/session_state.h"
#include "scripts/extended_math.h"
#include <array>
#include <utility>

namespace HackerElite {
inline constexpr std::string_view loanInterestTarget = "hacker-elite:bank.loan-interest";
// Initialize only a missing deadline on a copied candidate. Record inspection
// never calls this; a known deadline is preserved even when already overdue.
SessionState prepareLoanInterestSchedule(const ContentSet &content, const SessionState &state,
                                         ScriptCancellation cancellation = {});
struct LoanInterestAccount {
    std::int32_t loan;
    std::string address;
    std::int32_t account;
    SessionText bank;
    std::optional<std::string> computerName{};
    bool operator==(const LoanInterestAccount &) const = default;
};
struct LoanInterestInput {
    std::uint32_t deadline;
    std::vector<LoanInterestAccount> accounts;
};
struct LoanInterestCharge {
    std::size_t account;
    std::int32_t interest, loan;
    SessionText subject, body;
    std::string sender{};
    bool operator==(const LoanInterestCharge &) const = default;
};
struct LoanInterestEvaluation {
    std::uint32_t nextDeadline;
    std::vector<LoanInterestCharge> charges;
    bool operator==(const LoanInterestEvaluation &) const = default;
};
enum class LoanInterestPhase { Live, WarmUp, OpeningMenu };
// Evaluates one admitted event, without publishing state or checking whether it
// is due. ContentSet and the selected terms owner must outlive this rule.
class BankLoanInterest {
public:
    BankLoanInterest(const ContentSet &content, BankLoanTerms &terms, ScriptCancellation cancellation = {});
    BankLoanInterest(const BankLoanInterest &) = delete;
    BankLoanInterest &operator=(const BankLoanInterest &) = delete;
    LoanInterestEvaluation evaluate(const LoanInterestInput &input);

    class Settlement {
    public:
        Settlement(Settlement &&) = default;
        Settlement(const Settlement &) = delete;
        std::uint32_t nextDeadline() const { return _evaluation.nextDeadline; }

    private:
        friend class BankLoanInterest;
        Settlement(LoanInterestInput input, LoanInterestEvaluation evaluation, bool includeAccounts)
            : _input(std::move(input)), _evaluation(std::move(evaluation)), _includeAccounts(includeAccounts) {}
        LoanInterestInput _input;
        LoanInterestEvaluation _evaluation;
        bool _includeAccounts;
    };

    Settlement stageEvent(const SessionState &state, std::uint32_t deadline, LoanInterestPhase phase,
                          std::string_view target = loanInterestTarget);
    // Apply only to the event's private world candidate after rechecking its accounts.
    void settleEvent(SessionState &candidate, Settlement settlement);
    bool checkActive();
    void cancel() noexcept { fail(); }

private:
    LoanInterestEvaluation evaluate(const LoanInterestInput &input, std::string_view target);
    void selectRule(std::string_view target);
    void addStagedChargeBindings(std::vector<ScriptHostFunction> &hosts, const ResolvedBehavior &selected);
    void addNoticeBindings(std::vector<ScriptHostFunction> &hosts, bool selectSender);
    LoanInterestCharge &stageCharge(std::int64_t index, std::int64_t amount,
                                    std::optional<std::int64_t> resultingLoan = std::nullopt);
    std::int64_t capitalize(std::int32_t principal, std::int64_t amount);
    void setNotice(LoanInterestCharge &charge, const std::string &subject, const std::string &body);
    std::string resolveSender(const LoanInterestAccount &account, std::string_view source);
    void validateNotice(const LoanInterestCharge &charge) const;
    void active() const;
    const LoanInterestAccount &account(std::int64_t index) const;
    void clear() noexcept;
    void fail() noexcept;
    const ContentSet *_content;
    BankLoanTerms *_terms;
    ScriptCancellation _cancellation;
    ScriptExtendedMath _math;
    std::unique_ptr<BehaviorInstance> _instance;
    std::unique_ptr<BehaviorInstance> _principalRule;
    std::string _target;
    std::array<std::optional<std::string>, 2> _senderSources;
    const LoanInterestInput *_input = nullptr;
    std::optional<LoanInterestEvaluation> _pending;
    bool _failed = false;
};
} // namespace HackerElite
