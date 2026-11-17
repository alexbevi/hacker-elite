// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "i18n/message.h"
#include <map>
#include <string>

namespace HackerElite {
struct SessionText {
    // Engine-stamped producer target; catalog authority follows its frozen provider.
    std::string behavior, key;
    MessageArguments arguments;
    // One level of producer-authorized references, resolved in the display locale.
    std::map<std::string, SessionText, std::less<>> references{};
    bool operator==(const SessionText &) const = default;
};
} // namespace HackerElite
