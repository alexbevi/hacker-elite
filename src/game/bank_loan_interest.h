// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/bank_loan_terms.h"
#include "game/session_state.h"
#include "scripts/extended_math.h"

namespace HackerElite {
inline constexpr std::string_view loanInterestTarget = "org.hackerelite.base:bank.loan-interest";
// Initialize only a missing deadline on a copied candidate. Record inspection
// never calls this; a known deadline is preserved even when already overdue.
SessionState prepareLoanInterestSchedule(const ContentSet &content, const SessionState &state,
                                         ScriptCancellation cancellation = {});
struct LoanInterestInput {
    std::int32_t loan;
    std::uint32_t deadline;
    std::string address;
    std::uint32_t account;
    SessionText bank;
};
struct LoanInterestCharge {
    std::int32_t interest, loan;
    SessionText subject, body;
    bool operator==(const LoanInterestCharge &) const = default;
};
struct LoanInterestEvaluation {
    std::uint32_t nextDeadline;
    std::optional<LoanInterestCharge> charge;
    bool operator==(const LoanInterestEvaluation &) const = default;
};

// Evaluates one admitted event, without publishing state or checking whether it
// is due. ContentSet and the selected terms owner must outlive this rule.
class BankLoanInterest {
public:
    BankLoanInterest(const ContentSet &content, BankLoanTerms &terms, ScriptCancellation cancellation = {});
    BankLoanInterest(const BankLoanInterest &) = delete;
    BankLoanInterest &operator=(const BankLoanInterest &) = delete;
    LoanInterestEvaluation evaluate(const LoanInterestInput &input);
    bool checkActive();
    void cancel() noexcept { fail(); }

private:
    void active() const;
    void clear() noexcept;
    void fail() noexcept;
    const ContentSet *_content;
    BankLoanTerms *_terms;
    ScriptCancellation _cancellation;
    ScriptExtendedMath _math;
    std::unique_ptr<BehaviorInstance> _instance;
    const LoanInterestInput *_input = nullptr;
    std::optional<LoanInterestEvaluation> _pending;
    bool _failed = false;
};
} // namespace HackerElite
