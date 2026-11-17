// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"
#include <functional>

namespace HackerElite {
// Borrowed for the synchronous query. The key retains its legacy padding.
using GatewayValueSource = std::function<std::int32_t(std::string_view)>;
// The caller supplies construction versus restore context. Rules prepare an owned
// candidate; they neither publish it nor infer missing historical facts in C++.
SessionState preparePlayerRuntime(const ContentSet &content, const SessionState &state, bool newSession,
                                 const GatewayValueSource &source = {}, ScriptCancellation cancellation = {});
} // namespace HackerElite
