// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <string>

namespace HackerElite {
// Captured submission text, including keys that cannot name a canonical account.
struct BankRobberyAccountKey {
    std::string bank, account;
    bool operator==(const BankRobberyAccountKey &) const = default;
};
struct BankRobberyRequest {
    BankRobberyAccountKey source, destination;
    std::int32_t amount = 0;
    void validate() const;
    bool operator==(const BankRobberyRequest &) const = default;
};
}
