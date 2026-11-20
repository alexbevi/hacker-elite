// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include <optional>
#include <string>
#include <string_view>

namespace HackerElite {
inline constexpr std::string_view traceUserMissionTarget = "org.hackerelite.base:missions.trace-user";
enum class TraceUserMissionOutcome { Completed, ReceiverOnly, NotResponsible, Unsupported };

// Names come from the captured objective. No actor lookup, payment or caught
// consequence is performed by this read-only query.
TraceUserMissionOutcome evaluateTraceUserMission(const ContentSet &content, std::string_view hacker,
                                                 const std::optional<std::string> &receiver,
                                                 std::string_view body, ScriptCancellation cancellation = {});
} // namespace HackerElite
