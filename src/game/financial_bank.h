// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/access_log.h"
#include "game/session_account.h"
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace HackerElite {
// The surrounding session binds this tag to its existing current account.
// It never carries a second balance, loan, credential or purchase-log bank.
struct CurrentFinancialAccount {
    bool operator==(const CurrentFinancialAccount &) const = default;
};
struct OwnedFinancialAccount {
    std::uint32_t person = 0;
    std::int32_t balance = 0, loan = 0;
    AccessLogBank logs;
    bool operator==(const OwnedFinancialAccount &) const = default;
};
struct PlayerFinancialAccount {
    std::int32_t balance = 0, loan = 0;
    SessionAccountLogBank logs;
    bool operator==(const PlayerFinancialAccount &) const = default;
};
struct FinancialAccount {
    std::int32_t number = 0;
    // Password/Security remain in the computer's canonical RecordBank.
    std::variant<OwnedFinancialAccount, CurrentFinancialAccount, PlayerFinancialAccount> value;
    // Accounts opened by the Player can carry a name independent of the login record.
    std::optional<std::string> holder{};
    void validate() const;
    bool operator==(const FinancialAccount &) const = default;
};

// Accounts retain native decimal-key tree preorder, independently of the
// computer's sorted login records. Lookup pointers expire when accounts change
// or this value is replaced.
class FinancialBank {
  public:
    static constexpr std::size_t maxAccounts = 256;
    explicit FinancialBank(std::optional<std::int32_t> previousNumber = {});
    static FinancialBank restore(std::vector<FinancialAccount> accounts,
                                 std::optional<std::int32_t> previousNumber);
    const auto &entries() const { return _accounts; }
    auto previousNumber() const { return _previousNumber; }
    const FinancialAccount *find(std::int32_t number) const;
    const FinancialAccount *findExact(std::string_view key) const;
    // Internal history-owner access; null for another kind or absent reference.
    // Borrowed until account entries or this bank change. Grants no authority.
    AccessLogBank *ownedLogs(std::int32_t number);
    SessionAccountLogBank *playerLogs(std::int32_t number);
    // Lua chooses the number. Successful creation publishes it as the cursor;
    // unknown cursors and duplicate numbers reject without changing the bank.
    void insert(FinancialAccount account);
    // Raw account logs cannot be appended through the current-account reference.
    void appendLog(std::int32_t number, AccessLog log);
    void validate() const;
    bool operator==(const FinancialBank &) const = default;

  private:
    std::optional<std::int32_t> _previousNumber;
    std::vector<FinancialAccount> _accounts;
};
} // namespace HackerElite
