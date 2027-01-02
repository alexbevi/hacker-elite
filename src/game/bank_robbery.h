// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/access_log.h"
#include "game/bank_transfer_submission.h"
#include <functional>

namespace HackerElite {
inline constexpr std::string_view bankRobberyTarget = "hacker-elite:bank.robbery";
enum class BankRobberyOutcome { Caught, Clear, Unsupported };
struct BankRobberyEvidence {
    enum class State { Unavailable, Missing, Known };
    State state = State::Unavailable;
    std::optional<AccessLogBank> logs;
    bool operator==(const BankRobberyEvidence &) const = default;
};
// Capture immutable evidence only if requested. A missing account differs from
// unavailable history; byte-identical endpoint keys share one captured value.
using BankRobberySource = std::function<BankRobberyEvidence(const BankTransferAccountKey &)>;
// Read-only evidence query. The parent owns scheduling, ratings and endings.
BankRobberyOutcome evaluateBankRobbery(const ContentSet &content, const BankTransferSubmission &request,
    const BankRobberySource &source, ScriptCancellation cancellation = {}, std::string_view target = bankRobberyTarget);
}
