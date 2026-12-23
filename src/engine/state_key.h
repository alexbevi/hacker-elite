// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <string_view>

namespace HackerElite {
inline bool validStateKey(std::string_view key) {
    return !key.empty() && key.size() <= 64 && std::ranges::all_of(key, [](char value) {
        return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
            (value >= '0' && value <= '9') || value == '.' || value == '_' || value == '-';
    });
}
}
