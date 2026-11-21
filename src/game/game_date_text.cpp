// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/game_date_text.h"

#include <array>

namespace HackerElite {

CatalogSelection formatGameMonth(const CatalogSet &catalogs, std::string_view locale, int month) {
    static constexpr std::array months{
        "january", "february", "march", "april", "may", "june", "july", "august",
        "september", "october", "november", "december"};
    return catalogs.lookup(locale, std::string("org.hackerelite.base:calendar.month.") + months.at(std::size_t(month) - 1));
}

GameDateText formatGameDate(const CatalogSet &catalogs, std::string_view locale, GameDate date) {
    const auto fields = date.fields();
    const std::string prefix = "org.hackerelite.base:calendar.";
    auto month = formatGameMonth(catalogs, locale, fields.month);
    MessageArguments arguments{
        {"hour", std::int64_t(fields.hour)}, {"minute", std::int64_t(fields.minute)},
        {"day", std::int64_t(fields.day)}, {"month", std::int64_t(fields.month)},
        {"year", std::int64_t(fields.year)}};
    auto shortText = catalogs.format(locale, prefix + "short", arguments);
    arguments.erase("month");
    arguments.emplace("second", std::int64_t(fields.second));
    arguments.emplace("month_name", month.message.text);
    auto longText = catalogs.format(locale, prefix + "long", arguments);
    return {std::move(shortText), std::move(longText), std::move(month)};
}

} // namespace HackerElite
