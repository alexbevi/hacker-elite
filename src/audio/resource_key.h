// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "resources/detail.h"
#include <stdexcept>

namespace HackerElite::Detail {
inline std::string audioResourceKey(const std::string &input) {
    if (input.empty() || input.size() > 1024 || input.front() == '/' || input.find(':') != input.npos ||
        normalizeResourceName(input, "Audio command") != input)
        throw std::invalid_argument("Audio resource must be a bounded canonical relative key");
    std::size_t start = 0;
    do {
        const auto end = input.find('/', start);
        const auto component =
            std::string_view(input).substr(start, end == input.npos ? input.size() - start : end - start);
        if (component.empty() || component == "." || component == "..")
            throw std::invalid_argument("Invalid audio resource component");
        if (end == input.npos)
            break;
        start = end + 1;
    } while (true);
    return input;
}
} // namespace HackerElite::Detail
