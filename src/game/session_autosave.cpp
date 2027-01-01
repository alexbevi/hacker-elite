// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_autosave.h"
#include "content/content_set.h"
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::uint32_t tickHalfRange = 0x80000000U;
constexpr std::uint32_t millisecondsPerSecond = 1000;

std::uint32_t selectInterval(const ContentSet &content, const ScriptCancellation &cancellation) {
    constexpr std::string_view target = "hacker-elite:session.autosave-interval";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto interval = exports.find("interval");
    if (!selected.requirements.contains("session-autosave-interval-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || interval == exports.end() || interval->second.optional ||
        !interval->second.arguments.empty() || interval->second.result != ScriptKind::Integer)
        throw std::runtime_error("Invalid autosave interval provider");

    const auto result = content.activate(target, {}, cancellation)->invoke("interval", {}, cancellation);
    const auto seconds = std::get<std::int64_t>(result);
    if (seconds < 1 || seconds > tickHalfRange / millisecondsPerSecond)
        throw std::runtime_error("Autosave interval exceeds the supported tick range");
    return static_cast<std::uint32_t>(seconds);
}
} // namespace

SessionAutosave::SessionAutosave(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)), _intervalSeconds(selectInterval(content, _cancellation)) {}
void SessionAutosave::start(std::uint32_t now) noexcept {
    if (!_started) {
        _lastAttempt = now;
        _started = true;
    }
}
bool SessionAutosave::due(std::uint32_t now) {
    const auto elapsed = now - _lastAttempt;
    if (!running() || elapsed >= tickHalfRange)
        return false;
    if (_cancellation && _cancellation->load()) {
        _stopped = true;
        throw std::runtime_error("Autosave cancelled");
    }
    // Retain floor(now/1000)-floor(last/1000) without losing the millisecond
    // phase, including across uint32 tick wrap.
    const auto phase = _lastAttempt % millisecondsPerSecond;
    const auto seconds = (std::uint64_t{elapsed} + phase) / millisecondsPerSecond;
    return seconds >= _intervalSeconds;
}
} // namespace HackerElite
