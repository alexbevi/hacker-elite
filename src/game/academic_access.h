// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/record_edit_access.h"

namespace HackerElite {
using AcademicAction = RecordEditAction;
using AcademicAccess = RecordEditAccess;
// Fresh permission queries. No bank, credentials or UI hosts are exposed.
AcademicAccess academicAccess(const ContentSet &content, AcademicAction action, std::int32_t security,
                              bool proxyRunning, ScriptCancellation cancellation = {});
struct AcademicQualifications {
    std::string college, university, other;
};
} // namespace HackerElite
