// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "resources/resources.h"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {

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
    std::string artworkStem;

    bool operator==(const GatewayDefinition &) const = default;
    bool validSnapshot() const;
    static bool validArtworkStem(std::string_view stem);
    std::string thumbnailPath() const;
};

class GatewayDefinitions {
public:
    // A failed load preserves the previous catalog.
    void load(const Resources &resources);
    void load(const Resources::Reader &resources);
    void load(std::span<const std::uint8_t> bytes);

    // Borrowed entries remain valid until successful reload or destruction.
    const GatewayDefinition *find(std::string_view name) const;
    const std::vector<GatewayDefinition> &entries() const { return _entries; }

private:
    std::vector<GatewayDefinition> _entries;
};

} // namespace HackerElite
