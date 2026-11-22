// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/financial_bank.h"
#include "i18n/utf8.h"
#include <algorithm>
#include <stdexcept>
#include <string_view>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value)
        throw std::runtime_error("Invalid financial bank fields or order");
}
void preorder(const std::vector<std::string> &keys, std::size_t &index, std::optional<std::string_view> lower,
              std::optional<std::string_view> upper) {
    if (index == keys.size())
        return;
    const std::string_view key = keys[index];
    if ((lower && key <= *lower) || (upper && key >= *upper))
        return;
    ++index;
    preorder(keys, index, lower, key);
    preorder(keys, index, key, upper);
}
} // namespace
void FinancialAccount::validate() const {
    require(!value.valueless_by_exception());
    if (holder)
        require(!std::holds_alternative<OwnedFinancialAccount>(value) && !holder->empty() &&
                holder->size() <= 32 && holder->find('\0') == holder->npos && validUtf8(*holder));
    if (const auto *owned = std::get_if<OwnedFinancialAccount>(&value)) {
        require(owned->person != 0);
        owned->logs.validate();
    } else if (const auto *player = std::get_if<PlayerFinancialAccount>(&value)) {
        player->logs.validate();
    }
}
FinancialBank::FinancialBank(std::optional<std::int32_t> previousNumber) : _previousNumber(previousNumber) {}
FinancialBank FinancialBank::restore(std::vector<FinancialAccount> accounts,
                                     std::optional<std::int32_t> previousNumber) {
    FinancialBank bank(previousNumber);
    bank._accounts = std::move(accounts);
    bank.validate();
    return bank;
}
const FinancialAccount *FinancialBank::find(std::int32_t number) const {
    const auto found = std::ranges::find(_accounts, number, &FinancialAccount::number);
    return found == _accounts.end() ? nullptr : &*found;
}
const FinancialAccount *FinancialBank::findExact(std::string_view key) const {
    const auto found = std::ranges::find_if(_accounts,[&](const auto &entry) { return std::to_string(entry.number) == key; });
    return found == _accounts.end() ? nullptr : &*found;
}
AccessLogBank *FinancialBank::ownedLogs(std::int32_t number) {
    const auto found = std::ranges::find(_accounts,number,&FinancialAccount::number);
    if (found == _accounts.end()) return nullptr;
    auto *owned = std::get_if<OwnedFinancialAccount>(&found->value);
    return owned ? &owned->logs : nullptr;
}
SessionAccountLogBank *FinancialBank::playerLogs(std::int32_t number) {
    const auto found = std::ranges::find(_accounts,number,&FinancialAccount::number);
    if (found == _accounts.end()) return nullptr;
    auto *player = std::get_if<PlayerFinancialAccount>(&found->value);
    return player ? &player->logs : nullptr;
}
void FinancialBank::insert(FinancialAccount account) {
    account.validate();
    require(_previousNumber.has_value() && _accounts.size() < maxAccounts && !find(account.number));
    if (std::holds_alternative<CurrentFinancialAccount>(account.value))
        require(std::ranges::none_of(_accounts, [](const auto &entry) {
            return std::holds_alternative<CurrentFinancialAccount>(entry.value);
        }));
    const auto key = std::to_string(account.number);
    std::size_t begin = 0, end = _accounts.size();
    while (begin < end) {
        const auto root = std::to_string(_accounts[begin].number);
        auto right = begin + 1;
        while (right < end && std::to_string(_accounts[right].number) < root)
            ++right;
        if (key < root) {
            ++begin;
            end = right;
        } else {
            begin = right;
        }
    }
    const auto number = account.number;
    _accounts.insert(_accounts.begin() + begin, std::move(account));
    _previousNumber = number;
}
void FinancialBank::appendLog(std::int32_t number, AccessLog log) {
    if (auto *logs = playerLogs(number)) { logs->appendRaw(std::move(log)); return; }
    auto *logs = ownedLogs(number);
    require(logs);
    logs->append(std::move(log));
}
void FinancialBank::validate() const {
    require(_accounts.size() <= maxAccounts);
    std::vector<std::string> keys;
    unsigned current = 0;
    for (const auto &account : _accounts) {
        account.validate();
        keys.push_back(std::to_string(account.number));
        current += std::holds_alternative<CurrentFinancialAccount>(account.value);
    }
    require(current <= 1);
    std::size_t index = 0;
    preorder(keys, index, {}, {});
    require(index == keys.size());
}
} // namespace HackerElite
