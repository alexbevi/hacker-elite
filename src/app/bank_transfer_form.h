// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/bank_transfer.h"

namespace HackerElite {
struct BankTransferForm {
    std::string sourceAccount, destinationBank, destinationAccount, amount;
};
enum class BankTransferFormOutcome { Ready, Placeholder, InvalidAmount };
struct ParsedBankTransferForm {
    BankTransferFormOutcome outcome;
    BankTransferLookupRequest request;
};
// Protocol truncation does not modify displayed captions or normalize account keys.
ParsedBankTransferForm parseBankTransferForm(std::string_view sourceBank, const BankTransferForm &form,
                                            std::string_view placeholder);
} // namespace HackerElite
