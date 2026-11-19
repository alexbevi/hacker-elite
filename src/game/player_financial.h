// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
// Content/state are borrowed only during the synchronous query; no callback
// survives it. The caller owns publication of the private candidate.
SessionState preparePlayerFinancial(const ContentSet &content, const SessionState &state,
                                   bool newSession, ScriptCancellation cancellation = {});
// Unknown financial/link history rejects; there is no primary-account fallback.
std::int32_t playerBalance(const ContentSet &content, const SessionState &state,
                          ScriptCancellation cancellation = {});
// Changes only the selected history/money owner in a private candidate. The
// caller must bind live publication and UI navigation to its captured world.
SessionState preparePlayerAccountSelection(const ContentSet &content, const SessionState &state,
                                          const FinancialAccountReference &account);
} // namespace HackerElite
