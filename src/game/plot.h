// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"

namespace HackerElite {
SessionState prepareOpeningPlot(const ContentSet &content, const SessionState &state,
                                ScriptCancellation cancellation = {});
}
