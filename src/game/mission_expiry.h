// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "content/content_set.h"

namespace HackerElite {
inline constexpr std::string_view missionExpiryTarget = "org.hackerelite.base:missions.expire";
struct MissionExpiryResult {
    SessionState state;
    bool logsChanged = false;
};
// Content outlives this owner. Commands use fresh VMs and stage world changes;
// cancellation/provider failure retires the owner until the next session.
class MissionExpiry {
  public:
    explicit MissionExpiry(const ContentSet &content, ScriptCancellation cancellation = {});
    MissionExpiry(const MissionExpiry &) = delete;
    MissionExpiry &operator=(const MissionExpiry &) = delete;
    MissionExpiryResult expire(const SessionState &state);
    std::uint32_t nextDeadline(std::uint32_t date, bool initial = false);
    bool checkActive();
    void cancel() noexcept { _failed = true; }
  private:
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    bool _housekeeping = false;
    bool _failed = false;
};
} // namespace HackerElite
