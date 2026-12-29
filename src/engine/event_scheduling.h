// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"
#include <cstdint>
#include <functional>
#include <string_view>

namespace HackerElite {

class ContentSet;

struct PackSchedulingBehavior {
    std::string_view target, feature, entry;
};

struct PackScheduleRequest {
    std::string_view name, payload;
    std::uint32_t date;
};

void invokePackScheduling(const ContentSet &content, PackSchedulingBehavior behavior, std::uint32_t now,
                          const std::function<void(const PackScheduleRequest &)> &schedule,
                          ScriptCancellation cancellation);

}
