// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_clock.h"
#include <algorithm>
#include <array>
#include <limits>
#include <stdexcept>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:session.clock";
}
SessionClock::SessionClock(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(behavior);
    const auto operation = selected.declaration.exports.find("advance");
    if (!selected.requirements.contains("session-clock-v1") || selected.declaration.exports.size() != 1 ||
        operation == selected.declaration.exports.end() ||
        operation->second.arguments != std::vector{ScriptKind::Integer, ScriptKind::Integer} ||
        operation->second.result != ScriptKind::Integer)
        throw std::runtime_error("Session clock provider '" + selected.provider +
                                 "' requires session-clock-v1 and exactly advance(integer, integer) -> integer");
    _instance = content.activate(behavior, {}, _cancellation);
}
void SessionClock::update(std::uint32_t &date, unsigned speed, std::uint32_t now) {
    if (_failed)
        return;
    try {
        if (speed > 4)
            throw std::invalid_argument("Session clock speed exceeds supported range");
        const std::array<ScriptValue, 2> arguments{std::int64_t(speed), std::int64_t(now - _lastUpdate)};
        const auto result = std::get<std::int64_t>(_instance->invoke("advance", arguments, _cancellation));
        if (_cancellation && _cancellation->load())
            throw std::runtime_error("Session clock cancelled");
        if (result < 0 || result > std::numeric_limits<std::uint32_t>::max())
            throw std::runtime_error("Session clock provider '" + provider() + "' returned an invalid step");
        if (result) {
            date += std::min(static_cast<std::uint32_t>(result), std::numeric_limits<std::uint32_t>::max() - date);
            _lastUpdate = now;
        }
    } catch (...) {
        _failed = true;
        _instance->cancel();
        throw;
    }
}
} // namespace HackerElite
