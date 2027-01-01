// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "content/content_set.h"
#include "game/game_date_text.h"
#include <stdexcept>

namespace HackerElite {
inline ScriptHostFunction viewDateTextBinding(const ContentSet &content, std::string_view target,
                                              std::string_view locale, GameDateFields fields,
                                              std::optional<CatalogSelection> &result) {
    using enum ScriptKind;
    return {"date_text", {String, String}, Nil, [&content, target, locale, fields, &result](auto args) -> ScriptValue {
        if (result) throw std::runtime_error("Duplicate view date recipe");
        const auto &monthKey = std::get<std::string>(args[1]);
        std::optional<CatalogSelection> month;
        if (!monthKey.empty()) month = content.viewText(target, locale, monthKey);
        const auto values = gameDateArguments(fields, month ? std::optional<std::string_view>(month->message.text)
                                                            : std::nullopt);
        result = content.viewText(target, locale, std::get<std::string>(args[0]), values);
        return {};
    }};
}
} // namespace HackerElite
