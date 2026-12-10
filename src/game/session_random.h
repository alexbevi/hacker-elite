// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <array>
#include <cstdint>
#include <variant>

namespace HackerElite {

class SessionRandomState {
public:
    struct Linux {
        std::array<std::uint32_t, 31> words{};
        std::uint8_t oldest = 0;
        bool operator==(const Linux &) const = default;
    };

    SessionRandomState() = default;
    SessionRandomState(std::uint32_t seed) : _state(seed) {}
    explicit SessionRandomState(Linux state);

    bool valid() const;
    const auto &value() const { return _state; }
    bool operator==(const SessionRandomState &) const = default;

private:
    friend class SessionRandom;
    std::variant<std::uint32_t, Linux> _state{std::uint32_t{0}};
};

class SessionRandom {
public:
    explicit SessionRandom(SessionRandomState state);
    static SessionRandom fromLinuxSeed(std::uint32_t seed);

    // Inclusive signed bounds; invalid ranges consume no draw. Even a fixed range draws once.
    std::int32_t draw(std::int32_t minimum, std::int32_t maximum);
    SessionRandomState state() const { return _state; }

private:
    SessionRandomState _state;
};

} // namespace HackerElite
