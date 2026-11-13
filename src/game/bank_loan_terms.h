// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include <cstdint>

namespace HackerElite {
// One selected, host-free rule per prepared session; the VM owns its program.
// Rates are whole percentages; this rule does not charge interest or store state.
class BankLoanTerms {
public:
    explicit BankLoanTerms(const ContentSet &content, ScriptCancellation cancellation = {});
    BankLoanTerms(const BankLoanTerms &) = delete;
    BankLoanTerms &operator=(const BankLoanTerms &) = delete;
    std::int32_t annualRate(std::int32_t loan);
    bool checkActive();
    void cancel() noexcept;

private:
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    bool _failed = false;
};
} // namespace HackerElite
