// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/catalog_set.h"
#include "game/access_log.h"

namespace HackerElite {
struct AccessLogSpan {
    int first = -1, last = -1;
    int count() const { return last < 0 ? 0 : last - first + 1; }
};
// Only visible entries bound the native physical span; interior holes count.
AccessLogSpan accessLogSpan(const AccessLogBank &bank);
CatalogSelection accessLogDescription(const CatalogSet &catalogs, std::string_view locale, const AccessLog &log);
} // namespace HackerElite
