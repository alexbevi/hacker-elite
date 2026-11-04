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
