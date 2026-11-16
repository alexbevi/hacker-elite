// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>

namespace HackerElite {

// Uses ScummVM's Common::RandomSource algorithm with per-session state.
// Native Uplink uses libc rand().
class SessionRandom {
public:
    explicit SessionRandom(std::uint32_t seed) : _state(seed ? seed : 1) {}
    // Inclusive signed bounds; invalid ranges consume no draw. Even a fixed range draws once.
    std::int32_t draw(std::int32_t minimum, std::int32_t maximum);
    std::uint32_t state() const { return _state; }

private:
    std::uint32_t _state;
};

} // namespace HackerElite
