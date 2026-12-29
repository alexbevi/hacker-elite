// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace HackerElite {

constexpr bool validEventDeadline(std::int64_t date, std::int64_t earliest = 1) noexcept {
    return date > 0 && date >= earliest && date <= UINT32_MAX;
}

template<class Event, class Deadline>
std::vector<Event> detachDuePrefix(std::vector<Event> &queue, std::uint32_t now, Deadline deadline) {
    // A clock adjustment can move the head's deadline without moving the row.
    const auto firstPending = std::ranges::find_if(queue, [now](auto date) { return date >= now; }, deadline);
    std::vector<Event> due(queue.begin(), firstPending);
    queue.erase(queue.begin(), firstPending);
    return due;
}

}
