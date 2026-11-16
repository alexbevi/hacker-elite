// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/social_security_access.h"

namespace HackerElite {
SocialSecurityAccess socialSecurityAccess(const ContentSet &content, SocialSecurityAction action,
    std::int32_t security, bool proxyRunning, ScriptCancellation cancellation) {
    return recordEditAccess(content, "org.hackerelite.base:records.social-security-access", "social-security-access-v1",
                            action, security, proxyRunning, std::move(cancellation));
}
} // namespace HackerElite
