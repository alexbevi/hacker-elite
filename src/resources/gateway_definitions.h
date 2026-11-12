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
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {

class Resources;

struct GatewayPoint {
    int x = 0, y = 0;
    bool operator==(const GatewayPoint &) const = default;
};

struct GatewayDefinition {
    // Exact legacy bytes, including padding. This is a resource key, not localized text.
    std::string name;
    // Raw legacy description, before any selected content correction or localization.
    std::string description;
    int cost = 0, maxUpgrades = 0;
    int bandwidth = 0, width = 0, height = 0;
    std::vector<GatewayPoint> cpus, memory, security;
    GatewayPoint modem, power;
    std::size_t imageIndex = 0;
};

class GatewayDefinitions {
public:
    // Both overloads throw on failure and preserve the previous catalog.
    void load(const Resources &resources);
    void load(std::span<const std::uint8_t> bytes);

    // Borrowed entries remain valid until successful reload or destruction.
    const GatewayDefinition *find(std::string_view name) const;
    const std::vector<GatewayDefinition> &entries() const { return _entries; }

private:
    std::vector<GatewayDefinition> _entries;
};

} // namespace HackerElite
