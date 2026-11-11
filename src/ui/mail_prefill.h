// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/hud_notifications.h"
#include <string>

namespace HackerElite {
struct MailPrefill {
    std::string to, subject, body;
};
struct MailReplyRequest {
    NotificationIdentity entry;
    MailPrefill fields;
};
} // namespace HackerElite
