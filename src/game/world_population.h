// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/company_world.h"

namespace HackerElite {
inline constexpr std::string_view criminalWorldTarget = "org.hackerelite.base:world.criminal";
inline constexpr std::string_view financialWorldTarget = "org.hackerelite.base:world.financial";
inline constexpr std::string_view worldPopulationTarget = "org.hackerelite.base:world.population";
// Appends only to an unknown population. Existing company/computer facts are
// read-only; new people, hosts, academic records and RNG form one candidate.
SessionState preparePopulation(const ContentSet &content, const SessionState &state,
                               const CompanyWorldSource &source, ScriptCancellation cancellation = {});
// Appends social data only when its independent preparation fact is unknown.
SessionState prepareSocialSecurity(const ContentSet &content, const SessionState &state,
                                   const CompanyWorldSource &source, ScriptCancellation cancellation = {});
// Stages criminal facts independently before challenge authority and Contact facts.
SessionState prepareCriminalWorld(const ContentSet &content, const SessionState &state,
                                  const CompanyWorldSource &source, ScriptCancellation cancellation = {});
// The caller distinguishes new-world history seeding from missing legacy facts.
SessionState prepareFinancialWorld(const ContentSet &content, const SessionState &state,
                                   const CompanyWorldSource &source, bool initial,
                                   ScriptCancellation cancellation = {});
} // namespace HackerElite
