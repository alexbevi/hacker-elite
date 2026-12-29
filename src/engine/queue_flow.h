// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"
#include <cstddef>
#include <functional>
#include <string_view>

namespace HackerElite {

class ContentSet;

void invokeQueueFlow(const ContentSet &content, std::string_view selector,
                     const ScriptCancellation &cancellation,
                     const std::function<std::size_t()> &queuedCount,
                     const std::function<void(unsigned, std::string_view)> &dispatchBatch);

}
