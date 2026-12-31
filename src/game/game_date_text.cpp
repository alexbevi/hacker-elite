// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/game_date_text.h"

#include <array>

namespace HackerElite {

CatalogSelection formatGameMonth(const CatalogSet &catalogs, std::string_view locale, int month) {
    static constexpr std::array months{
        "january", "february", "march", "april", "may", "june", "july", "august",
        "september", "october", "november", "december"};
    return catalogs.lookup(locale, std::string("hacker-elite:calendar.month.") + months.at(std::size_t(month) - 1));
}

MessageArguments gameDateArguments(GameDateFields fields, std::optional<std::string_view> monthName) {
    MessageArguments arguments{
        {"hour", std::int64_t(fields.hour)}, {"minute", std::int64_t(fields.minute)},
        {"day", std::int64_t(fields.day)}, {"year", std::int64_t(fields.year)}};
    if (monthName) {
        arguments.emplace("second", std::int64_t(fields.second));
        arguments.emplace("month_name", std::string(*monthName));
    } else {
        arguments.emplace("month", std::int64_t(fields.month));
    }
    return arguments;
}

GameDateText formatGameDate(const CatalogSet &catalogs, std::string_view locale, GameDate date) {
    const auto fields = date.fields();
    auto month = formatGameMonth(catalogs, locale, fields.month);
    auto shortText = catalogs.format(locale, "hacker-elite:calendar.short", gameDateArguments(fields));
    auto longText = catalogs.format(locale, "hacker-elite:calendar.long", gameDateArguments(fields, month.message.text));
    return {std::move(shortText), std::move(longText), std::move(month)};
}

} // namespace HackerElite
