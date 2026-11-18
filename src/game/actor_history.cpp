// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/actor_history.h"
#include "content/content_set.h"
#include <utility>

namespace HackerElite {
namespace {
void stopped(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load())
        throw ScriptError(ScriptFailure::Cancelled, "Actor history preparation cancelled");
}
}
bool declaresActorHistoryPreservation(const ResolvedBehavior &selected) {
    const auto found = selected.declaration.exports.find("preserve_history");
    if (found == selected.declaration.exports.end()) return false;
    if (!selected.requirements.contains("actor-history-preservation-v1") ||
        !found->second.arguments.empty() || found->second.result != ScriptKind::Boolean)
        throw std::runtime_error("Invalid actor history preservation declaration: " + selected.provider);
    return true;
}
bool ActorHistoryPreparation::preservesHistory(std::string_view target) {
    stopped(_cancellation);
    const auto selected = _content->behavior(target);
    if (!declaresActorHistoryPreservation(selected)) return false;
    try {
        auto instance = _content->activate(target, {}, _cancellation);
        const auto result = std::get<bool>(instance->invoke("preserve_history", {}, _cancellation));
        stopped(_cancellation);
        return result;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Actor history preservation policy failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Actor history preservation policy failed: " + selected.provider);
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
