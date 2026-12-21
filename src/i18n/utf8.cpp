// SPDX-License-Identifier: GPL-3.0-or-later
#include "i18n/utf8.h"
#include <unicode/utf8.h>

namespace HackerElite {
bool validUtf8(std::string_view text) noexcept {
    for (std::size_t offset = 0; offset < text.size();) {
        UChar32 scalar;
        U8_NEXT(text.data(), offset, text.size(), scalar);
        if (scalar < 0) return false;
    }
    return true;
}

std::string legacyResourceText(std::string_view bytes) {
    if (validUtf8(bytes)) return std::string(bytes);
    std::string text;
    for (const unsigned char byte : bytes) {
        if (byte >= 128) text.push_back(static_cast<char>(0xc0 | (byte >> 6)));
        text.push_back(static_cast<char>(byte >= 128 ? (0x80 | (byte & 0x3f)) : byte));
    }
    return text;
}
} // namespace HackerElite
