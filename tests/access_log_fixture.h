// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/access_log.h"

namespace HackerElite::Test {
inline AccessLogBank accessLogBank(std::uint32_t date) {
    AccessLog log{date, "1.2.3.4", "PLAYER", 5, 1, {"5.6.7.8", std::nullopt, ""}};
    AccessLogBank bank;
    bank.append(log);
    auto pairs = bank.entries();
    pairs[0].visible->type = -1;
    pairs[0].visible->source = "Unknown";
    pairs.push_back({{}, {}});
    pairs.push_back({{}, log});
    pairs.push_back({log, log});
    return AccessLogBank::restore(std::move(pairs));
}
} // namespace HackerElite::Test
