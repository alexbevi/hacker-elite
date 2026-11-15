// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_schedule.h"
#include <algorithm>
#include <set>
#include <stdexcept>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid world event schedule");
}
}
void WorldSchedule::insert(WorldEventKind kind, std::uint32_t date) {
    require(date && events.size() < 256 && nextSequence && nextSequence != UINT64_MAX);
    const auto at = std::ranges::find_if(events, [&](const auto &event) { return date < event.date; });
    events.insert(at, {kind, date, nextSequence++});
}
std::vector<WorldEvent> WorldSchedule::detachDue(std::uint32_t now) {
    const auto end = std::ranges::find_if(events, [&](const auto &event) { return event.date >= now; });
    std::vector<WorldEvent> result(events.begin(), end);
    events.erase(events.begin(), end);
    return result;
}
void WorldSchedule::validate() const {
    require(nextSequence && events.size() <= 256);
    std::set<std::uint64_t> seen;
    for (std::size_t i = 0; i < events.size(); ++i) {
        const auto &event = events[i];
        require((event.kind == WorldEventKind::MissionGeneration || event.kind == WorldEventKind::OfferExpiry ||
                 event.kind == WorldEventKind::LoanInterest || event.kind == WorldEventKind::SecurityReset) &&
                event.date && event.sequence && event.sequence < nextSequence && seen.insert(event.sequence).second);
        if (i) {
            const auto &previous = events[i - 1];
            const bool shiftedHead = i == 1 && std::uint64_t(previous.date) <= std::uint64_t(event.date) + 1;
            require(previous.date < event.date ||
                    (previous.date == event.date && previous.sequence < event.sequence) || shiftedHead);
        }
    }
}
} // namespace HackerElite
