// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"
#include <cstddef>
#include <functional>
#include <string_view>

namespace HackerElite {

class ContentSet;

struct PackSchedulerRules {
    std::string_view flow, legacyOrder, legacyPass;
};

void invokeQueueFlow(const ContentSet &content, const PackSchedulerRules &rules,
                     const ScriptCancellation &cancellation,
                     const std::function<std::size_t()> &queuedCount,
                     const std::function<void(unsigned, std::string_view)> &dispatchBatch);

}
