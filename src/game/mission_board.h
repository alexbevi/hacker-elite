// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view missionBoardTarget = "org.hackerelite.base:missions.board";
SessionState prepareMissionBoard(const ContentSet &content, const SessionState &state,
                                 ScriptCancellation cancellation = {});

// Selected game permission only; the caller owns presentation and publication.
class MissionBoardRule {
  public:
    explicit MissionBoardRule(const ContentSet &content, ScriptCancellation cancellation = {});
    MissionBoardRule(const MissionBoardRule &) = delete;
    MissionBoardRule &operator=(const MissionBoardRule &) = delete;
    bool visible(unsigned rank, std::int32_t minimum);
    bool checkActive();

  private:
    void fail() noexcept;
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    bool _failed = false;
};
} // namespace HackerElite
