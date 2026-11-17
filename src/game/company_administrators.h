// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/company_world.h"

namespace HackerElite {
inline constexpr std::string_view companyAdministratorsTarget = "org.hackerelite.base:world.company-administrators";
// Fills uncaptured names in one world/RNG candidate. Incomplete prerequisite
// domains remain unknown; fully captured administrators do not activate rules.
SessionState prepareCompanyAdministrators(const ContentSet &content, const SessionState &state,
                                          const CompanyWorldSource &source,
                                          ScriptCancellation cancellation = {});
}
