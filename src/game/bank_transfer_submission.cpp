// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_transfer_submission.h"
#include "i18n/utf8.h"
#include <stdexcept>

namespace HackerElite {
void BankTransferSubmission::validate() const {
    for (const auto *key : {&source, &destination})
        for (const auto *value : {&key->bank, &key->account})
            if (value->size() > 127 || value->find('\0') != value->npos || !validUtf8(*value))
                throw std::runtime_error("Invalid bank transfer submission");
}
}
