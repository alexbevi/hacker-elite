// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/company_world.h"

namespace HackerElite {
enum class PersonKind { Ordinary, Agent };
struct PersonCreation {
    SessionState state;
    PersonId person;
};
inline constexpr std::string_view personFactoryTarget = "hacker-elite:world.person-factory";
inline constexpr std::string_view criminalWorldTarget = "hacker-elite:world.criminal";
inline constexpr std::string_view financialRecordTarget = "hacker-elite:records.financial";
inline constexpr auto financialRecordAgentCodeFeature = "financial-record-agent-code-v1";
inline constexpr std::string_view financialWorldTarget = "hacker-elite:world.financial";
inline constexpr std::string_view worldPopulationTarget = "hacker-elite:world.population";
// Appends only to an unknown population. Existing company/computer facts are
// read-only; new people, hosts, academic records and RNG form one candidate.
SessionState preparePopulation(const ContentSet &content, const SessionState &state,
                               const CompanyWorldSource &source, ScriptCancellation cancellation = {});
bool supportsPhasedWorldOpening(const ContentSet &content);
// Prepares fixed services, ordinary companies and population in one opening
// candidate using the order supported by the selected providers.
enum class WorldOpeningMode { DateOnly, Warmup };
struct PreparedOpeningWorld {
    SessionState state;
    bool publicRouteOpened = false;
};
PreparedOpeningWorld prepareOpeningWorld(const ContentSet &content, const SessionState &state,
                                         const CompanyWorldSource &source, WorldOpeningMode mode,
                                         ScriptCancellation cancellation = {});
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
// Adds selected financial facts for one existing person without regenerating banks.
// Captured financial facts reject; accounts, credentials, logs and RNG are staged.
SessionState prepareFinancialRecord(const ContentSet &content, const SessionState &state,
                                    const CompanyWorldSource &source, PersonId person, bool initial,
                                    ScriptCancellation cancellation = {});
// Creates one canonical person/agent and returns its ID with the private candidate.
// Existing facts are retained; selected rules own names, attributes and records.
PersonCreation preparePersonCreation(const ContentSet &content, const SessionState &state,
                                     const CompanyWorldSource &source, PersonKind kind,
                                     ScriptCancellation cancellation = {},
                                     std::string_view factory = personFactoryTarget);
} // namespace HackerElite
