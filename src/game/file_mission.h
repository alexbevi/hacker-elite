// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/mission_claim.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view fileMissionTarget = "org.hackerelite.base:missions.file-copy";
enum class FileMissionOutcome { Unmatched, MissingFile, EncryptedFile, Completed, Rejected, Unsupported };

// Selected acceptance policy only. A completed result is a candidate, not a
// published reward, response, mission removal or mail-queue consumption.
class FileMissionRule {
  public:
    explicit FileMissionRule(const ContentSet &content, ScriptCancellation cancellation = {});
    FileMissionRule(const FileMissionRule &) = delete;
    FileMissionRule &operator=(const FileMissionRule &) = delete;
    FileMissionOutcome evaluate(const SessionMission &mission, const SessionDraft &mail, const MissionClaim &claim);
    bool checkActive();

  private:
    void fail() noexcept;
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    bool _failed = false;
};
} // namespace HackerElite
