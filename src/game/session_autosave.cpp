// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_autosave.h"
#include <stdexcept>
#include <utility>

namespace HackerElite {
SessionAutosave::SessionAutosave(std::shared_ptr<const std::atomic_bool> cancellation)
    : _cancellation(std::move(cancellation)) {}
void SessionAutosave::start(std::uint32_t now) noexcept {
    if (!_started) {
        _lastAttempt = now;
        _started = true;
    }
}
bool SessionAutosave::due(std::uint32_t now) {
    const auto elapsed = now - _lastAttempt;
    if (!running() || elapsed >= 0x80000000U)
        return false;
    if (_cancellation && _cancellation->load()) {
        _stopped = true;
        throw std::runtime_error("Autosave cancelled");
    }
    // Retain floor(now/1000)-floor(last/1000) without losing the millisecond
    // phase, including across uint32 tick wrap.
    const auto seconds = (std::uint64_t{elapsed} + _lastAttempt % 1000) / 1000;
    return seconds > 60;
}
} // namespace HackerElite
