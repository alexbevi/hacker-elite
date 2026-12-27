// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/mail_response.h"
#include "content/content_set.h"

namespace HackerElite {
inline constexpr std::string_view gatewayExchangeTarget = "hacker-elite:gateway.exchange";
enum class GatewayPurchaseOutcome { Ordered, Credits, Pending, QuoteChanged, Denied };

std::optional<GatewayExchange> pendingGatewayExchange(const SessionState &state);
void deliverGatewayExchange(const ContentSet &content, SessionState &candidate, const WorldEvent &event,
                            ScriptCancellation cancellation, std::optional<MailResponse> readyNotice);
void installGatewayExchange(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation);
}
