// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_loan_terms.h"
#include <array>
#include <limits>
#include <stdexcept>

namespace HackerElite {
BankLoanTerms::BankLoanTerms(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior("org.hackerelite.base:bank.loan-terms");
    const auto operation = selected.declaration.exports.find("annual_rate");
    if (!selected.requirements.contains("bank-loan-terms-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 1 || operation == selected.declaration.exports.end() ||
        operation->second.arguments != std::vector{ScriptKind::Integer} || operation->second.result != ScriptKind::Integer)
        throw std::runtime_error("Bank loan terms require bank-loan-terms-v1 and annual_rate(integer) -> integer");
    _instance = content.activate("org.hackerelite.base:bank.loan-terms", {}, _cancellation);
}
void BankLoanTerms::cancel() noexcept {
    _failed = true;
    _instance->cancel();
}
bool BankLoanTerms::checkActive() {
    if (_cancellation && _cancellation->load()) cancel();
    return !_failed;
}
std::int32_t BankLoanTerms::annualRate(std::int32_t loan) {
    if (loan < 0)
        throw std::invalid_argument("Loan principal must be nonnegative");
    if (!checkActive())
        throw std::runtime_error("Bank loan terms are inactive");
    try {
        const std::array<ScriptValue, 1> arguments{std::int64_t(loan)};
        const auto result = std::get<std::int64_t>(_instance->invoke("annual_rate", arguments, _cancellation));
        if ((_cancellation && _cancellation->load()) || result < 0 || result > std::numeric_limits<std::int32_t>::max())
            throw std::runtime_error("Bank loan terms returned an invalid rate or were cancelled");
        return static_cast<std::int32_t>(result);
    } catch (...) {
        cancel();
        throw std::runtime_error("Bank loan terms evaluation failed");
    }
}
} // namespace HackerElite
