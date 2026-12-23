// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <variant>

namespace HackerElite {
struct PackRecord {
    using Value = std::variant<std::int64_t, std::string>;
    static constexpr std::size_t maxOwners = 32, maxFields = 64, maxTextBytes = 1024;
    std::uint32_t schema = 0;
    std::map<std::string, Value, std::less<>> fields{};
    bool operator==(const PackRecord &) const = default;
};
}
