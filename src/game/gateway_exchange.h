// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/session_state.h"
#include "content/content_set.h"

namespace HackerElite {
inline constexpr std::string_view gatewayExchangeTarget = "org.hackerelite.base:gateway.exchange";
enum class GatewayPurchaseOutcome { Ordered, Credits, Pending, QuoteChanged, Denied };

const GatewayExchange *pendingGatewayExchange(const SessionState &state);
void deliverGatewayExchange(const ContentSet &content, SessionState &candidate, const GatewayExchange &order,
                            ScriptCancellation cancellation);
void installGatewayExchange(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation);
}
