// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"

namespace HackerElite {
// One private opening candidate for the ordered actor-history phases. Content
// outlives the preparation. These methods change no live world or storage.
class ActorHistoryPreparation {
public:
    ActorHistoryPreparation(const ContentSet &content, SessionState state, ScriptCancellation cancellation = {});
    ActorHistoryPreparation(const ActorHistoryPreparation &) = delete;
    ActorHistoryPreparation &operator=(const ActorHistoryPreparation &) = delete;
    void prepareRatings();
    void prepareConnections();
    void prepareIncomingMail();
    SessionState takeState();
private:
    const ContentSet *_content;
    SessionState &candidate();
    std::optional<SessionState> _state;
    ScriptCancellation _cancellation;
};
} // namespace HackerElite
