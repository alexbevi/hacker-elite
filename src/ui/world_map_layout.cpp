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

// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/world_map_layout.h"
#include "resources/detail.h"
#include <algorithm>
#include <array>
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
void WorldMapLayout::addLocation(std::string address, SDL_Point base, int labelWidth, bool temporary) {
    addLocation(std::move(address), base, LabelSize{labelWidth}, temporary);
}
void WorldMapLayout::addLocation(std::string address, SDL_Point base, LabelSize size, bool temporary) {
    if (address.empty() || address.find('\0') != std::string::npos || size.width < 0 || size.height <= 0 ||
        std::ranges::any_of(_locations, [&](const auto &location) { return location.address == address; }))
        throw std::invalid_argument("Map label identity or dimensions are invalid");
    Location location{std::move(address), base, {}, {}, temporary};
    const std::int64_t x = base.x, y = base.y, width = size.width, height = size.height;
    const std::array<std::pair<std::int64_t, std::int64_t>, 8> offsets{{{-width / 2, -height - 1},
                                                                        {-width / 2, 7},
                                                                        {7, 7},
                                                                        {8, 0},
                                                                        {7, 1 - height},
                                                                        {-width, 1 - height},
                                                                        {-width - 2, 0},
                                                                        {-width, 7}}};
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
        changeMarker(base, true);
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
    for (auto row = top; row < bottom; ++row) {
        for (auto column = left; column < right; ++column) {
            auto &count = _occupancy[static_cast<std::size_t>((row - _bounds.y) * _bounds.w + column - _bounds.x)];
            if (add) {
                ++count;
                if (count > 1)
                    _cost += count;
            } else {
                if (!count)
                    throw std::logic_error("Map label occupancy underflow");
                --count;
                if (count)
                    _cost -= std::int64_t(count) + 1;
            }
        }
    }
}
void WorldMapLayout::changeMarker(SDL_Point base, bool add) {
    changeOccupancy(base.x, base.y, 7, 7, add);
    changeOccupancy(std::int64_t(base.x) - 7, std::int64_t(base.y) - 7, 21, 21, add);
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
            changeMarker(location.base, false);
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
        changeMarker(location.base, true);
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
