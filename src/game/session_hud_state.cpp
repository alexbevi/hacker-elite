// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_hud_state.h"
#include "game/session_state.h"
#include <algorithm>

namespace HackerElite {
HudStatusState sessionHudStatus(const SessionState &state) {
    HudStatusState view{{state.uplinkRating, state.neuromancerRating}, {}};
    if (state.progress) {
        const auto &completed = state.progress->completedObjectives;
        view.completedObjectives.assign(completed.begin(), completed.end());
    }
    return view;
}

std::optional<RevelationTrackerReport> sessionRevelationTrackerReport(const SessionState &state) {
    if (!state.plotInfections)
        return std::nullopt;

    RevelationTrackerReport report;
    report.hasTrackedAddresses = !state.plotInfections->empty();
    report.infections.reserve(state.plotInfections->size());
    for (const auto &address : *state.plotInfections) {
        const auto *computer = state.findComputer(address);
        if (computer && computer->revelationVersion > 0.0f)
            report.infections.push_back({address, computer->revelationDate});
    }
    return report;
}

std::string_view sessionHudLocation(const SessionState &state) {
    if (state.route.empty())
        return {};
    return state.connected ? state.route.back() : state.route.front();
}

HudHeaderState sessionHudHeader(const SessionState &state) {
    return {state.date, state.speed, std::string(sessionHudLocation(state))};
}

HudNotificationState sessionHudNotifications(const SessionState &state) {
    HudNotificationState result;
    result.messages.reserve(state.messages.size());
    for (const auto &message : state.messages)
        result.messages.push_back({message.id, message.subject, message.from});
    result.missions.reserve(state.missions.size());
    for (const auto &mission : state.missions)
        result.missions.push_back({mission.id, mission.description});
    return result;
}

bool sameHudNotifications(const HudNotificationState &published, const SessionState &state) {
    return std::ranges::equal(published.messages, state.messages, [](const auto &row, const auto &message) {
               return row.id == message.id && row.subject == message.subject && row.from == message.from;
           }) &&
           std::ranges::equal(published.missions, state.missions, [](const auto &row, const auto &mission) {
               return row.id == mission.id && row.description == mission.description;
           });
}
} // namespace HackerElite
