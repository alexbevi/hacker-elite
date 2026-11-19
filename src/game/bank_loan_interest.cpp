// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_loan_interest.h"
#include <array>
#include <limits>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value)
        throw std::runtime_error("Invalid loan-interest contract, input or candidate");
}
void text(std::string_view value, std::size_t maximum) {
    require(!value.empty() && value.size() <= maximum && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
void contract(const ContentSet &content) {
    const auto selected = content.behavior(loanInterestTarget);
    const auto evaluate = selected.declaration.exports.find("evaluate");
    const auto initialize = selected.declaration.exports.find("initialize");
    require(selected.requirements.contains("bank-loan-interest-v2") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 2 && initialize != selected.declaration.exports.end() &&
            initialize->second.arguments == std::vector{ScriptKind::Integer} &&
            initialize->second.result == ScriptKind::Integer && evaluate != selected.declaration.exports.end() &&
            evaluate->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer} &&
            evaluate->second.result == ScriptKind::Nil);
}
} // namespace
SessionState prepareLoanInterestSchedule(const ContentSet &content, const SessionState &state,
                                         ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw std::runtime_error("Loan-interest preparation cancelled");
    };
    stopped();
    state.validate(content);
    contract(content);
    if (state.loanInterestNext)
        return state;
    auto instance = content.activate(loanInterestTarget, {}, cancellation);
    const std::array<ScriptValue, 1> args{std::int64_t(state.date)};
    const auto next = std::get<std::int64_t>(instance->invoke("initialize", args, cancellation));
    stopped();
    require(next >= state.date && next > 0 && next <= std::numeric_limits<std::uint32_t>::max());
    auto candidate = state;
    candidate.loanInterestNext = static_cast<std::uint32_t>(next);
    return candidate;
}
BankLoanInterest::BankLoanInterest(const ContentSet &content, BankLoanTerms &terms, ScriptCancellation cancellation)
    : _content(&content), _terms(&terms), _cancellation(std::move(cancellation)) {
    contract(content);
    auto hosts = _math.bindings();
    hosts.push_back({"annual_rate", {}, ScriptKind::Integer, [this](std::span<const ScriptValue>) -> ScriptValue {
                         active();
                         return std::int64_t(_terms->annualRate(_input->loan));
                     }});
    hosts.push_back({"schedule",
                     {ScriptKind::Integer},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         active();
                         const auto next = std::get<std::int64_t>(values[0]);
                         require(!_pending->nextDeadline && next > _input->deadline &&
                                 next <= std::numeric_limits<std::uint32_t>::max());
                         _pending->nextDeadline = static_cast<std::uint32_t>(next);
                         return {};
                     }});
    hosts.push_back(
        {"charge",
         {ScriptKind::Integer, ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [this](std::span<const ScriptValue> values) -> ScriptValue {
             active();
             const auto amount = std::get<std::int64_t>(values[0]);
             require(!_pending->charge && amount >= 0 && amount <= INT32_MAX &&
                     amount + _input->loan >= 0 && amount + _input->loan <= INT32_MAX);
             const auto loan = static_cast<std::int32_t>(amount + _input->loan);
             const auto &subject = std::get<std::string>(values[1]), &body = std::get<std::string>(values[2]);
             text(subject, 255);
             text(body, 255);
             LoanInterestCharge charge{static_cast<std::int32_t>(amount),
                                       loan,
                                       {std::string(loanInterestTarget), subject, {}},
                                       {std::string(loanInterestTarget),
                                        body,
                                        {{"address", _input->address},
                                         {"account", std::int64_t(_input->account)},
                                         {"interest", amount},
                                         {"loan", std::int64_t(loan)}},
                                        {{"bank", _input->bank}}}};
             require(formatSessionText(*_content, "en", charge.subject).size() <= 127 &&
                     formatSessionText(*_content, "en", charge.body).size() <= 32768);
             _pending->charge = std::move(charge);
             return {};
         }});
    _instance = content.activate(loanInterestTarget, std::move(hosts), _cancellation);
}
void BankLoanInterest::active() const { require(_input && _pending); }
void BankLoanInterest::clear() noexcept {
    _math.end();
    _input = nullptr;
    _pending.reset();
}
void BankLoanInterest::fail() noexcept {
    _failed = true;
    clear();
    if (_instance)
        _instance->cancel();
}
bool BankLoanInterest::checkActive() {
    if (!_failed && ((_cancellation && _cancellation->load()) || !_terms->checkActive()))
        fail();
    return !_failed;
}
LoanInterestEvaluation BankLoanInterest::evaluate(const LoanInterestInput &input) {
    require(!_input && input.deadline &&
            input.bank.references.empty());
    text(input.address, 23);
    (void)formatSessionText(*_content, "en", input.bank);
    if (!checkActive())
        throw std::runtime_error("Loan-interest rule is inactive");
    try {
        _input = &input;
        _pending = LoanInterestEvaluation{};
        _math.begin();
        const std::array<ScriptValue, 2> args{std::int64_t(input.loan), std::int64_t(input.deadline)};
        _instance->invoke("evaluate", args, _cancellation);
        require(checkActive() && _pending && _pending->nextDeadline);
        auto result = std::move(*_pending);
        clear();
        return result;
    } catch (const std::exception &error) {
        fail();
        throw std::runtime_error("Loan-interest provider '" + _instance->provider() + "' failed: " + error.what());
    } catch (...) {
        fail();
        throw;
    }
}
} // namespace HackerElite
