// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/mail_rule.h"

namespace HackerElite {
// Missing fields are initialized through selected rules. Existing scores and
// known targetability survive provider changes; this operation never saves.
SessionState prepareMailState(const ContentSet &content, const SessionState &state,
                              ScriptCancellation cancellation = {});
struct MailDispatch {
    SessionState state;
    std::uint32_t completed = 0;
};
// ContentSet outlives this owner. The session binds its copied result to the
// live world/queue and publishes it with the accepted computer update.
class SessionMail {
  public:
    explicit SessionMail(const ContentSet &content, ScriptCancellation cancellation = {});
    MailDispatch prepare(const SessionState &state);
    bool active() { return _rule.checkActive(); }
    void cancel() noexcept { _rule.cancel(); }

  private:
    const ContentSet *_content;
    MailRule _rule;
};
} // namespace HackerElite
