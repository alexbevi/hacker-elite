// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <unicode/locid.h>

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <string>
#include <string_view>

namespace HackerElite::Detail {

inline icu::Locale textLocale(std::string_view tag, std::string_view operation) {
    const auto fail = [&](std::string_view reason) {
        throw std::runtime_error(std::string(operation) + ": " + std::string(reason));
    };
    if (tag.empty() || tag.size() > 32 || !std::all_of(tag.begin(), tag.end(), [](char c) {
            return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
        }))
        fail("Expected a lowercase language tag of at most 32 bytes");
    UErrorCode status = U_ZERO_ERROR;
    auto locale = icu::Locale::forLanguageTag(icu::StringPiece(tag.data(), static_cast<int32_t>(tag.size())), status);
    if (U_FAILURE(status)) fail(u_errorName(status));
    int32_t count = 0;
    const auto *available = icu::Locale::getAvailableLocales(count);
    const bool supported = std::any_of(available, available + count, [&](const auto &entry) {
        return std::strcmp(entry.getLanguage(), locale.getLanguage()) == 0;
    });
    if (locale.isBogus() || !*locale.getLanguage() || !supported)
        fail("Language is absent from the pinned ICU data");
    return locale;
}

} // namespace HackerElite::Detail
