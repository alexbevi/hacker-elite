// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "content/content_set.h"
#include "game/world_schedule.h"

namespace HackerElite {
struct SessionGateway;

inline constexpr std::string_view gatewayDeviceTarget = "org.hackerelite.base:gateway.devices";

struct GatewayDeviceState {
    GatewaySecurityDevice kind;
    std::int32_t proximity = 0;
};

bool gatewayDeviceInstalled(const SessionGateway &gateway, GatewaySecurityDevice device);
} // namespace HackerElite
