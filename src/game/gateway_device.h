// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "content/content_set.h"
#include "game/world_schedule.h"

namespace HackerElite {
inline constexpr std::string_view gatewayDeviceTarget = "hacker-elite:gateway.devices";

struct GatewayDeviceState {
    GatewaySecurityDevice kind;
    std::int32_t proximity = 0;
};

std::string gatewayDeviceName(const ContentSet &content, GatewaySecurityDevice device,
                              const ScriptCancellation &cancellation);
} // namespace HackerElite
