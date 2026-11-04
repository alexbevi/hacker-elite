// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>

namespace HackerElite {

// Portable source-engine sequence. Native Uplink uses a different libc RNG.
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
