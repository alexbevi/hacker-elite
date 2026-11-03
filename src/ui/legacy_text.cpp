/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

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
