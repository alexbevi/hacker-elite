// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace HackerElite {

struct LegacyRecurringOperations {
    const char *effectName;
    const char *deadlineName;
    std::function<void()> apply;
    std::function<bool()> started;
    std::function<std::uint32_t(std::uint32_t)> deadline;
};

void bindLegacyRecurringEvent(std::vector<ScriptHostFunction> &actions, LegacyRecurringOperations operations,
                             std::optional<std::uint32_t> recordedDeadline);

}
