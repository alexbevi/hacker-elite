// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"
#include <functional>

namespace HackerElite {
inline constexpr std::string_view finePaymentTarget = "org.hackerelite.base:missions.fine-payment";
enum class FinePaymentOutcome { Paid, Unpaid, Unsupported };
struct FinePaymentOwner {
    enum class State { Unavailable, Missing, Known };
    State state = State::Unavailable;
    std::string name;
};
struct FinePaymentSource {
    // Capture immutable values on demand. Null ledger/handle/count means
    // unavailable history; linked owners distinguish that from a missing account.
    std::function<std::optional<AccessLogBank>(const FinancialAccountReference &)> destinationLogs;
    std::function<std::optional<std::string>()> playerHandle;
    std::function<std::optional<std::size_t>()> linkedCount;
    std::function<FinePaymentOwner(std::size_t)> linkedOwner;
};
// This is only the receipt predicate. The parent owns mail matching, replies,
// assignment removal and checked publication. Source errors cannot become a result.
FinePaymentOutcome evaluateFinePayment(const ContentSet &content, const FineObjective &fine,
    const FinePaymentSource &source, ScriptCancellation cancellation = {});
}
