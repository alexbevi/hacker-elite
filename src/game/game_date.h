// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <optional>

namespace HackerElite {

struct GameDateFields {
    int year, month, day, hour, minute, second;
    bool operator==(const GameDateFields &) const = default;
};

// Standalone serial seconds from 1 January 1970, with twelve 30-day months.
// This is a game calendar, not Unix time or a native save-file representation.
class GameDate {
public:
    explicit GameDate(std::uint32_t seconds) : _seconds(seconds) {}
    // Full year and one-based month/day. Reject invalid or unrepresentable dates.
    static std::optional<GameDate> fromFields(const GameDateFields &fields) noexcept;
    GameDateFields fields() const noexcept;
    std::uint32_t seconds() const noexcept { return _seconds; }

private:
    std::uint32_t _seconds;
};

} // namespace HackerElite
