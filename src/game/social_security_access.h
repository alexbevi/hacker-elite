// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/record_edit_access.h"

namespace HackerElite {
using SocialSecurityAction = RecordEditAction;
using SocialSecurityAccess = RecordEditAccess;
SocialSecurityAccess socialSecurityAccess(const ContentSet &content, SocialSecurityAction action,
    std::int32_t security, bool proxyRunning, ScriptCancellation cancellation = {});
struct SocialSecurityFields {
    std::string number, dateOfBirth, maritalStatus, personalStatus;
};
} // namespace HackerElite
