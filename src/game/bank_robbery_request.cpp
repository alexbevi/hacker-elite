// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_robbery_request.h"
#include "i18n/utf8.h"
#include <stdexcept>

namespace HackerElite {
void BankRobberyRequest::validate() const {
    for (const auto *key : {&source, &destination})
        for (const auto *value : {&key->bank, &key->account})
            if (value->size() > 127 || value->find('\0') != value->npos || !validUtf8(*value))
                throw std::runtime_error("Invalid bank robbery request");
}
}
