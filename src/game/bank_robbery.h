// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"
#include <functional>

namespace HackerElite {
inline constexpr std::string_view bankRobberyTarget = "org.hackerelite.base:bank.robbery";
enum class BankRobberyOutcome { Caught, Clear, Unsupported };
struct BankRobberyRequest {
    FinancialAccountReference source, destination;
    std::int32_t amount = 0;
    bool operator==(const BankRobberyRequest &) const = default;
};
struct BankRobberyEvidence {
    enum class State { Unavailable, Missing, Known };
    State state = State::Unavailable;
    std::optional<AccessLogBank> logs;
    bool operator==(const BankRobberyEvidence &) const = default;
};
// Capture immutable evidence only if requested. A missing account differs from
// unavailable history; equal endpoint references share one captured value.
using BankRobberySource = std::function<BankRobberyEvidence(const FinancialAccountReference &)>;
// Read-only evidence query. The parent owns scheduling, ratings and endings.
BankRobberyOutcome evaluateBankRobbery(const ContentSet &content, const BankRobberyRequest &request,
    const BankRobberySource &source, ScriptCancellation cancellation = {});
}
