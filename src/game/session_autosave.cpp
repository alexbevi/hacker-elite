// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_autosave.h"
#include <array>
#include <stdexcept>

namespace HackerElite {
SessionAutosave::SessionAutosave(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    constexpr auto target = "org.hackerelite.base:session.autosave";
    const auto selected = content.behavior(target);
    const auto op = selected.declaration.exports.find("due");
    if (!selected.requirements.contains("session-autosave-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 1 || op == selected.declaration.exports.end() ||
        op->second.arguments != std::vector{ScriptKind::Integer} || op->second.result != ScriptKind::Boolean)
        throw std::runtime_error("Autosave requires session-autosave-v1 and transient due(integer) -> boolean");
    _instance = content.activate(target, {}, _cancellation);
}
void SessionAutosave::start(std::uint32_t now) noexcept {
    if (!_started) {
        _lastAttempt = now;
        _started = true;
    }
}
bool SessionAutosave::due(std::uint32_t now) {
    const auto elapsed = now - _lastAttempt;
    if (!running() || static_cast<std::int32_t>(elapsed) < 0)
        return false;
    try {
        // Retain floor(now/1000)-floor(last/1000) without losing the millisecond
        // phase, including across uint32 tick wrap.
        const auto seconds = (std::uint64_t{elapsed} + _lastAttempt % 1000) / 1000;
        const std::array<ScriptValue, 1> args{static_cast<std::int64_t>(seconds)};
        const auto result = std::get<bool>(_instance->invoke("due", args, _cancellation));
        if (_cancellation && _cancellation->load())
            throw std::runtime_error("Autosave rule cancelled");
        return result;
    } catch (...) {
        _failed = true;
        _instance->cancel();
        throw;
    }
}
} // namespace HackerElite
