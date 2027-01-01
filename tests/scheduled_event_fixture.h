// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/world_schedule.h"
#include <algorithm>

namespace HackerElite::Test {
inline PackEvent basePackEvent(std::string_view name, std::string payload = {}) {
    return {"hacker-elite", std::string(name), std::move(payload), true};
}

inline auto matchesScheduledEvent(std::string_view name) {
    return [name](const WorldEvent &event) { return isStatelessPackEvent(event, "hacker-elite", name); };
}

template<class Identity>
inline std::optional<std::uint32_t> firstScheduledDeadline(const WorldSchedule &schedule, Identity kind) {
    const auto event = std::ranges::find_if(schedule.events, matchesScheduledEvent(kind));
    if (event == schedule.events.end()) return std::nullopt;
    return event->date;
}
}
