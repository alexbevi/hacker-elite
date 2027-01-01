// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "content/content_set.h"
#include "game/game_date_text.h"

namespace HackerElite {
struct BehaviorDateRecipe {
    std::string key;
    bool namedMonth;
};

inline std::string formatBehaviorDate(const ContentSet &content, std::string_view target, GameDate date,
        const std::optional<BehaviorDateRecipe> &recipe) {
    if (!recipe) return formatGameDate(content.catalogs(), "en", date).longText.message.text;

    const auto fields = date.fields();
    std::optional<CatalogSelection> month;
    if (recipe->namedMonth) month = formatGameMonth(content.catalogs(), "en", fields.month);
    const auto args = gameDateArguments(fields, month ? std::optional<std::string_view>(month->message.text)
                                                     : std::nullopt);
    return content.format(target, "en", recipe->key, args).message.text;
}
}
