// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "i18n/message.h"

#include <optional>

namespace HackerElite::ContentDetail {

struct CatalogEntry {
    std::string text;
    MessageSignature signature;
    std::optional<Message> formatter;
    bool compatible(const CatalogEntry &other) const {
        return formatter.has_value() == other.formatter.has_value() && signature == other.signature;
    }
};

using Catalog = std::map<std::string, CatalogEntry, std::less<>>;

} // namespace HackerElite::ContentDetail
