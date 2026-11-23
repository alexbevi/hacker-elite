// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/world_schedule.h"
#include "resources/resources.h"

namespace HackerElite {
struct SessionState;
inline constexpr std::string_view hardwareMarketTarget = "org.hackerelite.base:hardware.market";
inline constexpr std::size_t maxHardwareOffersPerCategory = 16;
enum class HardwarePurchaseOutcome { Ordered, Credits, Capacity, Denied, SecuritySlot, DriverSpace };
std::vector<HardwareOrder> hardwareOffers(const ContentSet &content, ScriptCancellation cancellation = {});
HardwarePurchaseOutcome prepareHardwareOrder(const ContentSet &content, SessionState &candidate,
    const HardwareOrder &order, const Resources::Reader &resources, ScriptCancellation cancellation);
void deliverHardware(const ContentSet &content, SessionState &candidate, const WorldEvent &event,
                     const Resources::Reader &resources, ScriptCancellation cancellation);
} // namespace HackerElite
