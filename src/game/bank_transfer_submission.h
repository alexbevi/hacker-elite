// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <string>

namespace HackerElite {
// Captured submission text, including keys that cannot name a canonical account.
struct BankTransferAccountKey {
    std::string bank, account;
    bool operator==(const BankTransferAccountKey &) const = default;
};
struct BankTransferSubmission {
    BankTransferAccountKey source, destination;
    std::int32_t amount = 0;
    void validate() const;
    bool operator==(const BankTransferSubmission &) const = default;
};
}
