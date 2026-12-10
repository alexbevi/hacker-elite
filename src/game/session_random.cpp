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

#include <algorithm>
#include <bit>
#include <span>
#include <stdexcept>

namespace HackerElite {
namespace {

std::uint32_t advance(SessionRandomState::Linux &state) {
    const auto newer = (state.oldest + 3) % state.words.size();
    state.words[newer] += state.words[state.oldest];
    state.oldest = (state.oldest + 1) % state.words.size();
    return state.words[newer];
}

} // namespace

SessionRandomState::SessionRandomState(Linux state) : _state(state) {
    if (state.oldest >= state.words.size() || std::ranges::all_of(state.words, [](auto word) { return word == 0; }))
        throw std::invalid_argument("Invalid Linux session random state");
}

bool SessionRandomState::valid() const {
    if (const auto *seed = std::get_if<std::uint32_t>(&_state))
        return *seed != 0;
    return true;
}

SessionRandom::SessionRandom(SessionRandomState state) : _state(state) {
    if (auto *seed = std::get_if<std::uint32_t>(&_state._state); seed && *seed == 0)
        *seed = 1;
}

SessionRandom SessionRandom::fromLinuxSeed(std::uint32_t seed) {
    SessionRandomState::Linux state;
    std::int64_t word = std::bit_cast<std::int32_t>(seed ? seed : 1u);
    state.words.front() = static_cast<std::uint32_t>(word);
    for (auto &slot : std::span(state.words).subspan(1)) {
        word = word * 16807 % 2147483647;
        if (word < 0) word += 2147483647;
        slot = static_cast<std::uint32_t>(word);
    }
    for (std::size_t i = 0; i < 10 * state.words.size(); ++i)
        advance(state);
    return SessionRandom(SessionRandomState(state));
}

std::int32_t SessionRandom::draw(std::int32_t minimum, std::int32_t maximum) {
    if (minimum > maximum)
        throw std::invalid_argument("Session random range is reversed");
    std::uint32_t value;
    if (auto *native = std::get_if<SessionRandomState::Linux>(&_state._state)) {
        // Keep the retail sample in the low 31 bits and retain the other bit for full-width hosts.
        value = std::rotr(advance(*native), 1);
    } else {
        auto &seed = std::get<std::uint32_t>(_state._state);
        seed ^= seed >> 13;
        seed ^= seed << 21;
        seed ^= seed >> 11;
        value = seed * 0xDEADBF03u;
    }
    const auto width = static_cast<std::uint64_t>(std::int64_t(maximum) - minimum) + 1;
    return static_cast<std::int32_t>(std::int64_t(minimum) + static_cast<std::int64_t>(value % width));
}

} // namespace HackerElite
