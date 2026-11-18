// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>

namespace HackerElite {
enum class TraceAdmissionOutcome { Created, TraceAction, Chance, Duplicate, Declined };
struct TraceAdmissionResult {
    TraceAdmissionOutcome outcome = TraceAdmissionOutcome::Declined;
    std::uint32_t randomSeed = 0, mission = 0;
    bool reported = false;
    bool newsPublished = false;
    bool operator==(const TraceAdmissionResult &) const = default;
};
} // namespace HackerElite
