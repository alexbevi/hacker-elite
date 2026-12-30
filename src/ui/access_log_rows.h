// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string_view>
#include "game/access_log.h"

namespace HackerElite {
class SessionAccountLogBank;
struct AccessLogSpan {
    int first = -1, last = -1;
    int count() const { return last < 0 ? 0 : last - first + 1; }
};
// Only visible entries bound the native physical span; interior holes count.
AccessLogSpan accessLogSpan(const AccessLogBank &bank);
AccessLogSpan accessLogSpan(const SessionAccountLogBank &bank);
const AccessLog *visibleAccessLog(const AccessLogBank &bank, int index);
std::int64_t logNumber(const AccessLog &log, std::string_view field);
std::string logValue(const AccessLog &log, std::string_view field, int word);
} // namespace HackerElite
