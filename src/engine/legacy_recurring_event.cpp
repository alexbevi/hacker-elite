// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/legacy_recurring_event.h"
#include "engine/event_queue.h"
#include <stdexcept>
#include <utility>

namespace HackerElite {

void bindLegacyRecurringEvent(std::vector<ScriptHostFunction> &actions, LegacyRecurringOperations operations,
                             std::optional<std::uint32_t> recordedDeadline) {
    using enum ScriptKind;
    const auto effect = [started = operations.started, apply = std::move(operations.apply)](auto) -> ScriptValue {
        if (started()) throw std::runtime_error("Duplicate pack event effect");
        apply();
        return {};
    };
    const auto next = [deadline = std::move(operations.deadline)](std::int64_t date) -> ScriptValue {
        if (!validEventDeadline(date)) throw std::runtime_error("Invalid recurring event date");
        return std::int64_t(deadline(static_cast<std::uint32_t>(date)));
    };
    actions.push_back({operations.effectName, {}, Nil, effect});
    actions.push_back({operations.deadlineName, {Integer}, Integer, [next](auto args) {
        return next(std::get<std::int64_t>(args[0]));
    }});
    if (recordedDeadline) {
        actions.push_back({"apply", {}, Nil, effect});
        actions.push_back({"next_deadline", {}, Integer,
            [next, started = std::move(operations.started), date = *recordedDeadline](auto) {
                if (!started()) throw std::runtime_error("Recurring deadline requires the event effect");
                return next(date);
            }});
    }
}

}
