// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "scripts/program.h"

namespace HackerElite {
void validateSessionInitializer(const ContentSet &content);
// Returns a checked candidate. Existing banks, unrelated state and caller-owned
// files stay untouched. An initialized world does not activate a provider again.
SessionState prepareRemoteFiles(const ContentSet &content, const SessionState &state,
                                ScriptCancellation cancellation = {});
} // namespace HackerElite
