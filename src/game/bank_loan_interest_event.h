// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/bank_loan_interest.h"

namespace HackerElite {

class LoanInterestEvent {
public:
    LoanInterestEvent(BankLoanInterest &interest, SessionState &candidate, const WorldEvent &event,
                      LoanInterestPhase phase)
        : _interest(interest), _candidate(candidate), _event(event), _phase(phase) {}
    LoanInterestEvent(const LoanInterestEvent &) = delete;
    LoanInterestEvent &operator=(const LoanInterestEvent &) = delete;

    enum class LegacyMode { Immediate, Original, Staged };
    void bindSelected(std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler, bool effectRegistered);
    void bindLegacy(std::vector<ScriptHostFunction> &actions, LegacyMode mode,
                    std::function<std::string()> selectRule);
    void finish() const;

private:
    ScriptValue prepare(std::string_view rule);
    void settle();
    void claimBindings();
    void bindSettlement(std::vector<ScriptHostFunction> &actions, ScriptHostFunction prepare);

    BankLoanInterest &_interest;
    SessionState &_candidate;
    const WorldEvent &_event;
    LoanInterestPhase _phase;
    std::optional<BankLoanInterest::Settlement> _pending;
    std::optional<std::uint32_t> _nextDeadline;
    bool _bound = false;
};

}
