// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/mail_response.h"
#include "content/content_set.h"

namespace HackerElite {
inline constexpr std::string_view gatewayExchangeTarget = "hacker-elite:gateway.exchange";
enum class GatewayPurchaseOutcome { Ordered, Credits, Pending, QuoteChanged, Denied };

std::optional<GatewayExchange> pendingGatewayExchange(const SessionState &state);
void queueGatewayExchange(WorldSchedule &schedule, std::uint32_t date, const GatewayExchange &order);
std::function<bool()> bindGatewayDeliveryEvent(std::string_view effect, std::vector<ScriptHostFunction> &actions,
    const ContentSet &content, SessionState &candidate, const WorldEvent &event, const ResolvedBehavior &handler,
    std::string_view target, ScriptCancellation cancellation);
void installGatewayExchange(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation);
}
