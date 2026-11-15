// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/academic_record.h"

namespace HackerElite {
AcademicRecordRule::AcademicRecordRule(const ContentSet &content, ScriptCancellation cancellation)
    : PersonRecordRule(content, {"org.hackerelite.base:records.academic", "academic-record-v1", true},
                       std::move(cancellation)) {}
} // namespace HackerElite
