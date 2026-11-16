// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"

namespace HackerElite {
enum class RecordEditAction { Edit, Commit };
enum class RecordEditAccess { Allowed, AccessDenied, ProxyDenied };
// Fresh selected permission queries expose no bank, credentials or domain hosts.
RecordEditAccess recordEditAccess(const ContentSet &content, std::string_view target, std::string_view feature,
                                 RecordEditAction action, std::int32_t security, bool proxyRunning,
                                 ScriptCancellation cancellation = {});
} // namespace HackerElite
