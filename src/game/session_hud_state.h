// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/session_text.h"
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace HackerElite {
struct SessionState;

struct HudHeaderState {
    std::uint32_t date;
    unsigned speed;
    std::string location;
};

struct HudStatusRatings {
    unsigned uplinkRating, neuromancerRating;
};

struct HudStatusState {
    HudStatusRatings ratings;
    std::vector<std::uint32_t> completedObjectives;
};

HudStatusState sessionHudStatus(const SessionState &state);

struct HudNotificationState {
    struct Message {
        std::uint32_t id;
        SessionText subject, from;
    };
    struct Mission {
        std::uint32_t id;
        SessionText description;
    };
    std::vector<Message> messages;
    std::vector<Mission> missions;
};

struct RevelationTrackerSite {
    std::string address;
    std::optional<std::uint32_t> date;
    float version;
    bool operator==(const RevelationTrackerSite &) const = default;
};

std::optional<std::vector<RevelationTrackerSite>> sessionRevelationTrackerSites(const SessionState &state);

std::string_view sessionHudLocation(const SessionState &state);
HudHeaderState sessionHudHeader(const SessionState &state);
HudNotificationState sessionHudNotifications(const SessionState &state);
bool sameHudNotifications(const HudNotificationState &published, const SessionState &state);
} // namespace HackerElite
