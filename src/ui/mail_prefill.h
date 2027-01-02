// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/notification_identity.h"
#include "game/mission_claim.h"
#include <string>
#include <vector>

namespace HackerElite {
struct MailPrefill {
    std::string to, subject, body;
    std::vector<MissionClaim> claims{};
    bool clearRecipient = false;
};
struct MailReplyRequest {
    NotificationIdentity entry;
    MailPrefill fields;
};
} // namespace HackerElite
