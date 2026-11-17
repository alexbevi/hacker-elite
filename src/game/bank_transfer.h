// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view bankTransferTarget = "org.hackerelite.base:bank.transfer";
struct NpcBankTransfer {
    FinancialAccountReference source, destination;
    std::int32_t amount = 0;
    PersonId actor = 0;
};
enum class BankTransferOutcome { Transferred, Refused, Unsupported };
struct BankTransferResult {
    BankTransferOutcome outcome;
    std::optional<SessionState> state;
};
// The actor is a canonical population person, never the registered Player.
// The returned candidate grants no live authority; its caller owns publication.
BankTransferResult prepareNpcBankTransfer(const ContentSet &content, const SessionState &state,
                                         const NpcBankTransfer &request, ScriptCancellation cancellation = {});
} // namespace HackerElite
