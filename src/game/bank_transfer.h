// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view bankTransferTarget = "org.hackerelite.base:bank.transfer";
struct BankTransferRequest {
    FinancialAccountReference source, destination;
    std::int32_t amount = 0;
};
// A missing reference means the submitted exact account key cannot name a
// canonical signed account. Selected policy still observes a missing account.
struct BankTransferLookupRequest {
    std::optional<FinancialAccountReference> source, destination;
    std::int32_t amount = 0;
};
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
// The actor is the captured registered Player. Current-account endpoints and
// their theft/legal consequences are unsupported. This grants no live authority.
BankTransferResult preparePlayerBankTransfer(const ContentSet &content, const SessionState &state,
                                            const BankTransferRequest &request, ScriptCancellation cancellation = {});
BankTransferResult preparePlayerBankTransferLookup(const ContentSet &content, const SessionState &state,
                                                  const BankTransferLookupRequest &request, ScriptCancellation cancellation = {});
} // namespace HackerElite
