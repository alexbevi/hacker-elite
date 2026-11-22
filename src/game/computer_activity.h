// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"

namespace HackerElite {
class ContentSet;
struct SessionState;

// Applies one sweep to a private world after the shared update gate admits it.
void applyComputerActivity(const ContentSet &content, SessionState &state, ScriptCancellation cancellation = {});
}
