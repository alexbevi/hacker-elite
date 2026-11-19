// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/company_world.h"
#include "scripts/program.h"
#include <utility>

namespace HackerElite {
inline constexpr std::string_view npcConnectionTarget = "org.hackerelite.base:world.npc-connection";
// Only engine-owned phase/provider identifiers cross nested rule boundaries.
class NpcConnectionError : public ScriptError {
  public:
    NpcConnectionError(ScriptFailure reason,std::string phase,std::string selectedProvider)
        :ScriptError(reason,"NPC connection failed: "+phase+" provider="+selectedProvider),
         stage(std::move(phase)),provider(std::move(selectedProvider)) {}
    const std::string stage,provider;
};
struct NpcConnectionObservation {
    std::vector<std::string> route;
    std::int32_t cleanupHop = -1;
    std::size_t edits = 0, appended = 0, computersAdded = 0;
    std::string provider, logs, factory;
};
struct NpcConnectionCandidate {
    SessionState state;
    NpcConnectionObservation observation;
};
// The selected command owns routing and evidence policy. All callbacks and
// sources are borrowed until this private preparation returns.
NpcConnectionCandidate prepareNpcConnection(const ContentSet &content, const SessionState &state,
    PersonId person, std::string_view target, const CompanyWorldSource &source = {},
    ScriptCancellation cancellation = {});
}
