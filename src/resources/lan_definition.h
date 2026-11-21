// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "resources/resources.h"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {

struct LanDefinitionNode {
    std::int32_t label, x, y, security;
    std::string_view kind; // Canonical file tag, with static storage.
    std::array<std::int32_t, 3> assignments;
    std::string phone;
};

struct LanDefinitionLink {
    struct Endpoint {
        std::int32_t slot;
        float x, y;
    };
    Endpoint from, to;
    std::int32_t security;
};

struct LanDefinition {
    struct Subnet {
        std::int32_t slot, allowed;
    };
    struct Note {
        std::int32_t slot;
        std::string text;
    };
    std::string source, name, company, address;
    std::int32_t x, y;
    std::vector<LanDefinitionNode> nodes;
    std::vector<LanDefinitionLink> links;
    std::vector<Subnet> subnets;
    std::vector<Note> notes;
};

LanDefinition decodeLanDefinition(std::span<const std::uint8_t> bytes, std::string_view source);
std::vector<LanDefinition> loadLanDefinitions(const Resources::Reader &resources);

} // namespace HackerElite
