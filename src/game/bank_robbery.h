// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/access_log.h"
#include <functional>

namespace HackerElite {
inline constexpr std::string_view bankRobberyTarget = "org.hackerelite.base:bank.robbery";
enum class BankRobberyOutcome { Caught, Clear, Unsupported };
// Captured submission text, including keys that cannot name a canonical account.
struct BankRobberyAccountKey {
    std::string bank, account;
    bool operator==(const BankRobberyAccountKey &) const = default;
};
struct BankRobberyRequest {
    BankRobberyAccountKey source, destination;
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
// unavailable history; byte-identical endpoint keys share one captured value.
using BankRobberySource = std::function<BankRobberyEvidence(const BankRobberyAccountKey &)>;
// Read-only evidence query. The parent owns scheduling, ratings and endings.
BankRobberyOutcome evaluateBankRobbery(const ContentSet &content, const BankRobberyRequest &request,
    const BankRobberySource &source, ScriptCancellation cancellation = {});
}
