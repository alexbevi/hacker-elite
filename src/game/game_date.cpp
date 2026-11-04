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

#include "game/game_date.h"

#include <limits>

namespace HackerElite {

std::optional<GameDate> GameDate::fromFields(const GameDateFields &f) noexcept {
    if (f.year < 1970 || f.year > 2108 || f.month < 1 || f.month > 12
        || f.day < 1 || f.day > 30 || f.hour < 0 || f.hour >= 24
        || f.minute < 0 || f.minute >= 60 || f.second < 0 || f.second >= 60)
        return std::nullopt;
    const std::uint64_t days = ((f.year - 1970) * 12 + f.month - 1) * 30 + f.day - 1;
    const std::uint64_t seconds = ((days * 24 + f.hour) * 60 + f.minute) * 60 + f.second;
    if (seconds > std::numeric_limits<std::uint32_t>::max())
        return std::nullopt;
    return GameDate(static_cast<std::uint32_t>(seconds));
}

GameDateFields GameDate::fields() const noexcept {
    return {static_cast<int>(_seconds / 31104000 + 1970),
            static_cast<int>(_seconds / 2592000 % 12 + 1),
            static_cast<int>(_seconds / 86400 % 30 + 1),
            static_cast<int>(_seconds / 3600 % 24),
            static_cast<int>(_seconds / 60 % 60),
            static_cast<int>(_seconds % 60)};
}

} // namespace HackerElite
