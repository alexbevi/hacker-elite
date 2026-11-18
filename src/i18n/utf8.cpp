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
} // namespace HackerElite
