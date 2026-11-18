// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/company_world.h"

namespace HackerElite {
inline constexpr std::string_view allTheftGenerationTarget = "org.hackerelite.base:missions.all-theft-generation";
struct AllTheftGenerationInput {
    std::string employer, source;
    bool initial = false;
};
// Borrows content/source only during this synchronous call. The parent selects
// the employer/target and publishes the returned world after checking live facts.
// Contract: docs/content/missions.md#all-theft-generation-candidates.
SessionState prepareAllTheftGeneration(const ContentSet &content, const SessionState &state,
    const AllTheftGenerationInput &input, const CompanyWorldSource &source,
    ScriptCancellation cancellation = {});
} // namespace HackerElite
