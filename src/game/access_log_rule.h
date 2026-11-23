// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <span>

namespace HackerElite {
enum class AccessLogEvent { Prepare, Connect, Login, Password, FileServer, Records, RecordCommit, Disconnect, Console };
struct AccessLogContext {
    std::string name;
    std::int32_t security = 0;
    bool tracing = false, traced = false;
    // Non-Player disconnects read the canonical saved Connection and trace facts.
    SessionActorReference actor = PlayerActor{};
    std::int32_t record = 0;
};
// Stateless selected policy. Every invocation edits a private candidate; the
// caller owns publication together with connection/authentication/security.
class AccessLogRule {
  public:
    explicit AccessLogRule(const ContentSet &content, ScriptCancellation cancellation = {});
    bool evaluate(SessionState &state, AccessLogEvent event, const AccessLogContext &context = {});
    void recordOpeningConnection(SessionState &state);
    bool checkActive();
    const std::string &provider() const { return _provider; }
  private:
    bool evaluate(SessionState &state, AccessLogEvent event, const AccessLogContext &context,
                  std::span<const std::string> openingRoute);
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    std::string _provider;
    bool _failed = false;
    bool _console = false;
};
SessionState prepareComputerLogs(const ContentSet &content, const SessionState &state,
                                 ScriptCancellation cancellation = {});
} // namespace HackerElite
