// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <string>
#include <string_view>

namespace HackerElite {
// Native mission matching leaves non-ASCII bytes unchanged.
inline bool missionAsciiContains(std::string_view value, std::string_view needle) {
    const auto fold = [](std::string_view input) {
        std::string result(input);
        std::ranges::transform(result, result.begin(),
                               [](char c) { return c >= 'A' && c <= 'Z' ? char(c + ('a' - 'A')) : c; });
        return result;
    };
    return fold(value).find(fold(needle)) != std::string::npos;
}
} // namespace HackerElite
