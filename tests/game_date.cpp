// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/game_date.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace HackerElite;

namespace {
void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}
}

int main() {
    try {
        constexpr auto maximum = std::numeric_limits<std::uint32_t>::max();
        require(GameDate(0).fields() == GameDateFields{1970, 1, 1, 0, 0, 0}, "Epoch changed");
        require(GameDate(maximum).fields() == GameDateFields{2108, 2, 1, 6, 28, 15}, "Maximum changed");
        require(!GameDate::fromFields({2108, 2, 1, 6, 28, 16}), "Maximum overflow accepted");
        const auto reference = GameDate::fromFields({2010, 3, 24, 8, 6, 5});
        require(reference && reference->seconds() == 1251360365, "Reference date changed");

        // Check every representable day, including both endpoints of complete days.
        for (std::uint64_t seconds = 0; seconds <= maximum; seconds += 86400) {
            for (const auto value : {seconds, std::min(seconds + 86399, std::uint64_t(maximum))}) {
                const GameDate date{static_cast<std::uint32_t>(value)};
                const auto encoded = GameDate::fromFields(date.fields());
                require(encoded && encoded->seconds() == value, "Daily round trip failed");
            }
        }
        for (int month = 1; month <= 12; ++month) {
            const auto end = GameDate::fromFields({2010, month, 30, 23, 59, 59});
            require(end.has_value(), "A 30-day month was rejected");
            const auto next = GameDate(end->seconds() + 1).fields();
            require(next == GameDateFields{month == 12 ? 2011 : 2010, month % 12 + 1, 1, 0, 0, 0},
                    "Month carry used a different calendar");
        }
        const GameDateFields valid{2010, 2, 30, 23, 59, 59};
        const auto reject = [&](int GameDateFields::*field, int value) {
            auto invalid = valid;
            invalid.*field = value;
            require(!GameDate::fromFields(invalid), "Invalid field accepted");
        };
        for (int value : {-1, 0, 1969, 2109, std::numeric_limits<int>::max()}) reject(&GameDateFields::year, value);
        for (int value : {-1, 0, 13}) reject(&GameDateFields::month, value);
        for (int value : {-1, 0, 31}) reject(&GameDateFields::day, value);
        for (int value : {-1, 24}) reject(&GameDateFields::hour, value);
        for (int value : {-1, 60}) {
            reject(&GameDateFields::minute, value);
            reject(&GameDateFields::second, value);
        }
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
