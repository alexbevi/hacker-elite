// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/bank_transfer_form.h"
#include <charconv>

namespace HackerElite {
namespace {
std::optional<FinancialAccountReference> account(std::string_view bank, std::string_view key) {
    std::int32_t number;
    const auto parsed = std::from_chars(key.data(), key.data() + key.size(), number);
    if (parsed.ec != std::errc{} || parsed.ptr != key.data() + key.size() || key != std::to_string(number)) return {};
    return FinancialAccountReference{std::string(bank), number};
}
std::optional<std::int32_t> amount(std::string_view value) {
    const auto space = [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; };
    std::size_t i = 0;
    while (i < value.size() && space(value[i])) ++i;
    bool negative = false;
    if (i < value.size() && (value[i] == '-' || value[i] == '+')) negative = value[i++] == '-';
    const auto first = i;
    std::int64_t number = 0;
    const std::int64_t limit = std::int64_t(INT32_MAX) + negative;
    while (i < value.size() && value[i] >= '0' && value[i] <= '9') {
        number = number * 10 + (value[i++] - '0');
        if (number > limit) return {};
    }
    if (i == first) return {};
    return static_cast<std::int32_t>(negative ? -number : number);
}
} // namespace
ParsedBankTransferForm parseBankTransferForm(std::string_view sourceBank, const BankTransferForm &form,
                                            std::string_view placeholder) {
    const auto targetKey = std::string_view(form.destinationAccount).substr(0, 15);
    const auto value = std::string_view(form.amount).substr(0, 15);
    if (targetKey == placeholder.substr(0, 15) || value == placeholder.substr(0, 15))
        return {BankTransferFormOutcome::Placeholder, {}};
    const auto number = amount(value);
    if (!number) return {BankTransferFormOutcome::InvalidAmount, {}};
    return {BankTransferFormOutcome::Ready,
        {account(sourceBank, std::string_view(form.sourceAccount).substr(0, 15)),
         account(std::string_view(form.destinationBank).substr(0, 23), targetKey), *number}};
}
} // namespace HackerElite
