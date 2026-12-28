// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/world_schedule.h"
#include <algorithm>

namespace HackerElite::Test {
inline WorldEventKind legacyFixtureEventKind(const WorldEvent &event) {
    for (const auto kind : {WorldEventKind::RecentHackCheck, WorldEventKind::MembershipFee,
                           WorldEventKind::CompanyGrowth, WorldEventKind::SecurityReset, WorldEventKind::OfferExpiry,
                           WorldEventKind::MissionGeneration, WorldEventKind::NpcMissionDispatch,
                           WorldEventKind::MissionDueCheck, WorldEventKind::LoanInterest,
                           WorldEventKind::NpcMissionAttempt, WorldEventKind::MissionDeadline,
                           WorldEventKind::GatewayExchange, WorldEventKind::HardwareWarning,
                           WorldEventKind::HardwareInstall, WorldEventKind::BankRobbery, WorldEventKind::PlotScene,
                           WorldEventKind::GatewaySeizureWarning, WorldEventKind::GatewaySeizure}) {
        if (isStatelessPackEvent(event, "hacker-elite", worldEventKindName(kind))) return kind;
    }
    return worldEventKind(event);
}

inline auto matchesScheduledEvent(WorldEventKind kind) {
    return [kind](const WorldEvent &event) {
        return worldEventKind(event) == kind ||
            isStatelessPackEvent(event, "hacker-elite", worldEventKindName(kind));
    };
}

inline std::optional<std::uint32_t> firstScheduledDeadline(const WorldSchedule &schedule, WorldEventKind kind) {
    const auto event = std::ranges::find_if(schedule.events, matchesScheduledEvent(kind));
    if (event == schedule.events.end()) return std::nullopt;
    return event->date;
}
}
