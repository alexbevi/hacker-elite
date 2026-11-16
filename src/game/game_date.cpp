// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/game_date.h"

#include <limits>

namespace HackerElite {

std::optional<GameDate> GameDate::fromFields(const GameDateFields &f) noexcept {
    if (f.year < 1970 || f.year > 2108 || f.month < 1 || f.month > 12
        || f.day < 1 || f.day > 30 || f.hour < 0 || f.hour >= 24
        || f.minute < 0 || f.minute >= 60 || f.second < 0 || f.second >= 60)
        return std::nullopt;
    const std::uint64_t days = ((f.year - 1970) * 12 + f.month - 1) * 30 + f.day - 1;
    const std::uint64_t seconds = ((days * 24 + f.hour) * 60 + f.minute) * 60 + f.second;
    if (seconds > std::numeric_limits<std::uint32_t>::max())
        return std::nullopt;
    return GameDate(static_cast<std::uint32_t>(seconds));
}

GameDateFields GameDate::fields() const noexcept {
    return {static_cast<int>(_seconds / 31104000 + 1970),
            static_cast<int>(_seconds / 2592000 % 12 + 1),
            static_cast<int>(_seconds / 86400 % 30 + 1),
            static_cast<int>(_seconds / 3600 % 24),
            static_cast<int>(_seconds / 60 % 60),
            static_cast<int>(_seconds % 60)};
}

} // namespace HackerElite
