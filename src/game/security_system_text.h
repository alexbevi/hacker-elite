// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace HackerElite {

inline std::string securitySystemNameId(std::int32_t type) {
    constexpr std::array keys{"unknown", "proxy", "firewall", "encrypter", "monitor"};
    const auto key = type >= 0 && static_cast<std::size_t>(type) < keys.size()
        ? keys[static_cast<std::size_t>(type)] : keys.front();
    return std::string("org.hackerelite.base:desktop.connection-analysis.") + key;
}

}
