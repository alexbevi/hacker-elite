// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "content/content_set.h"

namespace HackerElite {
inline constexpr std::string_view missionGenerationTarget = "org.hackerelite.base:missions.generate";
// Content outlives this owner. Exports are stateless commands. A provider error
// retires this session owner, including cadence queries; there is no default retry.
class MissionGeneration {
  public:
    explicit MissionGeneration(const ContentSet &content, ScriptCancellation cancellation = {});
    MissionGeneration(const MissionGeneration &) = delete;
    MissionGeneration &operator=(const MissionGeneration &) = delete;
    SessionState generate(const SessionState &state, bool initial = false);
    std::uint32_t nextDeadline(std::uint32_t date, bool initial = false);
    bool checkActive();
    void cancel() noexcept { _failed = true; }
  private:
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    bool _failed = false;
};
SessionState prepareWorldSchedule(const ContentSet &content, const SessionState &state, bool newWorld,
                                 ScriptCancellation cancellation = {});
// Opening a newly created world calls this once, after company/board preparation.
// Restoring an existing world never replays its initial population.
SessionState prepareInitialMissionOffers(const ContentSet &content, const SessionState &state,
                                        ScriptCancellation cancellation = {});
} // namespace HackerElite
