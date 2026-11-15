// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/social_security_record.h"

namespace HackerElite {
SocialSecurityRecordRule::SocialSecurityRecordRule(const ContentSet &content, ScriptCancellation cancellation)
    : PersonRecordRule(content, {"org.hackerelite.base:records.social-security", "social-security-record-v1", false},
                       std::move(cancellation)) {}
} // namespace HackerElite
