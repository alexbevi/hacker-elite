// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"

namespace HackerElite {
enum class AcademicAction { Edit, Commit };
enum class AcademicAccess { Allowed, AccessDenied, ProxyDenied };
// Fresh permission queries. No bank, credentials or UI hosts are exposed.
AcademicAccess academicAccess(const ContentSet &content, AcademicAction action, std::int32_t security,
                              bool proxyRunning, ScriptCancellation cancellation = {});
struct AcademicQualifications {
    std::string college, university, other;
};
} // namespace HackerElite
