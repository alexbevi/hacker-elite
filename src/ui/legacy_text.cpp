// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/legacy_text.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace HackerElite {

// Adapted from Uplink::wrapText; native hard breaks discard the last byte of a budget.
// This path is restricted to reference ASCII. Unicode uses measured paragraph wrapping.
std::vector<std::string> wrapLegacyText(std::string_view text, int width, const Font &font) {
    if (text.empty()) return {""};
    const auto alphabet = font.layoutLegacy("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ").width;
    if (alphabet <= 0) throw std::runtime_error("Legacy font has no alphabet width");
    const auto budget = static_cast<std::size_t>(std::max<std::int64_t>(1, std::int64_t{width} * 52 / alphabet));
    std::string source(text); source += '\n';
    std::vector<std::string> lines;
    for (std::size_t start = 0; start < source.size();) {
        auto end = source.find('\n', start);
        auto next = end + 1;
        if (end - start > budget) {
            end = start + budget - 1;
            next = end + 1;
            const auto space = source.rfind(' ', end ? end - 1 : 0);
            if (end > start && space != std::string::npos && space >= start) { end = space; next = space + 1; }
        }
        lines.push_back(source.substr(start, end - start));
        start = next;
    }
    lines.emplace_back();
    return lines;
}


} // namespace HackerElite
