// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/world_map_layout.h"
#include "resources/detail.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace HackerElite {
WorldMapLayout::WorldMapLayout(SDL_Rect bounds, std::uint32_t uiSeed) : _bounds(bounds), _random(uiSeed) {
    const auto cells = Detail::imageByteCount(bounds.w, bounds.h, "Map label occupancy") / sizeof(std::uint32_t);
    if (std::int64_t(bounds.x) + bounds.w > std::numeric_limits<int>::max() ||
        std::int64_t(bounds.y) + bounds.h > std::numeric_limits<int>::max())
        throw std::invalid_argument("Map label bounds exceed coordinate range");
    _occupancy.resize(cells);
}
void WorldMapLayout::randomizePosition(Location &location) {
    if (!location.positions.empty())
        location.label = location.positions[_random() % location.positions.size()];
}
void WorldMapLayout::addLocation(std::string address, SDL_Point base, LabelSize size,
                                 std::span<const SDL_Point> offsets, std::span<const SDL_Rect> clearance,
                                 bool temporary) {
    if (address.empty() || address.find('\0') != std::string::npos || size.width < 0 || size.height <= 0 ||
        std::ranges::any_of(_locations, [&](const auto &location) { return location.address == address; }))
        throw std::invalid_argument("Map label identity or dimensions are invalid");
    if (std::ranges::any_of(clearance, [](const auto &rect) { return rect.w <= 0 || rect.h <= 0; }))
        throw std::invalid_argument("Map label clearance dimensions are invalid");
    Location location{std::move(address), base, {}, {}, {clearance.begin(), clearance.end()}, temporary};
    const std::int64_t x = base.x, y = base.y, width = size.width, height = size.height;
    for (const auto [dx, dy] : offsets) {
        const auto left = x + dx, top = y + dy;
        if (width && left >= _bounds.x && top >= _bounds.y && left + width <= std::int64_t(_bounds.x) + _bounds.w &&
            top + height <= std::int64_t(_bounds.y) + _bounds.h)
            location.positions.push_back({static_cast<int>(left), static_cast<int>(top), size.width, size.height});
    }
    randomizePosition(location);
    _locations.push_back(std::move(location));
    if (temporary && _started) {
        changeLabel(_locations.back(), true);
        changeClearance(_locations.back(), true);
        _energy = static_cast<float>(_cost);
    }
    if (!temporary) {
        _started = _complete = false;
        _cost = 0;
    }
}
void WorldMapLayout::changeOccupancy(std::int64_t x, std::int64_t y, int width, int height, bool add) {
    const auto left = std::max(x, std::int64_t(_bounds.x)), top = std::max(y, std::int64_t(_bounds.y));
    const auto right = std::min(x + width, std::int64_t(_bounds.x) + _bounds.w);
    const auto bottom = std::min(y + height, std::int64_t(_bounds.y) + _bounds.h);
    if (left >= right)
        return;
    for (auto row = top; row < bottom; ++row) {
        std::int64_t overlap = 0;
        auto minimum = std::numeric_limits<std::uint32_t>::max();
        const auto start = (row - _bounds.y) * _bounds.w + left - _bounds.x;
        for (auto &count : std::span(_occupancy).subspan(start, right - left)) {
            const auto occupied = add ? ++count : count--;
            minimum = std::min(minimum, occupied);
            overlap += occupied > 1 ? occupied : 0;
        }
        if (!minimum)
            throw std::logic_error("Map label occupancy underflow");
        _cost += add ? overlap : -overlap;
    }
}
void WorldMapLayout::changeClearance(const Location &location, bool add) {
    for (const auto &rect : location.clearance)
        changeOccupancy(std::int64_t(location.base.x) + rect.x, std::int64_t(location.base.y) + rect.y,
                        rect.w, rect.h, add);
}
void WorldMapLayout::changeLabel(const Location &location, bool add) {
    if (location.label) {
        const auto &label = *location.label;
        changeOccupancy(label.x, label.y, label.w, label.h, add);
    }
}
void WorldMapLayout::removeTemporary() {
    for (const auto &location : _locations) {
        if (location.temporary && _started) {
            changeLabel(location, false);
            changeClearance(location, false);
        }
    }
    std::erase_if(_locations, [](const auto &location) { return location.temporary; });
    _energy = static_cast<float>(_cost);
}
void WorldMapLayout::start() {
    std::fill(_occupancy.begin(), _occupancy.end(), 0);
    _cost = 0;
    _attempts = _improvements = _round = 0;
    _temperature = static_cast<float>(10.0L / std::log(3.0));
    for (auto &location : _locations) {
        randomizePosition(location);
        changeLabel(location, true);
    }
    for (const auto &location : _locations)
        changeClearance(location, true);
    _energy = static_cast<float>(_cost);
    _started = true;
}
void WorldMapLayout::update() {
    if (_complete || _locations.empty())
        return;
    if (!_started)
        start();
    for (unsigned i = 0; i < 20 && _cost > 0; ++i) {
        auto &location = _locations[_random() % _locations.size()];
        if (!location.label)
            continue;
        const auto previous = location.label;
        changeLabel(location, false);
        randomizePosition(location);
        changeLabel(location, true);
        float delta = static_cast<float>(static_cast<long double>(_cost) - _energy);
        if (delta < 0) {
            ++_improvements;
        } else {
            const auto exponent = std::clamp(-static_cast<long double>(delta) / _temperature, -700.L, 700.L);
            const float uniform = static_cast<float>((_random() >> 1) / 2147483648.0);
            if (uniform <= 1.0 - std::exp(static_cast<double>(exponent))) {
                changeLabel(location, false);
                location.label = previous;
                changeLabel(location, true);
                delta = 0;
            }
        }
        _energy = static_cast<float>(static_cast<long double>(_energy) + delta);
    }
    _attempts += 20;
    if (_improvements >= _locations.size() * 5 || _attempts >= _locations.size() * 10) {
        if (_cost <= 0 || !_improvements || _round > 20)
            _complete = true;
        ++_round;
        _attempts = _improvements = 0;
        _temperature = static_cast<float>(_temperature / -10.0L + _temperature);
    }
}
void WorldMapLayout::finish(const std::function<std::uint32_t()> &clock) {
    if (!clock)
        throw std::invalid_argument("Map label layout requires a UI clock");
    const auto start = clock();
    while (!_complete && clock() - start < 1500)
        update();
}
} // namespace HackerElite
