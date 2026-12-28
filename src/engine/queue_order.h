// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string_view>

namespace HackerElite {

class ContentSet;

struct QueueOrderEntry {
    std::string_view owner;
    std::string_view name;
    std::uint32_t deadline;
};

void invokeQueueOrder(const ContentSet &content, std::string_view target, std::size_t size,
                      const ScriptCancellation &cancellation,
                      const std::function<QueueOrderEntry(std::size_t)> &entryAt,
                      const std::function<void(std::size_t)> &dispatch);

}
