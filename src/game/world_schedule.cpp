// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_schedule.h"
#include <algorithm>
#include <set>
#include <stdexcept>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid world event schedule");
}
void validateEvent(const WorldEvent &event) {
    switch (event.kind) {
    case WorldEventKind::MissionGeneration:
    case WorldEventKind::OfferExpiry:
    case WorldEventKind::LoanInterest:
    case WorldEventKind::SecurityReset:
    case WorldEventKind::NpcMissionDispatch:
        require(!event.agent && !event.seizure);
        break;
    case WorldEventKind::NpcMissionAttempt:
        require(!event.seizure && event.agent && !event.agent->empty() && event.agent->size() <= 127 &&
                event.agent->find('\0') == std::string::npos);
        try { (void)nlohmann::json(*event.agent).dump(); }
        catch (const nlohmann::json::exception &) { require(false); }
        break;
    case WorldEventKind::GatewaySeizure:
    case WorldEventKind::GatewaySeizureWarning:
        require(!event.agent && event.seizure && !event.seizure->name.empty() && event.seizure->name.size() <= 127 &&
                event.seizure->name.find('\0') == std::string::npos);
        try { (void)nlohmann::json(event.seizure->name).dump(); }
        catch (const nlohmann::json::exception &) { require(false); }
        require(!event.seizure->wrappedDate || (event.kind == WorldEventKind::GatewaySeizureWarning && *event.seizure->wrappedDate));
        break;
    default: require(false);
    }
    require(event.date && event.sequence);
}
}
void WorldSchedule::insert(WorldEventKind kind, std::uint32_t date, std::optional<std::string> agent) {
    insert(WorldEvent{kind, date, nextSequence, std::move(agent)});
}
void WorldSchedule::insertSeizure(WorldEventKind kind, std::uint32_t date, GatewaySeizureEventData data) {
    insert(WorldEvent{kind, date, nextSequence, {}, std::move(data)});
}
void WorldSchedule::insert(WorldEvent event) {
    require(event.date && events.size() < 256 && nextSequence && nextSequence != UINT64_MAX);
    validateEvent(event);
    const auto at = std::ranges::find_if(events, [&](const auto &existing) { return event.date < existing.date; });
    events.insert(at, std::move(event));
    ++nextSequence;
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
        validateEvent(event);
        require(event.sequence < nextSequence && seen.insert(event.sequence).second);
        if (i) {
            const auto &previous = events[i - 1];
            const bool shiftedHead = i == 1 && std::uint64_t(previous.date) <= std::uint64_t(event.date) + 1;
            require(previous.date < event.date ||
                    (previous.date == event.date && previous.sequence < event.sequence) || shiftedHead);
        }
    }
}
} // namespace HackerElite
