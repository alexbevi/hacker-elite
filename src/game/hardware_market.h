// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/file_bank.h"
#include "game/world_schedule.h"
#include "resources/resources.h"
#include <functional>

namespace HackerElite {
struct SessionState;
inline constexpr std::string_view hardwareMarketTarget = "hacker-elite:hardware.market";
inline constexpr std::size_t maxHardwareOffersPerCategory = 16;
enum class HardwarePurchaseOutcome { Ordered, Credits, Capacity, Denied, SecuritySlot, DriverSpace };
std::vector<HardwareOrder> hardwareOffers(const ContentSet &content, ScriptCancellation cancellation = {});
HardwarePurchaseOutcome prepareHardwareOrder(const ContentSet &content, SessionState &candidate,
    const HardwareOrder &order, const Resources::Reader &resources, ScriptCancellation cancellation);
// Keep the completion callback alive while the bound event operations can run.
std::function<bool()> bindHardwareDeliveryEvent(std::vector<ScriptHostFunction> &actions, const ContentSet &content,
    SessionState &candidate, const WorldEvent &event, const Resources::Reader &resources, ScriptCancellation cancellation,
    const ResolvedBehavior &handler, std::string_view target);
} // namespace HackerElite
