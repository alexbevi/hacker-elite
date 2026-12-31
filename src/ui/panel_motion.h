// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <SDL3/SDL_rect.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace HackerElite {
inline SDL_Point offsetPanelPoint(SDL_Point point, std::int64_t dx, std::int64_t dy) {
    const auto offset = [](int coordinate, std::int64_t delta) {
        if (delta < std::int64_t(std::numeric_limits<int>::min()) - coordinate ||
            delta > std::int64_t(std::numeric_limits<int>::max()) - coordinate)
            throw std::runtime_error("Panel movement exceeds control coordinates");
        return static_cast<int>(coordinate + delta);
    };
    return {offset(point.x, dx), offset(point.y, dy)};
}

inline SDL_Point taskPickupOrigin(SDL_Point pointer) {
    return offsetPanelPoint(pointer, 3, 0);
}

class PanelMotion {
public:
    enum class Sampling { IntegerOffset, FloatRate, Absolute };

    static Sampling samplingProfile(std::string_view profile) {
        using enum Sampling;
        if (profile == "absolute") return Absolute;
        if (profile == "float-rate") return FloatRate;
        if (profile == "integer-offset") return IntegerOffset;
        throw std::runtime_error("Unknown panel movement sampling profile");
    }

    PanelMotion() = default;
    PanelMotion(SDL_Point from, SDL_Point to, std::uint32_t started, std::uint32_t duration, Sampling sampling)
        : _from(from), _to(to), _started(started), _duration(duration), _sampling(sampling) {
        if (sampling == Sampling::FloatRate) {
            const auto x = std::int64_t(to.x) - from.x;
            const auto y = std::int64_t(to.y) - from.y;
            if (x < INT32_MIN || x > INT32_MAX || y < INT32_MIN || y > INT32_MAX)
                throw std::runtime_error("Panel movement exceeds native displacement range");
        }
    }

    bool finished(std::uint32_t now) const { return now - _started >= _duration; }

    SDL_Point position(std::uint32_t now) const {
        if (finished(now)) return _to;
        const auto elapsed = now - _started;
        return {sample(_from.x, _to.x, elapsed), sample(_from.y, _to.y, elapsed)};
    }

    void translate(SDL_Point delta) {
        const auto from = offsetPanelPoint(_from, delta.x, delta.y);
        const auto to = offsetPanelPoint(_to, delta.x, delta.y);
        _from = from;
        _to = to;
    }

private:
    int sample(int from, int to, std::uint32_t elapsed) const {
        const auto difference = std::int64_t(to) - from;
        switch (_sampling) {
        case Sampling::IntegerOffset: {
            const auto magnitude = std::uint64_t(difference < 0 ? -difference : difference);
            const auto offset = std::int64_t(magnitude * elapsed / _duration);
            return static_cast<int>(from + (difference < 0 ? -offset : offset));
        }
        case Sampling::FloatRate: {
            const auto rate = static_cast<float>(difference) / static_cast<float>(_duration);
            const auto offset = static_cast<std::int64_t>(static_cast<double>(rate) * elapsed);
            const auto [low, high] = std::minmax(from, to);
            return static_cast<int>(std::clamp(from + offset, std::int64_t(low), std::int64_t(high)));
        }
        case Sampling::Absolute:
            return static_cast<int>(std::lerp(double(from), double(to), double(elapsed) / _duration));
        }
        throw std::logic_error("Unknown panel movement sampling");
    }

    SDL_Point _from{}, _to{};
    std::uint32_t _started = 0, _duration = 0;
    Sampling _sampling = Sampling::IntegerOffset;
};
} // namespace HackerElite
