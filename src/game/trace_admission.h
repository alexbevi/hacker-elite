// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_random.h"
#include <cstdint>

namespace HackerElite {
enum class TraceAdmissionOutcome { Created, TraceAction, Chance, Duplicate, Declined };
struct TraceAdmissionResult {
    TraceAdmissionOutcome outcome = TraceAdmissionOutcome::Declined;
    SessionRandomState randomSeed;
    std::uint32_t mission = 0;
    bool reported = false;
    bool newsPublished = false;
    bool operator==(const TraceAdmissionResult &) const = default;
};
} // namespace HackerElite
