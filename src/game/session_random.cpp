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

// RNG algorithm adapted from ScummVM's Common::RandomSource (common/random.cpp).

#include "game/session_random.h"

#include <stdexcept>

namespace HackerElite {

std::int32_t SessionRandom::draw(std::int32_t minimum, std::int32_t maximum) {
    if (minimum > maximum)
        throw std::invalid_argument("Session random range is reversed");
    _state ^= _state >> 13;
    _state ^= _state << 21;
    _state ^= _state >> 11;
    const std::uint32_t value = _state * 0xDEADBF03u;
    const auto width = static_cast<std::uint64_t>(std::int64_t(maximum) - minimum) + 1;
    return static_cast<std::int32_t>(std::int64_t(minimum) + static_cast<std::int64_t>(value % width));
}

} // namespace HackerElite
