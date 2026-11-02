// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <charconv>
#include <stdexcept>
#include <string>
#include <string_view>

namespace HackerElite {

inline unsigned parseFontNumber(std::string_view text, int base) {
    unsigned value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value, base);
    if (error != std::errc{} || end != text.data() + text.size())
        throw std::invalid_argument("Invalid font size or hexadecimal text");
    return value;
}

inline std::string decodeLegacyHex(std::string_view hex) {
    if (hex.size() % 2 || hex.size() > 65536 * 2)
        throw std::invalid_argument("Text requires pairs of hexadecimal digits, at most 65536 bytes");
    std::string text;
    for (std::size_t i = 0; i < hex.size(); i += 2)
        text.push_back(static_cast<char>(parseFontNumber(hex.substr(i, 2), 16)));
    return text;
}

} // namespace HackerElite
