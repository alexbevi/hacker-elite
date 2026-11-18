// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/actor_history.h"
#include <utility>

namespace HackerElite {
namespace {
void stopped(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load())
        throw ScriptError(ScriptFailure::Cancelled, "Actor history preparation cancelled");
}
}
ActorHistoryPreparation::ActorHistoryPreparation(const ContentSet &content, SessionState state,
                                               ScriptCancellation cancellation)
    : _content(&content), _state(std::move(state)), _cancellation(std::move(cancellation)) {
    stopped(_cancellation);
    candidate().validate(content);
}
SessionState &ActorHistoryPreparation::candidate() {
    if (!_state) throw std::logic_error("Actor history candidate was consumed or failed");
    return *_state;
}
SessionState ActorHistoryPreparation::takeState() {
    auto state = std::move(_state);
    _state.reset();
    if (!state) throw std::logic_error("Actor history candidate was consumed or failed");
    stopped(_cancellation);
    state->validate(*_content);
    return std::move(*state);
}
} // namespace HackerElite
