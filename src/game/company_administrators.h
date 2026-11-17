// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/company_world.h"

namespace HackerElite {
inline constexpr std::string_view companyAdministratorsTarget = "org.hackerelite.base:world.company-administrators";
inline constexpr std::string_view companyAdminReplacementTarget = "org.hackerelite.base:world.company-admin-replacement";
// Fills uncaptured names in one world/RNG candidate. Incomplete prerequisite
// domains remain unknown; fully captured administrators do not activate rules.
SessionState prepareCompanyAdministrators(const ContentSet &content, const SessionState &state,
                                          const CompanyWorldSource &source,
                                          ScriptCancellation cancellation = {});
// Applies one requested canonical status and selected administrator consequences
// together. Canonical company/population/NPC/actor facts and captured names are
// required. Record prerequisites are checked only if a rule requests creation.
SessionState preparePersonStatus(const ContentSet &content, const SessionState &state,
                                 const CompanyWorldSource &source, const SessionActorReference &actor,
                                 std::int32_t status, ScriptCancellation cancellation = {});
// Restored opening repairs captured names only after prerequisite preparation.
// Incomplete facts remain unchanged; direct record/slot decoding runs no rules.
SessionState prepareCompanyAdministratorRepair(const ContentSet &content, const SessionState &state,
                                               const CompanyWorldSource &source,
                                               ScriptCancellation cancellation = {});
}
