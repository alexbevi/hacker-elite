// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace HackerElite {
struct FinancialLog {
    std::uint32_t date = 0;
    std::string source, owner;
    std::int32_t type = 0, suspicious = 0;
    // A null native data pointer differs from an allocated empty string.
    std::array<std::optional<std::string>, 3> data{};
    void validate() const;
    bool operator==(const FinancialLog &) const = default;
};
struct FinancialLogPair {
    std::optional<FinancialLog> visible, original;
    bool operator==(const FinancialLogPair &) const = default;
};
class FinancialLogBank {
  public:
    static constexpr std::size_t maxSlots = 4096, maxDataBytes = 32768;
    static FinancialLogBank restore(std::vector<FinancialLogPair> logs);
    const auto &entries() const { return _logs; }
    // Appends at the array extent and owns an independent original copy.
    void append(FinancialLog log);
    void validate() const;
    bool operator==(const FinancialLogBank &) const = default;

  private:
    std::vector<FinancialLogPair> _logs;
};
// The surrounding session binds this tag to its existing current account.
// It never carries a second balance, loan, credential or purchase-log bank.
struct CurrentFinancialAccount {
    bool operator==(const CurrentFinancialAccount &) const = default;
};
struct OwnedFinancialAccount {
    std::uint32_t person = 0;
    std::int32_t balance = 0, loan = 0;
    FinancialLogBank logs;
    bool operator==(const OwnedFinancialAccount &) const = default;
};
struct FinancialAccount {
    std::int32_t number = 0;
    // Password/Security remain in the computer's canonical RecordBank.
    std::variant<OwnedFinancialAccount, CurrentFinancialAccount> value;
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
    // Lua chooses the number. Successful creation publishes it as the cursor;
    // unknown cursors and duplicate numbers reject without changing the bank.
    void insert(FinancialAccount account);
    // Raw account logs cannot be appended through the current-account reference.
    void appendLog(std::int32_t number, FinancialLog log);
    void validate() const;
    bool operator==(const FinancialBank &) const = default;

  private:
    std::optional<std::int32_t> _previousNumber;
    std::vector<FinancialAccount> _accounts;
};
} // namespace HackerElite
