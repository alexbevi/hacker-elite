// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/company_world.h"

namespace HackerElite {
inline constexpr std::string_view allTheftGenerationTarget = "org.hackerelite.base:missions.all-theft-generation";
inline constexpr std::string_view allDeletionGenerationTarget = "org.hackerelite.base:missions.all-deletion-generation";
enum class AllFileGenerationKind { Theft, Deletion };
struct AllFileGenerationInput {
    std::string employer, source;
    bool initial = false;
    AllFileGenerationKind kind = AllFileGenerationKind::Theft;
};
// Borrows content/source only during this synchronous call. The parent selects
// the employer/target and publishes the returned world after checking live facts.
// Contracts: docs/content/missions.md, ALL theft/deletion generation candidates.
SessionState prepareAllFileGeneration(const ContentSet &content, const SessionState &state,
    const AllFileGenerationInput &input, const CompanyWorldSource &source,
    ScriptCancellation cancellation = {});
} // namespace HackerElite
