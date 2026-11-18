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
} // namespace HackerElite
