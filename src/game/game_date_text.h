// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/catalog_set.h"
#include "game/game_date.h"

namespace HackerElite {

struct GameDateText {
    CatalogSelection shortText, longText, month;
};

// Calendar fields stay numeric; catalogs own order, punctuation, padding and names.
CatalogSelection formatGameMonth(const CatalogSet &catalogs, std::string_view locale, int month);
MessageArguments gameDateArguments(GameDateFields fields, std::optional<std::string_view> monthName = std::nullopt);
GameDateText formatGameDate(const CatalogSet &catalogs, std::string_view locale, GameDate date);

} // namespace HackerElite
