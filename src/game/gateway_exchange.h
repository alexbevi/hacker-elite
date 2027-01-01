// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/mail_response.h"
#include "content/content_set.h"

namespace HackerElite {
inline constexpr std::string_view gatewayExchangeTarget = "hacker-elite:gateway.exchange";
enum class GatewayPurchaseOutcome { Ordered, Credits, Pending, QuoteChanged, Denied };

std::optional<GatewayExchange> pendingGatewayExchange(const SessionState &state);
void queueGatewayExchange(WorldSchedule &schedule, std::uint32_t date, const GatewayExchange &order);
void stageGatewayExchange(const ContentSet &content, SessionState &candidate, const WorldEvent &event,
                          std::string_view rule, ScriptCancellation cancellation);
std::string gatewayExchangeSender(const ContentSet &content, const ScriptCancellation &cancellation);
void sendLegacyGatewayReadyNotice(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation);
void installGatewayExchange(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation);
}
