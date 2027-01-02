// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/company_world.h"
#include <functional>

namespace HackerElite {
inline constexpr std::string_view personLegalTarget = "hacker-elite:world.person-legal";
// Known news skips the provider. Missing history is selected policy, separately
// from pure record loading and from execution of a captured legal event.
SessionState prepareLegalNews(const ContentSet &content, const SessionState &state,
    bool newWorld, ScriptCancellation cancellation = {});
// Returns a complete private candidate. The caller owns due-event detachment,
// presentation preflight and publication; this query removes no queue entry.
SessionState preparePersonLegal(const ContentSet &content, const SessionState &state,
    const CompanyWorldSource &source, std::string_view target, std::string_view name, const PersonLegalEventData &payload,
    ScriptCancellation cancellation = {});
std::function<bool()> bindPersonLegalEvent(std::string_view effect, std::vector<ScriptHostFunction> &actions,
    const ContentSet &content, SessionState &candidate, const CompanyWorldSource &source, const WorldEvent &event,
    const ResolvedBehavior &handler, bool &legalChanged, const ScriptCancellation &cancellation);
}
