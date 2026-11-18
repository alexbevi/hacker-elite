// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/company_world.h"

namespace HackerElite {
inline constexpr std::string_view personLegalTarget = "org.hackerelite.base:world.person-legal";
// Known news skips the provider. Missing history is selected policy, separately
// from pure record loading and from execution of a captured legal event.
SessionState prepareLegalNews(const ContentSet &content, const SessionState &state,
    bool newWorld, ScriptCancellation cancellation = {});
// Returns a complete private candidate. The caller owns due-event detachment,
// presentation preflight and publication; this query removes no queue entry.
SessionState preparePersonLegal(const ContentSet &content, const SessionState &state,
    const CompanyWorldSource &source, WorldEventKind kind, const PersonLegalEventData &payload,
    ScriptCancellation cancellation = {});
}
