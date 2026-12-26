// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_clock.h"
#include "game/session_state.h"
#include <algorithm>
#include <array>
#include <limits>
#include <stdexcept>

namespace HackerElite {
namespace {
constexpr auto behavior = "hacker-elite:session.clock";
}
SessionClock::SessionClock(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(behavior);
    const auto operation = selected.declaration.exports.find("advance");
    if (!selected.requirements.contains("session-clock-v2") || selected.declaration.exports.size() != 1 ||
        operation == selected.declaration.exports.end() ||
        operation->second.arguments != std::vector{ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer} ||
        operation->second.result != ScriptKind::Nil || selected.declaration.stateSchema)
        throw std::runtime_error("Session clock provider '" + selected.provider +
                                 "' requires session-clock-v2 and stateless advance(speed, elapsed, date, head) -> nil");
    _instance = content.activate(behavior, {{"step", {ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean},
        ScriptKind::Nil, [this](std::span<const ScriptValue> args) -> ScriptValue {
            const auto seconds = std::get<std::int64_t>(args[0]);
            if (!_invoking || _pending || seconds < 0 || seconds > UINT32_MAX)
                throw std::runtime_error("Invalid clock step declaration");
            _pending = Step{static_cast<std::uint32_t>(seconds), std::get<bool>(args[1]), std::get<bool>(args[2])};
            return {};
        }}}, _cancellation);
}
void SessionClock::update(std::uint32_t &date, unsigned speed, std::uint32_t now) {
    advance(date, speed, now, nullptr, nullptr, nullptr);
}
void SessionClock::update(SessionState &state, std::uint32_t now) {
    advance(state.date, state.speed, now, state.worldSchedule ? &*state.worldSchedule : nullptr,
            &state.worldNextUpdate, &state.loanInterestNext);
}
void SessionClock::advance(std::uint32_t &date, unsigned speed, std::uint32_t now, WorldSchedule *schedule,
                           std::uint32_t *worldNextUpdate, std::optional<std::uint32_t> *interest) {
    if (_failed)
        return;
    try {
        if (speed > 4)
            throw std::invalid_argument("Session clock speed exceeds supported range");
        const auto head = schedule && !schedule->events.empty() ? schedule->events.front().date : 0;
        const std::array<ScriptValue, 4> arguments{std::int64_t(speed), std::int64_t(now - _lastUpdate),
            std::int64_t(date), std::int64_t(head)};
        _pending.reset();
        _invoking = true;
        _instance->invoke("advance", arguments, _cancellation);
        _invoking = false;
        if (_cancellation && _cancellation->load())
            throw std::runtime_error("Session clock cancelled");
        if (_pending) {
            const auto step = *_pending;
            if ((!step.seconds && (step.shiftHead || step.forceWorld)) ||
                (step.shiftHead && (!head || head == UINT32_MAX)) ||
                (step.forceWorld && !worldNextUpdate))
                throw std::runtime_error("Clock step requires a representable head and world cursor");
            const auto next = date + std::min(step.seconds, UINT32_MAX - date);
            if (step.forceWorld && !next) throw std::runtime_error("Clock cannot force a zero world date");
            if (step.shiftHead) {
                auto checked = *schedule;
                ++checked.events.front().date;
                checked.validate();
                schedule->events.front().date = checked.events.front().date;
                if (interest && worldEventKind(schedule->events.front()) == WorldEventKind::LoanInterest)
                    *interest = checked.events.front().date;
            }
            date = next;
            if (step.forceWorld) *worldNextUpdate = date - 1;
            if (step.seconds) _lastUpdate = now;
        }
    } catch (...) {
        _invoking = false;
        _pending.reset();
        _failed = true;
        _instance->cancel();
        throw;
    }
}
} // namespace HackerElite
