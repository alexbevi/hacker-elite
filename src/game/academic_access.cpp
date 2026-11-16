// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/academic_access.h"

namespace HackerElite {
AcademicAccess academicAccess(const ContentSet &content, AcademicAction action, std::int32_t security,
                              bool proxyRunning, ScriptCancellation cancellation) {
    return recordEditAccess(content, "org.hackerelite.base:records.academic-access", "academic-access-v1",
                            action, security, proxyRunning, std::move(cancellation));
}
} // namespace HackerElite
