// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/session_text.h"
#include <cstdint>
#include <string_view>
#include <vector>

namespace HackerElite {
struct SessionState;

struct HudHeaderState {
    std::uint32_t date;
    unsigned speed;
    std::string location;
};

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

std::string_view sessionHudLocation(const SessionState &state);
HudHeaderState sessionHudHeader(const SessionState &state);
HudNotificationState sessionHudNotifications(const SessionState &state);
bool sameHudNotifications(const HudNotificationState &published, const SessionState &state);
} // namespace HackerElite
